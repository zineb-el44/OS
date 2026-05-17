#pragma once
#include "ktypes.h"

namespace Memory {

    constexpr uint32_t HEAP_START  = 0x200000; // 2MB mark
    constexpr uint32_t HEAP_SIZE   = 0x100000; // 1MB heap
    constexpr uint32_t MAX_BLOCKS  = 64;

    struct Block {
        uint32_t start;
        uint32_t size;
        bool     used;
    };

    void   init();
    void*  alloc(uint32_t size);
    void   free(void* ptr);
    uint32_t used_bytes();
    uint32_t free_bytes();
    uint32_t total_bytes();
    uint32_t block_count();
    void   print_map(); // Print memory map to VGA
}
