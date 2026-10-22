#ifndef LIFELESS_USAGE_H
#define LIFELESS_USAGE_H

#include <stdio.h>
#include <stdlib.h>

static inline void print_debug(FILE *out) {
  fprintf(out,
          "debug options:\n"
          "  --ast        print the syntax tree without running\n");
}

static inline void print_usage(FILE *out) {
  char *debug = getenv("LIFELESS_DEBUG");
  fprintf(out,
          "usage: lifeless [options] file.lfs\n"
          "\n"
          "options:\n"
          "  --help       show this help\n"
          "  --version    show the version\n"
          "  --check      check the program for errors without running it\n"
          "\n");

          if (debug)
            print_debug(out);
          else 
            fprintf(out,
          "to display and use debug options run with LIFELESS_DEBUG=1\n");
}

#endif