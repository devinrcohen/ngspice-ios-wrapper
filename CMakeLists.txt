cmake_minimum_required(VERSION 3.24)
project(ngspice_engine LANGUAGES C CXX)

# Prevent any accidental runtime checks
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(NGSPICE_ROOT ${CMAKE_CURRENT_LIST_DIR}/third_party/ngspice)

# Build a single static library
add_library(ngspice_engine STATIC)

set_property(TARGET ngspice_engine PROPERTY C_STANDARD 11)
set_property(TARGET ngspice_engine PROPERTY C_STANDARD_REQUIRED YES)

# ---- Configuration knobs ----
target_compile_features(ngspice_engine PRIVATE c_std_11)
set_target_properties(ngspice_engine PROPERTIES
  POSITION_INDEPENDENT_CODE ON
)

target_include_directories(ngspice_engine PRIVATE
  ${NGSPICE_ROOT}/src/maths/poly
)

# ngspice headers (you confirmed these exist)
target_include_directories(ngspice_engine PUBLIC
  ${CMAKE_CURRENT_LIST_DIR}/third_party/ngspice/src/include
  ${CMAKE_CURRENT_LIST_DIR}/third_party/ngspice/src/include/ngspice
)

target_include_directories(ngspice_engine PRIVATE
  ${NGSPICE_ROOT}/src/spicelib/devices
)

target_include_directories(ngspice_engine PRIVATE
  ${NGSPICE_ROOT}/src/include
)

# ---- Compile definitions to keep things minimal ----
# These are common “de-feature” switches; adjust as needed as you see errors.
target_compile_definitions(ngspice_engine PRIVATE
  # Avoid pulling in optional subsystems:
  NO_TCL
  NO_GNUREADLINE
  # If you see locale/wide-char issues, you can add:
  # HAVE_UNISTD_H=1
)

# ---- Source curation ----
# DO NOT use "file(GLOB_RECURSE ...)" long-term, but it is useful for the first bring-up.
# Start broad, then shrink.

# set(NGSPICE_ROOT ${CMAKE_CURRENT_LIST_DIR}/third_party/ngspice)

# Core engine areas (typical)
file(GLOB_RECURSE SPICELIB_SOURCES
  ${NGSPICE_ROOT}/src/spicelib/*.c
  ${NGSPICE_ROOT}/src/spicelib/*.cpp
)
file(GLOB_RECURSE MISC_SOURCES
  ${NGSPICE_ROOT}/src/misc/*.c
  ${NGSPICE_ROOT}/src/misc/*.cpp
)
file(GLOB_RECURSE STRING_SOURCES
  ${NGSPICE_ROOT}/src/string/*.c
  ${NGSPICE_ROOT}/src/string/*.cpp
)
file(GLOB_RECURSE MATHS_SOURCES
  ${NGSPICE_ROOT}/src/maths/*.c
  ${NGSPICE_ROOT}/src/maths/*.cpp
)

# Some minimal frontend may be required for command dispatch & vectors
file(GLOB_RECURSE FRONTEND_SOURCES
  ${NGSPICE_ROOT}/src/frontend/*.c
  ${NGSPICE_ROOT}/src/frontend/*.cpp
)

# Sharedspice embedding layer (name varies by version; include if present)
file(GLOB_RECURSE SHARED_SOURCES
  ${NGSPICE_ROOT}/src/sharedspice/*.c
  ${NGSPICE_ROOT}/src/sharedspice/*.cpp
)

# Add sources
target_sources(ngspice_engine PRIVATE
  ${SPICELIB_SOURCES}
  ${MISC_SOURCES}
  ${STRING_SOURCES}
  ${MATHS_SOURCES}
  ${FRONTEND_SOURCES}
  ${SHARED_SOURCES}
)

# ---- Exclusions (hard removals) ----
# Remove anything that is clearly out-of-scope and causes unwanted deps.

function(remove_matching_sources target regex)
  get_target_property(srcs ${target} SOURCES)
  if(NOT srcs)
    return()
  endif()
  set(filtered "")
  foreach(s IN LISTS srcs)
    if(NOT s MATCHES "${regex}")
      list(APPEND filtered "${s}")
    endif()
  endforeach()
  set_target_properties(${target} PROPERTIES SOURCES "${filtered}")
endfunction()

# Kill TCL/Tk/XSPICE/plot/terminal UI paths
remove_matching_sources(ngspice_engine ".*/tclspice/.*")
remove_matching_sources(ngspice_engine ".*/xspice/.*")
remove_matching_sources(ngspice_engine ".*/plot/.*")
remove_matching_sources(ngspice_engine ".*/hardcopy/.*")
remove_matching_sources(ngspice_engine ".*/terminal/.*")
remove_matching_sources(ngspice_engine ".*/readline/.*")

# Kill any mains / programs
remove_matching_sources(ngspice_engine ".*/main\\.c$")
remove_matching_sources(ngspice_engine ".*/ngspice\\.c$")
remove_matching_sources(ngspice_engine ".*/bin/.*")

# PSS (Periodic Steady-State) analysis is out of scope (DC/AC/TRAN only)
# devin 12/23/2025 - am i sure i don't want this?
remove_matching_sources(ngspice_engine ".*/analysis/dcpss\\.c$")
remove_matching_sources(ngspice_engine ".*/analysis/pss.*")
remove_matching_sources(ngspice_engine ".*/analysis/pss.*/.*")

# Optional analyses you likely don't need for an MVP
remove_matching_sources(ngspice_engine ".*/analysis/cktdisto\\.c$")
remove_matching_sources(ngspice_engine ".*/analysis/sens.*")
remove_matching_sources(ngspice_engine ".*/analysis/.*pz.*")
# Will probably want noise later but fine to leave out for MVP
remove_matching_sources(ngspice_engine ".*/analysis/noise.*")
remove_matching_sources(ngspice_engine ".*/analysis/cktspnoise\\.c$")
remove_matching_sources(ngspice_engine ".*/analysis/cktspdum\\.c$")

# KLU/SuiteSparse binding sources (not building KLU on iOS MVP)
remove_matching_sources(ngspice_engine ".*/bindCSC\\.c$")

#remove_matching_sources(ngspice_engine ".*/klu.*")
#remove_matching_sources(ngspice_engine ".*/KLU.*")


# Exclude all KLU/SuiteSparse CSC binding files (per-device)
# This might make the earlier ones redundant
remove_matching_sources(ngspice_engine ".*/devices/.*/.*bindCSC\\.c$")

# ---- C++ standard lib issues (e.g., hicumL2.cpp needing <cmath>) ----
# Ensure those files are compiled as C++ and have iOS sysroot include paths.
target_compile_features(ngspice_engine PRIVATE cxx_std_17)

# Exclude HICUM2 device (requires external "duals" AD library)
# Advanced compact models (exclude for MVP)
remove_matching_sources(ngspice_engine ".*/devices/hicum2/.*")
remove_matching_sources(ngspice_engine ".*/devices/hisim2/.*")
remove_matching_sources(ngspice_engine ".*/devices/hisimhv1/.*")
remove_matching_sources(ngspice_engine ".*/devices/vbic/.*")

# Legacy frontend UID / circuit bookkeeping (requires circuits.h)
remove_matching_sources(ngspice_engine ".*/parser/ifnewuid\\.c$")

# Parser module expects IFdevice::registry_entry (device registry feature not enabled)
remove_matching_sources(ngspice_engine ".*/parser/inp2n\\.c$")

# Exclude bundled KLU/SuiteSparse implementation
remove_matching_sources(ngspice_engine ".*/maths/KLU/.*")
remove_matching_sources(ngspice_engine ".*/maths/AMD/.*")
remove_matching_sources(ngspice_engine ".*/maths/COLAMD/.*")
remove_matching_sources(ngspice_engine ".*/maths/BTF/.*")
remove_matching_sources(ngspice_engine ".*/maths/SuiteSparse.*")
remove_matching_sources(ngspice_engine ".*/maths/UFconfig.*")

# iOS provides dup2() in libc; exclude ngspice shim that is not C99-clean
remove_matching_sources(ngspice_engine ".*/misc/dup2\\.c$")

# Exclude C complex math / symbolic math (Apple SDK does not support C99 complex fully)
# This removes symbolic derivative math; not required for analysis, numerical
# solving, or data extraction
remove_matching_sources(ngspice_engine ".*/maths/cmaths/.*")
remove_matching_sources(ngspice_engine ".*/maths/deriv/.*")

# Linux/GNU FPU diagnostic; not applicable on iOS
remove_matching_sources(ngspice_engine ".*/maths/misc/test_accuracy\\.c$")

# Exclude all CLI/UI frontend code (X11 help, readline, interactive interpreter)
remove_matching_sources(ngspice_engine ".*/frontend/.*")
remove_matching_sources(ngspice_engine ".*/xspice/.*")
remove_matching_sources(ngspice_engine ".*/tcltk/.*")

# ---- Warnings / sanity (optional) ----
target_compile_options(ngspice_engine PRIVATE
  -Wno-deprecated-declarations
  -Wno-unused-parameter
  -Wno-macro-redefined
  $<$<COMPILE_LANGUAGE:C>:-include;${CMAKE_CURRENT_LIST_DIR}/cmake/ngspice_force_includes.h>
  $<$<COMPILE_LANGUAGE:CXX>:-include;${CMAKE_CURRENT_LIST_DIR}/cmake/ngspice_force_includes.h>
)

# Force a modern C standard so <complex.h> provides 'complex', creal, cimag, etc.
target_compile_options(ngspice_engine PRIVATE
  $<$<COMPILE_LANGUAGE:C>:-std=gnu11>
)

# iOS frameworks (usually none needed for pure compute)
# target_link_libraries(ngspice_engine PRIVATE "-framework Foundation")

# Sparse package intentionally redefines complex macros; silence clang for that subtree only.
#set_source_files_properties(
#  ${NGSPICE_ROOT}/src/maths/sparse/spalloc.c
#  ${NGSPICE_ROOT}/src/maths/sparse/spbuild.c
#  ${NGSPICE_ROOT}/src/maths/sparse/spfactor.c
#  ${NGSPICE_ROOT}/src/maths/sparse/spoutput.c
#  ${NGSPICE_ROOT}/src/maths/sparse/spsolve.c
#  ${NGSPICE_ROOT}/src/maths/sparse/sputils.c
#  ${NGSPICE_ROOT}/src/maths/sparse/sputil2.c
#  PROPERTIES COMPILE_OPTIONS "-Wno-macro-redefined"
# )
