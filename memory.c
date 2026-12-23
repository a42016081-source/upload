#include "common.h"

/* Initialize memory pool */
bool init_memory_pool(memory_pool_t *pool, size_t num_blocks) {
    pool->blocks = calloc(num_blocks, sizeof(memory_block_t));
    if (!pool->blocks) {
        return false;
    }
    
    /* Initialize free list */
    for (size_t i = 0; i < num_blocks - 1; i++) {
        pool->blocks[i].next = &pool->blocks[i + 1];
        pool->blocks[i].in_use = false;
    }
    pool->blocks[num_blocks - 1].next = NULL;
    pool->blocks[num_blocks - 1].in_use = false;
    
    pool->total_blocks = num_blocks;
    pool->available = num_blocks;
    
    if (pthread_mutex_init(&pool->lock, NULL) != 0) {
        free(pool->blocks);
        return false;
    }
    
    return true;
}

/* Allocate buffer from pool */
memory_block_t* allocate_buffer(memory_pool_t *pool) {
    pthread_mutex_lock(&pool->lock);
    
    /* Find first available block */
    memory_block_t *block = NULL;
    for (size_t i = 0; i < pool->total_blocks; i++) {
        if (!pool->blocks[i].in_use) {
            block = &pool->blocks[i];
            block->in_use = true;
            pool->available--;
            break;
        }
    }
    
    pthread_mutex_unlock(&pool->lock);
    return block;
}

/* Release buffer back to pool */
void release_buffer(memory_pool_t *pool, memory_block_t *block) {
    if (!block) return;
    
    pthread_mutex_lock(&pool->lock);
    block->in_use = false;
    pool->available++;
    pthread_mutex_unlock(&pool->lock);
}

/* Destroy memory pool */
void destroy_memory_pool(memory_pool_t *pool) {
    if (pool->blocks) {
        free(pool->blocks);
        pool->blocks = NULL;
    }
    pthread_mutex_destroy(&pool->lock);
    pool->total_blocks = 0;
    pool->available = 0;
}
