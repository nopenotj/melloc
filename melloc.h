#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#define INITIAL_MALLOC_MEM_BYTES 64
typedef uint32_t header;
static void init();
void *malloc(size_t size);
void free(void *p);
