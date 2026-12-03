#ifndef MILESTONE3_H
#define MILESTONE3_H

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <strings.h>
#include "config.h"

// AI assistance (ChatGPT) was used to implement and test the initial cache simulation.
// We only track tags and valid bits, not the actual data.
typedef struct {
    uint32_t tag;
    bool valid;
    bool ever_populated; // Stays true even after the block is invalidated.
} CacheBlock;

typedef struct {
    long long accesses;
    long long addresses;
    long long instruction_bytes;
    long long src_dst_bytes;
    long long hits;
    long long compulsory_misses;
    long long conflict_misses;
    long long instructions;
    long long cycles;
    long long populated_blocks;
} CacheStats;

typedef struct {
    CacheBlock *blocks;
    unsigned int *next_way; // Keeps track of which block to replace next in each row.
    size_t total_blocks;
    size_t rows;
    unsigned int ways;
    unsigned int block_size;
    unsigned int overhead_bits;
    unsigned int miss_cycles;
    bool random_policy;
    uint32_t random_state;
    CacheStats stats;
} CacheSim;

static inline unsigned int cache_log2(uint64_t n) {
    unsigned int bits = 0;
    while (n > 1) {
        n >>= 1;
        bits++;
    }
    return bits;
}

static inline bool cache_init(CacheSim *cache, const SimConfig *config) {
    memset(cache, 0, sizeof(*cache));
    cache->block_size = (unsigned int)config->block_size_bytes;
    cache->ways = (unsigned int)config->associativity;
    cache->total_blocks = (size_t)config->cache_size_kb * 1024 / cache->block_size;
    cache->rows = cache->total_blocks / cache->ways;
    cache->random_policy = strcasecmp(config->replacement_policy, "RND") == 0;
    cache->random_state = 1U; // Use the same starting seed so random tests can be repeated.

    uint64_t phys_bytes = (uint64_t)config->phys_memory_mb * 1024 * 1024;
    cache->overhead_bits = cache_log2(phys_bytes) - cache_log2(cache->rows)
                         - cache_log2(cache->block_size) + 1;
    cache->miss_cycles = 4U * ((cache->block_size + 3U) / 4U);
    cache->blocks = calloc(cache->total_blocks, sizeof(*cache->blocks));
    cache->next_way = calloc(cache->rows, sizeof(*cache->next_way));
    if (!cache->blocks || !cache->next_way) {
        fprintf(stderr, "Error: Memory allocation failed for cache structures.\n");
        free(cache->blocks);
        free(cache->next_way);
        cache->blocks = NULL;
        cache->next_way = NULL;
        return false;
    }
    return true;
}

static inline void cache_destroy(CacheSim *cache) {
    free(cache->blocks);
    free(cache->next_way);
}

// Generate random numbers that behave the same across different systems.
static inline unsigned int cache_random_way(CacheSim *cache) {
    uint32_t x = cache->random_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    cache->random_state = x;
    return x % cache->ways;
}

// Count each cache block touched as one cache access.
static inline void cache_access_block(CacheSim *cache, uint64_t physical_address) {
    uint64_t block_number = physical_address / cache->block_size;
    size_t row = (size_t)(block_number % cache->rows);
    uint32_t tag = (uint32_t)(block_number / cache->rows);
    CacheBlock *set = &cache->blocks[row * cache->ways];
    int free_way = -1;
    cache->stats.accesses++;

    // Check every block in the row for a hit before looking for an empty block.
    for (unsigned int way = 0; way < cache->ways; way++) {
        if (set[way].valid && set[way].tag == tag) {
            cache->stats.hits++;
            cache->stats.cycles++;
            return;
        }
        if (!set[way].valid && free_way < 0) {
            free_way = (int)way;
        }
    }

    unsigned int target;
    // An available invalid block means a compulsory miss.
    // A full row with no matching tag means a conflict miss.
    if (free_way >= 0) {
        cache->stats.compulsory_misses++;
        target = (unsigned int)free_way;
    } else {
        cache->stats.conflict_misses++;
        if (cache->random_policy) {
            target = cache_random_way(cache);
        } else {
            target = cache->next_way[row];
            cache->next_way[row] = (target + 1U) % cache->ways;
        }
    }

    if (!set[target].ever_populated) {
        set[target].ever_populated = true;
        cache->stats.populated_blocks++;
    }
    set[target].valid = true;
    set[target].tag = tag;
    cache->stats.cycles += cache->miss_cycles;
}

// Access all cache blocks needed for a range of bytes within a page.
static inline void cache_access_range(CacheSim *cache, uint64_t address, size_t bytes) {
    while (bytes > 0) {
        size_t chunk = cache->block_size - (size_t)(address % cache->block_size);
        if (chunk > bytes) chunk = bytes;
        cache_access_block(cache, address);
        address += chunk;
        bytes -= chunk;
    }
}

// Remove old cache entries before giving a physical page to another process.
// Check one block at a time instead of checking every byte.
static inline void cache_invalidate_page(CacheSim *cache, uint64_t physical_base,
                                         size_t page_size) {
    if (!cache) return;
    for (size_t offset = 0; offset < page_size; offset += cache->block_size) {
        uint64_t block_number = (physical_base + offset) / cache->block_size;
        size_t row = (size_t)(block_number % cache->rows);
        uint32_t tag = (uint32_t)(block_number / cache->rows);
        CacheBlock *set = &cache->blocks[row * cache->ways];
        for (unsigned int way = 0; way < cache->ways; way++) {
            if (set[way].valid && set[way].tag == tag) {
                set[way].valid = false;
                break;
            }
        }
    }
}

static inline void print_milestone_3(const CacheSim *cache, long long page_faults) {
    const CacheStats *s = &cache->stats;
    long long misses = s->compulsory_misses + s->conflict_misses;
    long long cycles = s->cycles + 100LL * page_faults;
    double hit_rate = s->accesses ? 100.0 * s->hits / s->accesses : 0.0;
    double miss_rate = s->accesses ? 100.0 * misses / s->accesses : 0.0;
    double cpi = s->instructions ? (double)cycles / s->instructions : 0.0;

    // Section 8 counts unused blocks as blocks that have never been filled.
    // Do not use compulsory misses here because old blocks can be reused.
    size_t unused_blocks = cache->total_blocks - (size_t)s->populated_blocks;
    double bytes_per_block = cache->block_size + cache->overhead_bits / 8.0;
    double unused_kb = unused_blocks * bytes_per_block / 1024.0;
    double total_kb = cache->total_blocks * bytes_per_block / 1024.0;
    double unused_pct = total_kb ? 100.0 * unused_kb / total_kb : 0.0;

    printf("\n***** CACHE SIMULATION RESULTS *****\n\n");
    printf("%-32s%lld   (%lld addresses)\n", "Total Cache Accesses:", s->accesses, s->addresses);
    printf("%-32s%lld\n", "--- Instruction Bytes:", s->instruction_bytes);
    printf("%-32s%lld\n", "--- SrcDst Bytes:", s->src_dst_bytes);
    printf("%-32s%lld\n", "Cache Hits:", s->hits);
    printf("%-32s%lld\n", "Cache Misses:", misses);
    printf("%-32s%lld\n", "--- Compulsory Misses:", s->compulsory_misses);
    printf("%-32s%lld\n", "--- Conflict Misses:", s->conflict_misses);
    printf("\n***** *****    CACHE HIT & MISS RATE:       ***** *****\n\n");
    printf("%-32s%.4f%%\n", "Hit Rate:", hit_rate);
    printf("%-32s%.4f%%\n", "Miss Rate:", miss_rate);
    printf("%-32s%.2f Cycles/Instruction (%lld)\n", "CPI:", cpi, s->instructions);
    printf("%-32s%.2f KB / %.2f KB = %.2f%% Waste: $%.2f/chip\n",
           "Unused Cache Space:", unused_kb, total_kb, unused_pct, unused_kb * 0.07);
    printf("%-32s%lld / %lld\n", "Unused Cache Blocks:",
           (long long)unused_blocks, (long long)cache->total_blocks);
}

#endif