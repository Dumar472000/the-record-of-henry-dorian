#pragma once

#include "dorian/ecs/entity.hpp"

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <memory>
#include <tuple>
#include <typeindex>
#include <unordered_map>
#include <utility>
#include <vector>

namespace dorian::ecs {

class IComponentPool {
public:
    virtual ~IComponentPool() = default;
    virtual void remove_by_index(std::uint32_t entity_index) noexcept = 0;
};

/// Contiguous sparse-set storage for POD components (O(1) add/remove/get, swap-and-pop).
template <typename T>
class ComponentPool final : public IComponentPool {
public:
    static constexpr std::uint32_t kEmpty = std::numeric_limits<std::uint32_t>::max();

    template <typename... Args>
    T& emplace(EntityId entity, Args&&... args) {
        if (entity.index >= sparse_.size()) {
            sparse_.resize(static_cast<std::size_t>(entity.index) + 1U, kEmpty);
        }
        const std::uint32_t slot = sparse_[entity.index];
        if (slot != kEmpty) {
            dense_entities_[slot] = entity;
            dense_data_[slot] = T{std::forward<Args>(args)...};
            return dense_data_[slot];
        }
        const auto dense_idx = static_cast<std::uint32_t>(dense_data_.size());
        sparse_[entity.index] = dense_idx;
        dense_entities_.push_back(entity);
        dense_data_.emplace_back(std::forward<Args>(args)...);
        return dense_data_.back();
    }

    [[nodiscard]] bool has(std::uint32_t entity_index) const noexcept {
        return entity_index < sparse_.size() && sparse_[entity_index] != kEmpty;
    }

    [[nodiscard]] T* try_get(std::uint32_t entity_index) noexcept {
        if (!has(entity_index)) {
            return nullptr;
        }
        return &dense_data_[sparse_[entity_index]];
    }

    [[nodiscard]] const T* try_get(std::uint32_t entity_index) const noexcept {
        if (!has(entity_index)) {
            return nullptr;
        }
        return &dense_data_[sparse_[entity_index]];
    }

    void remove_by_index(std::uint32_t entity_index) noexcept override {
        if (!has(entity_index)) {
            return;
        }
        const std::uint32_t dense_idx = sparse_[entity_index];
        const std::uint32_t last_idx = static_cast<std::uint32_t>(dense_data_.size() - 1U);
        if (dense_idx != last_idx) {
            const EntityId moved_entity = dense_entities_[last_idx];
            dense_entities_[dense_idx] = moved_entity;
            dense_data_[dense_idx] = std::move(dense_data_[last_idx]);
            sparse_[moved_entity.index] = dense_idx;
        }
        dense_entities_.pop_back();
        dense_data_.pop_back();
        sparse_[entity_index] = kEmpty;
    }

    [[nodiscard]] const std::vector<EntityId>& entities() const noexcept { return dense_entities_; }
    [[nodiscard]] std::vector<T>& data() noexcept { return dense_data_; }
    [[nodiscard]] std::size_t size() const noexcept { return dense_data_.size(); }

private:
    std::vector<std::uint32_t> sparse_;
    std::vector<EntityId> dense_entities_;
    std::vector<T> dense_data_;
};

/// Minimal Sparse-Set ECS World with generational entity validation.
class World {
public:
    [[nodiscard]] EntityId create() {
        std::uint32_t index = 0;
        if (!free_indices_.empty()) {
            index = free_indices_.back();
            free_indices_.pop_back();
        } else {
            index = static_cast<std::uint32_t>(generations_.size());
            generations_.push_back(1U);
            alive_flags_.push_back(false);
        }
        alive_flags_[index] = true;
        ++alive_count_;
        return EntityId{index, generations_[index]};
    }

    void destroy(EntityId entity) {
        if (!alive(entity)) {
            return;
        }
        for (auto& [type, pool] : pools_) {
            pool->remove_by_index(entity.index);
        }
        alive_flags_[entity.index] = false;
        // Never wrap generation back to 0 (reserved for kInvalidEntity)
        if (++generations_[entity.index] == 0U) {
            generations_[entity.index] = 1U;
        }
        free_indices_.push_back(entity.index);
        --alive_count_;
    }

    [[nodiscard]] bool alive(EntityId entity) const noexcept {
        return entity.valid() && entity.index < generations_.size() &&
               alive_flags_[entity.index] && generations_[entity.index] == entity.generation;
    }

    [[nodiscard]] std::size_t alive_count() const noexcept { return alive_count_; }

    template <typename T, typename... Args>
    T& emplace(EntityId entity, Args&&... args) {
        assert(alive(entity) && "Cannot emplace component on dead entity");
        return pool_for<T>().emplace(entity, std::forward<Args>(args)...);
    }

    template <typename T>
    [[nodiscard]] bool has(EntityId entity) const noexcept {
        if (!alive(entity)) {
            return false;
        }
        const auto* pool = find_pool<T>();
        return pool != nullptr && pool->has(entity.index);
    }

    template <typename T>
    [[nodiscard]] T* try_get(EntityId entity) noexcept {
        if (!alive(entity)) {
            return nullptr;
        }
        auto* pool = find_pool<T>();
        return pool != nullptr ? pool->try_get(entity.index) : nullptr;
    }

    template <typename T>
    [[nodiscard]] const T* try_get(EntityId entity) const noexcept {
        if (!alive(entity)) {
            return nullptr;
        }
        const auto* pool = find_pool<T>();
        return pool != nullptr ? pool->try_get(entity.index) : nullptr;
    }

    template <typename T>
    [[nodiscard]] T& get(EntityId entity) {
        T* ptr = try_get<T>(entity);
        assert(ptr != nullptr && "Entity does not have requested component");
        return *ptr;
    }

    template <typename T>
    [[nodiscard]] const T& get(EntityId entity) const {
        const T* ptr = try_get<T>(entity);
        assert(ptr != nullptr && "Entity does not have requested component");
        return *ptr;
    }

    template <typename T>
    void remove(EntityId entity) noexcept {
        if (!alive(entity)) {
            return;
        }
        if (auto* pool = find_pool<T>(); pool != nullptr) {
            pool->remove_by_index(entity.index);
        }
    }

    /// Iterates every alive entity carrying First and all Rest components.
    /// Resolves all component pool pointers once up front (zero hash lookups inside the loop).
    template <typename First, typename... Rest, typename Fn>
    void each(Fn&& fn) {
        auto* primary = find_pool<First>();
        if (primary == nullptr) {
            return;
        }
        const std::tuple<ComponentPool<Rest>*...> rest_pools{find_pool<Rest>()...};
        if (((std::get<ComponentPool<Rest>*>(rest_pools) == nullptr) || ...)) {
            return;
        }

        const auto& entities = primary->entities();
        auto& values = primary->data();
        for (std::size_t i = 0; i < entities.size(); ++i) {
            const EntityId id = entities[i];
            if ((std::get<ComponentPool<Rest>*>(rest_pools)->has(id.index) && ...)) {
                fn(id, values[i],
                   *std::get<ComponentPool<Rest>*>(rest_pools)->try_get(id.index)...);
            }
        }
    }

private:
    template <typename T>
    ComponentPool<T>& pool_for() {
        const std::type_index key(typeid(T));
        auto it = pools_.find(key);
        if (it == pools_.end()) {
            auto created = std::make_unique<ComponentPool<T>>();
            auto* raw = created.get();
            pools_.emplace(key, std::move(created));
            return *raw;
        }
        return *static_cast<ComponentPool<T>*>(it->second.get());
    }

    template <typename T>
    [[nodiscard]] ComponentPool<T>* find_pool() noexcept {
        const auto it = pools_.find(std::type_index(typeid(T)));
        return it != pools_.end() ? static_cast<ComponentPool<T>*>(it->second.get()) : nullptr;
    }

    template <typename T>
    [[nodiscard]] const ComponentPool<T>* find_pool() const noexcept {
        const auto it = pools_.find(std::type_index(typeid(T)));
        return it != pools_.end() ? static_cast<const ComponentPool<T>*>(it->second.get())
                                  : nullptr;
    }

    std::vector<std::uint32_t> generations_;
    std::vector<bool> alive_flags_;
    std::vector<std::uint32_t> free_indices_;
    std::size_t alive_count_{0};
    // shortcut: type_index map lookup happens once per each()/pool_for(), never per entity;
    // upgrade to dense compile-time TypeId array if profiler shows pool lookup overhead.
    std::unordered_map<std::type_index, std::unique_ptr<IComponentPool>> pools_;
};

/// Deferred structural command buffer so systems never mutate component pools mid-iteration.
class CommandBuffer {
public:
    void reserve(std::size_t count) { commands_.reserve(count); }

    void defer_destroy(EntityId entity) {
        commands_.emplace_back([entity](World& w) { w.destroy(entity); });
    }

    template <typename T>
    void defer_emplace(EntityId entity, T component) {
        commands_.emplace_back([entity, comp = std::move(component)](World& w) mutable {
            if (w.alive(entity)) {
                w.emplace<T>(entity, std::move(comp));
            }
        });
    }

    template <typename T>
    void defer_remove(EntityId entity) {
        commands_.emplace_back([entity](World& w) { w.remove<T>(entity); });
    }

    void flush(World& world) {
        for (auto& cmd : commands_) {
            cmd(world);
        }
        commands_.clear();
    }

    [[nodiscard]] bool empty() const noexcept { return commands_.empty(); }

private:
    std::vector<std::function<void(World&)>> commands_;
};

} // namespace dorian::ecs
