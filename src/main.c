// lifeless - main.c
// Copyright (c) 2026 omrxm18 <omrxm18@proton.me>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arena.h"
#include "brain.h"
#include "complaints.h"
#include "triage.h"
#include "usage.h"
#include "life_support.h"
#include "parser.h"
#include "version.h"

// Exit codes: 0 success, 1 the program has errors, 2 bad usage or I/O
#define EXIT_PROGRAM_ERROR 1
#define EXIT_USAGE 2

// Parse, print the tree to stdout and any syntax errors to stderr. Returns the
// number of errors.
static int dump_tree(const char *path, const char *src, size_t len) {
  struct arena arena;
  struct complaints_list complaint;
  struct program *prog;
  int errors;

  arena_init(&arena);
  complaints_init(&complaint, &arena);

  prog = parse(src, len, &arena, &complaint);
  brain_print(prog, stdout);
  complaints_print(&complaint, path, stderr);

  errors = (int)complaint.count;
  arena_free(&arena);
  return errors;
}

/* Parse, then check. Prints every diagnostic to stderr and nothing else.
 * Returns the number of errors. The checker is skipped when the parser
 * already found errors, since a tree built from broken source would only
 * produce misleading checker errors. */
static int check_prog(const char *path, const char *src, size_t len) {
  struct arena arena;
  struct complaints_list complaint;
  struct program *prog;
  int errors;

  arena_init(&arena);
  complaints_init(&complaint, &arena);

  prog = parse(src, len, &arena, &complaint);
  if (complaint.count == 0)
    check(prog, &complaint);
  complaints_print(&complaint, path, stderr);

  errors = (int)complaint.count;
  arena_free(&arena);
  return errors;
}

/* Parse, check, and run. Returns 0, or 1 if parsing, checking, or the run
 * itself failed. Nothing runs when parsing or checking found errors. */
static int run_prog(const char *path, const char *src, size_t len) {
  struct arena arena;
  struct complaints_list complaint;
  struct program *prog;
  int status;

  arena_init(&arena);
  complaints_init(&complaint, &arena);

  prog = parse(src, len, &arena, &complaint);
  if (complaint.count == 0)
    check(prog, &complaint);

  if (complaint.count > 0) {
    complaints_print(&complaint, path, stderr);
    status = EXIT_PROGRAM_ERROR;
  } else {
    status = run(prog, &arena, path, stdout);
  }

  arena_free(&arena);
  return status;
}

int main(int argc, char **argv) {
  const char *path = NULL;
  int tree = 0;
  int check_only = 0;
  char *debug = getenv("LIFELESS_DEBUG");

  for (int i = 1; i < argc; i++) {
    const char *arg = argv[i];

    if (strcmp(arg, "--help") == 0) {
      print_usage(stdout);
      return EXIT_SUCCESS;
    }
    if (strcmp(arg, "--version") == 0) {
      printf("lifeless %s\n", LIFELESS_VERSION);
      return EXIT_SUCCESS;
    }
    if (strcmp(arg, "--check") == 0) {
      check_only = 1;
      continue;
    }
    if (debug) {
      if (strcmp(arg, "--tree") == 0) {
        tree = 1;
        continue;
      }
    }
    if (arg[0] == '-') {
      fprintf(stderr, "lifeless: unknown option '%s'\n", arg);
      print_usage(stderr);
      return EXIT_USAGE;
    }
    if (path) {
      fprintf(stderr, "lifeless: only one input file is allowed\n");
      return EXIT_USAGE;
    }
    path = arg;
  }

  if (!path) {
    print_usage(stderr);
    return EXIT_USAGE;
  }

  size_t len = 0;
  char *src = file_read_all(path, &len);
  if (!src) {
    fprintf(stderr, "lifeless: cannot read '%s': %s\n", path, strerror(errno));
    return EXIT_USAGE;
  }

  int status = EXIT_SUCCESS;

  if (tree) {
    if (dump_tree(path, src, len) > 0)
      status = EXIT_PROGRAM_ERROR;
  } else if (check_only) {
    if (check_prog(path, src, len) > 0)
      status = EXIT_PROGRAM_ERROR;
  } else {
    status = run_prog(path, src, len);
  }

  free(src);
  return status;
}