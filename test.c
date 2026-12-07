#include "melloc.h"

int main() {
  void * ptr =  malloc(10);
  if (ptr == NULL) {
    perror("malloc");
    return -1;
  };
  strcpy(ptr, "abcdefghi");
  void* h = malloc(1);
  free(ptr);
}
