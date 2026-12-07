#include "melloc.h" // IWYU pragma: keep
#include <stdio.h>
#include <string.h>

int main() {
  xheap();
  void * ptr =  malloc(10);
  if (ptr == NULL) {
    perror("malloc");
    return -1;
  };
  strcpy(ptr, "abcdefghi");
  xheap();
  void* h = malloc(1);
  xheap();
  free(ptr);
  xheap();
}
