#include "melloc.h" // IWYU pragma: keep
#include <stdio.h>
#include <string.h>

int main() {
  void * ptr =  malloc(10);
  if (ptr == NULL) {
    perror("malloc");
    return -1;
  };
  strcpy(ptr, "abcdefghi");
  xheap(NULL);
  void* h = malloc(1);
  xheap(NULL);
  void* h1 = malloc(1);
  xheap(NULL);
  free(h);
  xheap(NULL);
  for(;;) {
    ptr = malloc(1);
    if (ptr == NULL) {
      perror("malloc");
      return -1;
    };
    xheap(NULL);
  }
}
