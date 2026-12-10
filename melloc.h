#pragma once
#include <stdint.h>
#include <unistd.h>
#define INITIAL_MALLOC_MEM_BYTES 64
#define MIN_BLOCK_SIZE 8
typedef uint32_t header;
void *malloc(size_t size);
void free(void *p);
void xheap(const char * pre);
