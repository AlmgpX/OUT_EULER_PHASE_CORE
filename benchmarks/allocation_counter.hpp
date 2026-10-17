#pragma once
#include <atomic>
#include <cstdlib>
#include <new>
#ifdef _MSC_VER
#include <malloc.h>
#endif
namespace allocation {
inline std::atomic<std::uint64_t> calls{0};
inline std::uint64_t count() { return calls.load(std::memory_order_relaxed); }
}
void* operator new(std::size_t n) {
    allocation::calls.fetch_add(1, std::memory_order_relaxed);
    if (void* p = std::malloc(n ? n : 1)) return p;
    throw std::bad_alloc();
}
void* operator new[](std::size_t n) { return ::operator new(n); }
void operator delete(void* p) noexcept { std::free(p); }
void operator delete[](void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }
void operator delete[](void* p, std::size_t) noexcept { std::free(p); }
void* operator new(std::size_t n, std::align_val_t a) {
    allocation::calls.fetch_add(1, std::memory_order_relaxed);
#ifdef _MSC_VER
    void* p = _aligned_malloc(n ? n : 1, static_cast<std::size_t>(a));
#else
    const auto alignment = static_cast<std::size_t>(a);
    void* p = std::aligned_alloc(alignment, ((n + alignment - 1) / alignment) * alignment);
#endif
    if (!p) throw std::bad_alloc();
    return p;
}
void* operator new[](std::size_t n, std::align_val_t a) { return ::operator new(n, a); }
void operator delete(void* p, std::align_val_t) noexcept {
#ifdef _MSC_VER
    _aligned_free(p);
#else
    std::free(p);
#endif
}
void operator delete[](void* p, std::align_val_t a) noexcept { ::operator delete(p, a); }
void operator delete(void* p, std::size_t, std::align_val_t a) noexcept { ::operator delete(p, a); }
void operator delete[](void* p, std::size_t, std::align_val_t a) noexcept { ::operator delete(p, a); }
