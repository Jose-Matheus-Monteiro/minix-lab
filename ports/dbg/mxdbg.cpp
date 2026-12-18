#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <execinfo.h>
namespace FX {
void fxerror(const char* format, ...) {
  va_list a; va_start(a, format); vfprintf(stderr, format, a); va_end(a);
  void* bt[40]; int n = backtrace(bt, 40);
  fprintf(stderr, "MXBT");
  for (int i = 0; i < n; i++) fprintf(stderr, " %p", bt[i]);
  fprintf(stderr, "\n");
  abort();
}
}
