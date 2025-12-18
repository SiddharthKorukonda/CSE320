#include <stdlib.h>

#include "dosiero.h"
#include "debug.h"

/*
 * This file has been provided just to emphasize that only the function main()
 * should go in the file main.c.  If you like, you may put your code here;
 * if you want to do it a different way, that is OK -- just don't put any
 * functions (or define global variables) in main.c.
 */

int dosiero_main(int argc, char **argv) {
    // TO BE IMPLEMENTED
    fprintf(stderr, "You need to write the code!\n");
    debug("You have invoked '%s'", argv[0]);
    debug("This is an example of the use of the 'debug' macro.");
    debug("It is enabled when you build with 'make debug', otherwise it is silent.");
    return EXIT_FAILURE;
}

