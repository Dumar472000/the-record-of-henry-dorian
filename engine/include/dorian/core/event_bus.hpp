#pragma once

#include <cstddef>
#include <memory>
#include <typeindex>
#include <unordered_map>
#include <utility>
#include <vector>

namespace dorian::core {

/// Deterministic FIFO event queue per event type; preserves allocated vector capacity across ticks.
class EventBus {
public:
    template <typename EventT>
    void publish(EventT event) {
        queue_for<EventT>().events.push_back(std::move(event));
    }

    template <typename EventT, typename Fn>
    void drain(Fn&& handler) {
        auto* q = find_queue<EventT>();
        if (q == nullptr) {
            return;
        }
        for (const auto& ev : q->events) {
            handler(ev);
        }
        q->events.clear();
    }

    template <typename EventT>
    [[nodiscard]] std::size_t pending_count() const noexcept {
        const auto* q = find_queue<EventT>();
        return q != nullptr ? q->events.size() : 0U;
    }

    void clear_all() noexcept {
        for (auto& [type, base] : queues_) {
            base->clear();
        }
    }

private:
    struct IQueue {
        virtual ~IQueue() = default;
        virtual void clear() noexcept = 0;
    };

    template <typename EventT>
    struct Queue final : IQueue {
        std::vector<EventT> events;
        void clear() noexcept override { events.clear(); }
    };

    template <typename EventT>
    Queue<EventT>& queue_for() {
        const std::type_index key(typeid(EventT));
        auto it = queues_.find(key);
        if (it == queues_.end()) {
            auto created = std::make_unique<Queue<EventT>>();
            auto* raw = created.get();
            queues_.emplace(key, std::move(created));
            return *raw;
        }
        return *static_cast<Queue<EventT>*>(it->second.get());
    }

    template <typename EventT>
    [[nodiscard]] Queue<EventT>* find_queue() noexcept {
        const auto it = queues_.find(std::type_index(typeid(EventT)));
        return it != queues_.end() ? static_cast<Queue<EventT>*>(it->second.get()) : nullptr;
    }

    template <typename EventT>
    [[nodiscard]] const Queue<EventT>* find_queue() const noexcept {
        const auto it = queues_.find(std::type_index(typeid(EventT)));
        return it != queues_.end() ? static_cast<const Queue<EventT>*>(it->second.get()) : nullptr;
    }

    std::unordered_map<std::type_index, std::unique_ptr<IQueue>> queues_;
};

} // namespace dorian::core
