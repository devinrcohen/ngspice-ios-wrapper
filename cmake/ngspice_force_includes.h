#pragma once

/* Force-included before all C/C++ translation units in this build.
   Keeps C99 strict builds happy without patching upstream sources. */

#include <stdlib.h>
#include <unistd.h>
#include <ctype.h>
#include <sys/time.h>
#include <complex.h>

#ifndef complex
  #define complex _Complex
#endif

