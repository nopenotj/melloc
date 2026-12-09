#include "melloc.h"
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

void* hstart = NULL;
void* hend = NULL;


// No printf cause that shit needs malloc :(
static void dbg(char* fmt, ...) {
  char outbuf[256];

  va_list ap;
  va_start(ap, fmt);
  vsprintf(outbuf, fmt, ap);
  va_end(ap);

  write(1, outbuf, strlen(outbuf));
}



static void init() {
  // Initialize heap
  hstart = sbrk(INITIAL_MALLOC_MEM_BYTES);

  // Failed to get current address of heap?
  if (hstart == (void*)-1) return;
  if ((uintptr_t)hstart & 0b111) {
    dbg("Memory is misaligned %p\n");
    hstart = (void*)-1;
  } else dbg("Memory is aligned %p\n");

  hend = hstart + INITIAL_MALLOC_MEM_BYTES;


  // Size of first block
  int size_init = INITIAL_MALLOC_MEM_BYTES - 4 - sizeof(header);

  // Set the first free block with size = all of memory excl dummy end block
  *(header *) ((char*) hstart + 4) = size_init;
  // Also add footer for the first free block
  *(header *) ((char*) hstart + size_init - sizeof(header)) = size_init;
  // Set the end block to 0 and set the allocated bit to 1
  *(header *) ((char*) hstart + size_init) = 0 | 0b1;
}



// examine the heap
void xheap() {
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
    int allocated = 0b1 & hdr;

    // Exit if last block
    if(block_size == 0) break;


    // print current block
    dbg("(%d, %d, %d", (char*)cur - (char*)hstart, block_size, allocated );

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

void *malloc(size_t size) {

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
    
    if (block_size == 0) {
      // Reached end of free list.
      errno = ENOMEM;
      return NULL;
    }

    // check whether current block is good
    if (!allocated && block_size >= size) {

      // Split the block if there is excess (of some threshold?)
      if (block_size - size > MIN_BLOCK_SIZE) {

        // update size of curr block
        *(header*) curr = size;

        // create new block
        *(header*) ((char*) curr + size) = block_size - size;
        *(header*) ((char*) curr + block_size - 4) = block_size - size;
      };
      
      // Set allocated flag
      *(header *) curr |= 0b1;

      return curr + 4;
    } 

    // If not, check the next
    curr += block_size;
  }
}
void free(void *p) { 
  header* hdr = p - 4;

  // Clear flag
  *hdr &= (0xFFFFFFFF ^ 0b1);

  // Add ftr to free block
  *(header*) ((char*) hdr + *hdr - sizeof(header)) = *hdr;
  
}
