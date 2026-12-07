
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

void* hstart = NULL;
void* hend = NULL;

#define INITIAL_MALLOC_MEM_BYTES 64


char outbuf[256];


typedef uint32_t header;

static void init() {
  // Initialize heap
  hstart = sbrk(INITIAL_MALLOC_MEM_BYTES);

  // Failed to get current address of heap?
  if (hstart == (void*)-1) return;
  if ((uintptr_t)hstart & 0b111) {
    sprintf(outbuf, "Memory is misaligned %p\n", hstart);
    hstart = (void*)-1;
  } else sprintf(outbuf, "Memory is aligned %p\n", hstart);

  hend = hstart + INITIAL_MALLOC_MEM_BYTES;
  write(1, outbuf, strlen(outbuf));


  // Set the first free block with size = all of memory excl dummy end block
  *(header *) (hstart + 4) = 48;
  // Set the end block to 0 and set the allocated bit to 1
  *(header *) (hstart + 52) = 0 | 0b1;
}

/*
   seems like hstart is already dword aligned
   assume 2word alignment
*/


void *malloc(size_t size) {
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
    if (!allocated && block_size >= size + sizeof(header)) {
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
}
