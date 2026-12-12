#include "melloc.h" // IWYU pragma: keep
#include <stdio.h>
#include <string.h>

int main() {
  void* _ = malloc(100);
  xheap(NULL);
  void * ptr =  malloc(10);
  xheap(NULL);
  if (ptr == NULL) {
    perror("malloc");
    return -1;
  };
  strcpy(ptr, "abcdefghi");
  void* h = malloc(36);
  xheap(NULL);
  free(h);
  // void* h1 = malloc(1);
  // xheap(NULL);
  // free(h);
  // xheap(NULL);
  // for(int i = 0; i < 10; i++) {
  //   ptr = malloc(1);
  //   if (ptr == NULL) {
  //     perror("malloc");
  //     return -1;
  //   };
  //   xheap(NULL);
  // }
}
