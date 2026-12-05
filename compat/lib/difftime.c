/* Apart from time.c, because floating point pulls fltfmt.o. */

#include <time.h>

double difftime(time_t later, time_t earlier) {
  return (double)later - (double)earlier;
}
