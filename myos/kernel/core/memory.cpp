#include "memory.h"
#include "kstring.h"

namespace Memory {

    static Block blocks[MAX_BLOCKS];
    static uint32_t block_cnt = 0;
    static bool initialized = false;

    void init() {
        KString::memset(blocks, 0, sizeof(blocks));
        // One big free block covering the whole heap
        blocks[0].start = HEAP_START;
        blocks[0].size  = HEAP_SIZE;
        blocks[0].used  = false;
        block_cnt = 1;
        initialized = true;
    }

    void* alloc(uint32_t size) {
        if (!initialized || size == 0) return nullptr;

        // Align to 4 bytes
        size = (size + 3) & ~3;

        for (uint32_t i = 0; i < block_cnt; i++) {
            if (!blocks[i].used && blocks[i].size >= size) {
                uint32_t remaining = blocks[i].size - size;

                // Split block if large enough
                if (remaining > 8 && block_cnt < MAX_BLOCKS) {
                    // Shift blocks right to insert new one
                    for (uint32_t j = block_cnt; j > i + 1; j--) {
                        blocks[j] = blocks[j - 1];
                    }
                    block_cnt++;

                    // New free block after this allocation
                    blocks[i + 1].start = blocks[i].start + size;
                    blocks[i + 1].size  = remaining;
                    blocks[i + 1].used  = false;
                }

                blocks[i].size = size;
                blocks[i].used = true;
                return (void*)blocks[i].start;
            }
        }
        return nullptr; // Out of memory
    }

    void free(void* ptr) {
        if (!ptr) return;
        uint32_t addr = (uint32_t)ptr;

        for (uint32_t i = 0; i < block_cnt; i++) {
            if (blocks[i].start == addr && blocks[i].used) {
                blocks[i].used = false;

                // Merge with next block if free
                if (i + 1 < block_cnt && !blocks[i + 1].used) {
                    blocks[i].size += blocks[i + 1].size;
                    // Shift blocks left
                    for (uint32_t j = i + 1; j < block_cnt - 1; j++) {
                        blocks[j] = blocks[j + 1];
                    }
                    block_cnt--;
                }

                // Merge with previous block if free
                if (i > 0 && !blocks[i - 1].used) {
                    blocks[i - 1].size += blocks[i].size;
                    for (uint32_t j = i; j < block_cnt - 1; j++) {
                        blocks[j] = blocks[j + 1];
                    }
                    block_cnt--;
                }
                return;
            }
        }
    }

    uint32_t used_bytes() {
        uint32_t total = 0;
        for (uint32_t i = 0; i < block_cnt; i++)
            if (blocks[i].used) total += blocks[i].size;
        return total;
    }

    uint32_t free_bytes() {
        uint32_t total = 0;
        for (uint32_t i = 0; i < block_cnt; i++)
            if (!blocks[i].used) total += blocks[i].size;
        return total;
    }

    uint32_t total_bytes() {
        return HEAP_SIZE;
    }

    uint32_t block_count() {
        return block_cnt;
    }
}
