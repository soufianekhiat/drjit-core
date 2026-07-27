/*
    src/halide.h -- halide backend functionality

    Copyright (c) 2021 Wenzel Jakob <wenzel.jakob@epfl.ch>

    All rights reserved. Use of this source code is governed by a BSD-style
    license that can be found in the LICENSE file.
*/

#pragma once

#include <stdlib.h>
#include <stdint.h>
#include <vector>

// Forward declarations
struct Task;
struct Kernel;

/// Current top-level task in the task queue
extern Task *jitc_task;

/// Attempt to dynamically load halide into the process
extern bool jitc_halide_api_init();

/// Free any resources allocated by jitc_halide_api_init()
extern void jitc_halide_api_shutdown();

/// String describing the halide target
extern char *jitc_halide_target_triple;

/// Target CPU string used by the halide backend
extern char *jitc_halide_target_cpu;

/// Target GPU string used by the halide backend
extern char *jitc_halide_target_cpu;

/// Target feature string used by the halide backend
extern char *jitc_halide_target_features;

/// halide version (parts can equal -1, which means: not sure)
extern int jitc_halide_version_major;
extern int jitc_halide_version_minor;
extern int jitc_halide_version_patch;
/// halide llvm version
extern int jitc_halide_llvm_version_major;

/// Pre-generated strings for use by the template engine

/// String of all ones, for different variable types
extern char **jitc_halide_ones_str;

/// <i32 0, i32 1, ... > (up to the current vector width)
extern char *jitc_halide_u32_arange_str;

/// <i32 width, i32 width, ... > (up to the current vector width)
extern char *jitc_halide_u32_width_str;

extern uint32_t jitc_halide_block_size;

/// Try to load initialize halide backend
extern bool jitc_halide_init();

/// Shut down the halide backend
extern void jitc_halide_shutdown();

/// Compile the current IR string and store the resulting kernel into `kernel`
extern void jitc_halide_compile(Kernel &kernel);

/// Dump disassembly for the given kernel
extern void jitc_halide_disasm(const Kernel &kernel);

/// Override the target architecture
extern void jitc_halide_set_target(const char *target,
                                 const char *target_features,
                                 uint32_t vector_width);

/// Insert a ray tracing function call into the halide program
extern void jitc_halide_ray_trace(uint32_t func, uint32_t scene, int shadow_ray,
                                const uint32_t *in, uint32_t *out);
