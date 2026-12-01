#pragma once

#include <memory_resource>
#include "profiling.hpp"

class TrackingMemory : public std::pmr::memory_resource {
private:
    void* do_allocate(size_t bytes, size_t alignment) override {
        void* ptr = std::pmr::new_delete_resource()
                        ->allocate(bytes, alignment);

#ifdef RTS_ENABLE_TRACY
        TracyAllocN(ptr, bytes, "Units");
#endif

        return ptr;
    }

    void do_deallocate(void* ptr, size_t bytes,
                       size_t alignment) override {
#ifdef RTS_ENABLE_TRACY
        TracyFreeN(ptr, "Units");
#endif

        std::pmr::new_delete_resource()
            ->deallocate(ptr, bytes, alignment);
    }

    bool do_is_equal(
        const std::pmr::memory_resource& other
    ) const noexcept override {
        return this == &other;
    }
};