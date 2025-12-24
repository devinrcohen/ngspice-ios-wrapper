#pragma once

/*
  Force-included before all C/C++ translation units in this build.

  Purpose:
  - Provide consistent platform headers for iOS.
  - Ensure complex math symbols are visible everywhere.
  - Ensure ngspice memory macros are visible for files that assume them indirectly.

  IMPORTANT:
  - Do NOT undef isnan/isinf here. Apple defines them as macros and ngspice code
    legitimately calls them. Instead, missing_math.h is patched to avoid declaring
    them as functions when the SDK provides macros.
*/

#include <stdlib.h>
#include <unistd.h>
#include <ctype.h>
#include <sys/time.h>
#include <math.h>
#include <complex.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

bool AlmostEqualUlps(double A, double B, int maxUlps);

#ifdef __cplusplus
}
#endif

/* ngspice allocation helpers (TMALLOC/RALLOC/etc.) */
#include "ngspice/memory.h"

/* Some ngspice code expects the C99 keyword name 'complex'. */
#ifndef complex
  #define complex _Complex
#endif
