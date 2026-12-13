---
name: cpp-security-hardening
description: >-
  Use before merging engine/persistence/asset-loading changes or before cutting
  release milestones to audit C++20 memory safety, asset/JSON bounds, and supply chain.
---

# C++20 Native Game Security & Memory Hardening Audit

Run this checklist before merging persistence, asset-loading, or release PRs.

## Audit Checklist
1. **Memory Safety (ASan & Strict Warnings):**
   - Build and run all `doctest` suites with AddressSanitizer enabled (`.\scripts\build.ps1 -Preset windows-debug-asan -Test`).
   - Confirm zero `/W4 /WX` warnings, zero raw owning `new`/`delete`, and zero unchecked pointer arithmetic.
2. **Untrusted Input & Deserialization Bounds:**
   - Save files (`saves/*.json`), tilemaps, and dialogue graphs MUST validate schema versions, integer ranges, array length caps, and string lengths before allocation.
   - Reject path traversal (`..`, absolute paths, drive letters) in any asset/save path loaded from data files.
3. **Asset & Buffer Safety:**
   - Guard integer multiplication overflows (`width * height * channels`) before allocating pixel buffers.
   - Bounds-check every sprite atlas UV index and tile elevation lookup (`z` tier clamped cleanly).
4. **Dependency Provenance:**
   - Every `FetchContent` dependency in `CMakeLists.txt` MUST be pinned to an immutable release tag or commit SHA (never `main`/`HEAD`).
