#include "melloc.h"
#include <errno.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

void* hstart = NULL;
void* hend = NULL;


// No printf cause that shit needs malloc :(
static void dbg(const char* fmt, ...) {
  char outbuf[256];

  va_list ap;
  va_start(ap, fmt);
  vsprintf(outbuf, fmt, ap);
  va_end(ap);

  write(1, outbuf, strlen(outbuf));
}



static void init() {
  // Initialize heap
  hstart = sbrk(CHUNK_SIZE);

  if (hstart == (void*)-1) return;
  if ((uintptr_t)hstart & 0b111) {
    dbg("Memory is misaligned %p\n", hstart);
    hstart = (void*)-1;
  } else dbg("Memory is aligned %p\n", hstart);

  hend = hstart + CHUNK_SIZE;


  // Size of first block
  int size_init = CHUNK_SIZE - 4 - sizeof(header);

  // Set the first free block with size = all of memory excl dummy end block. We also set the prev_alloc bit so we dont try to coalesce past the first block
  *(header *) ((char*) hstart + 4) = size_init | 0b10;
  // Also add footer for the first free block
  *(header *) ((char*) hstart + size_init) = size_init | 0b10;
  // Set the end block to 0 and set the allocated bit to 1
  *(header *) ((char*) hstart + 4 + size_init) = 0 | 0b1;
}



// examine the heap
void xheap(const char * pre) {
  if (pre != NULL) dbg(pre);
  if (hstart == NULL) {
    dbg("Not initialized\n");
    return;
  }
  int no_blocks = 0;
  dbg("heap size: %d - ", hend - hstart);

  void* cur = (char *) hstart + 4;

  dbg("[");
  while(1) {
    // unpack header
    header hdr = *(header*)cur;
    uint32_t block_size = hdr & 0xFFFFFFF8;
    int prev_allocated = 0b1 & (hdr >> 1);
    int allocated = 0b1 & hdr;

    // Exit if last block
    if(block_size == 0) {
      dbg("(end, %d%d)", prev_allocated, allocated);
      break;
    }


    // print current block
    dbg("(%d, %d, %d%d", (char*)cur - (char*)hstart, block_size, prev_allocated, allocated );

    // If its a free block, check for valid footer
    if (!allocated) {
      header ftr = *(header *)((char*) cur + block_size - sizeof(header));
      dbg(", %d",hdr == ftr);
    }
    dbg("),");

    // adv
    cur = (char*) cur + block_size;
  }

  dbg("]\n");
}

void *malloc(size_t req_size) {

  size_t size = req_size;

  // We need to allocate a block that includes a header too
  size += sizeof(header);

  // We need to round the size up to nearest mul of 8 to maintain alignment
  size = (size & ~0x7) + (size & 0x7 ? 8 : 0);

  // Round up to MIN_BLOCK_SIZE
  size = size < MIN_BLOCK_SIZE ? MIN_BLOCK_SIZE : size;

  // Run init if not already
  if (hstart == NULL) init();
  if(hstart == (void*) -1 || hend == (void*) -1) {
    // Unable to init
    errno = ENOMEM;
    return NULL;
  }

  // find free block
  void* curr = hstart + 4;
  while(1) {
    // unpack header
    header hdr = *(header*)curr;
    uint32_t block_size = hdr & 0xFFFFFFF8;
    int allocated = 0b1 & hdr;
    
    // Reached end of free list
    if (block_size == 0) {
      // increase heap
      void* rv = sbrk(CHUNK_SIZE);

      // failed to increase heap
      if (rv == (void *)-1) { 
        errno = ENOMEM;
        return NULL;
      }

      // Coalesce if prev block is free
      int prev_free = ! (*(header *) curr >> 1 & 0b1);
      header free_size;
      if (prev_free) {
        header prev_size = *(header*) ((char*) curr - 4) & ~0x7;
        curr = (char*) curr - prev_size;
        free_size = CHUNK_SIZE + prev_size;
      } else free_size = CHUNK_SIZE;

      // update freelist
      int prev_alloc = *(header*)curr & 0b10;
      * (header*) curr = free_size | prev_alloc;
      * (header*) ((char*) curr + free_size - 4) = free_size | prev_alloc;

      // update end block
      *(header*) ((char*) curr + free_size) = 0b1;

      hend += CHUNK_SIZE;

      return malloc(req_size);
    }

    // check whether current block is good
    if (!allocated && block_size >= size) {

      // Split the block if there is excess (of some threshold?)
      if (block_size - size >= MIN_BLOCK_SIZE) {

        // update size of curr block and set alloc=true
        *(header*) curr = (*(header*)curr & 0b111) | size | 0b1;

        // create new block and set flags
        *(header*) ((char*) curr + size) = (block_size - size) | 0b10;
        *(header*) ((char*) curr + block_size - 4) = (block_size - size) | 0b10;

      } else {

        // If no split just set flags for cur and next
        *(header *) curr |= 0b1;
        *(header *) (curr  + block_size) |= 0b10;
      }

      return curr + 4;
    } 

    // If not, check the next
    curr += block_size;
  }
}
void free(void *p) { 
  if (p == NULL) return;
  header* hdr = p - 4;
  uint32_t block_size = *hdr & ~0x7;
  int allocated = *hdr & 0b1;


  // Check if nxt / prev are free
  int prev_free = ! ((*hdr >> 1) & 0b1);
  int nxt_free = ! (*((char*)hdr + block_size) & 0b1);

  // Compute relevant nxt/prev stats
  header * prev_tail = (header*)((char*)hdr - 4); // Only exists if prev_free
  uint32_t prev_size = *prev_tail & ~0x7;
  header * next_hdr = (header*)((char*)hdr + block_size);
  uint32_t next_size = *next_hdr & ~0x7;


  header* cur; uint32_t size;

  // Coalesce (4 Scenarios)
  // 1. FCF 
  if (   prev_free &&   nxt_free ) { 
    cur = (header *) ((char*)hdr - prev_size);
    size = prev_size + block_size + next_size;
  }

  // 2. ACF
  if ( ! prev_free &&   nxt_free ) { 
    // Clear flag
    *hdr &= (0xFFFFFFFF ^ 0b1);

    cur = hdr;
    size = block_size + next_size;
  }

  // 3. FCA
  if (   prev_free && ! nxt_free ) { 
    cur = (header *) ((char*)hdr - prev_size);
    size = prev_size + block_size;

    // Unset prev_alloc bit for nxt
    *next_hdr &= ~0b10;
  }

  // 4. ACA 
  if ( ! prev_free && ! nxt_free ) {
    // Clear flag
    *hdr &= (0xFFFFFFFF ^ 0b1);

    cur = hdr;
    size = block_size;

    // Unset prev_alloc bit for nxt
    *next_hdr &= ~0b10;
  }

  // Set new header and footer
  header new_hdr = (*cur & 0b111) | size;
  *(header*) ((char*) cur) = new_hdr;
  *(header*) ((char*) cur + size - sizeof(header)) = new_hdr;
  
}
