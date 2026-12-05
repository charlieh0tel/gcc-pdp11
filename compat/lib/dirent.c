#include <dirent.h>

extern void native_closedir(DIR *) __asm__("_closedir");

int closedir(DIR *dir) {
  native_closedir(dir);
  return 0;
}
