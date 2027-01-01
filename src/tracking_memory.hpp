#pragma once

#include "profiling.hpp"
#include <memory_resource>

#ifdef RTS_ENABLE_TRACY
class TrackingMemory final : public std::pmr::memory_resource {
public:
  explicit TrackingMemory(std::pmr::memory_resource *upstream)
      : upstream_(upstream) {}

private:
  std::pmr::memory_resource *upstream_;

  void *do_allocate(size_t bytes, size_t alignment) override {
    void *ptr = upstream_->allocate(bytes, alignment);
    TracyAllocN(ptr, bytes, "Units");
    return ptr;
  }

  void do_deallocate(void *ptr, size_t bytes, size_t alignment) override {
    TracyFreeN(ptr, "Units");
    upstream_->deallocate(ptr, bytes, alignment);
  }

  bool
  do_is_equal(const std::pmr::memory_resource &other) const noexcept override {
    return this == &other;
  }
};
#endif
