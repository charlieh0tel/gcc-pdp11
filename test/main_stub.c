/* GCC calls __main from main. libgcc's version needs atexit, which the
   2.11BSD libc does not have. C programs have no constructors to run. */
void __main(void) {}
