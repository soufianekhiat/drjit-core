/*
    src/halide_api.cpp -- Dynamic interface to Halide

    Copyright (c) 2022 Wenzel Jakob <wenzel.jakob@epfl.ch>

    All rights reserved. Use of this source code is governed by a BSD-style
    license that can be found in the LICENSE file.
*/

#define DR_HALIDE_SYM(...) __VA_ARGS__ = nullptr;

#include "halide_api.h"
#include "internal.h"
#include "log.h"

#if defined(_WIN32)
#  include <windows.h>
#else
#  include <dlfcn.h>
#endif

#define EXPAND

#define LOAD_IMPL(api, name)                                                   \
    name = decltype(name)(dlsym(handle, #name));                               \
    jitc_halide_has_##api &= name != nullptr

#define EVAL(x) x
#define LOAD(api, name) EVAL(LOAD_IMPL(api, name))

#define CLEAR(name) name = nullptr;

/// Otherwise, resolve LLVM symbols dynamically
static void *jitc_halide_handle = nullptr;
static bool jitc_halide_has_core = false;
static bool jitc_halide_has_version = false;
static bool jitc_halide_has_mcjit = false;
static bool jitc_halide_has_orcv2 = false;
static bool jitc_halide_has_pb_legacy = false;
static bool jitc_halide_has_pb_new = false;

int jitc_halide_version_major = -1;
int jitc_halide_version_minor = -1;
int jitc_halide_version_patch = -1;

bool jitc_halide_api_init() {
    if (!jitc_halide_handle) {
#if defined(_WIN32)
        const char *halide_fname = "LLVM-C.dll", *halide_glob = nullptr;
#elif defined(__linux__)
        const char *halide_fname = "libLLVM.so",
                   *halide_glob = "/usr/lib/x86_64-linux-gnu/libLLVM*.so.*";
#elif defined(__APPLE__) && defined(__x86_64__)
        const char *halide_fname = "libLLVM.dylib",
                   *halide_glob = "/usr/local/Cellar/halide/*/lib/libLLVM.dylib";
#elif defined(__APPLE__) && defined(__aarch64__)
        const char *halide_fname = "libLLVM.dylib",
                   *halide_glob = "/opt/homebrew/Cellar/halide/*/lib/libLLVM.dylib";
#endif

#if !defined(_WIN32)
        // Don't dlopen libLLVM.so if it was loaded by another library
        if (dlsym(RTLD_NEXT, "LLVMDisposeMessage"))
            jitc_halide_handle = RTLD_NEXT;
#endif

        if (!jitc_halide_handle) {
            jitc_halide_handle =
                jitc_find_library(halide_fname, halide_glob, "DRJIT_LIBLLVM_PATH");

            if (!jitc_halide_handle) // LLVM library cannot be loaded, give up
                return false;
        }
    }

    jitc_halide_has_core = true;
    jitc_halide_has_version = true;
    jitc_halide_has_mcjit = true;
    jitc_halide_has_orcv2 = true;
    jitc_halide_has_pb_legacy = true;
    jitc_halide_has_pb_new = true;
    jitc_halide_version_major = -1;
    jitc_halide_version_minor = -1;
    jitc_halide_version_patch = -1;

    void *handle = jitc_halide_handle;
    LOAD(core, LLVMLinkInMCJIT);
    LOAD(core, LLVMInitializeDrJitAsmPrinter);
    LOAD(core, LLVMInitializeDrJitDisassembler);
    LOAD(core, LLVMInitializeDrJitTarget);
    LOAD(core, LLVMInitializeDrJitTargetInfo);
    LOAD(core, LLVMInitializeDrJitTargetMC);
    LOAD(core, LLVMCreateMessage);
    LOAD(core, LLVMDisposeMessage);
    LOAD(core, LLVMGetDefaultTargetTriple);
    LOAD(core, LLVMGetHostCPUName);
    LOAD(core, LLVMGetHostCPUFeatures);
    LOAD(core, LLVMGetGlobalContext);
    LOAD(core, LLVMCreateDisasm);
    LOAD(core, LLVMDisasmDispose);
    LOAD(core, LLVMSetDisasmOptions);
    LOAD(core, LLVMAddModule);
    LOAD(core, LLVMDisposeModule);
    LOAD(core, LLVMCreateMemoryBufferWithMemoryRange);
    LOAD(core, LLVMParseIRInContext);
    LOAD(core, LLVMPrintModuleToString);
    LOAD(core, LLVMGetGlobalValueAddress);
    LOAD(core, LLVMRemoveModule);
    LOAD(core, LLVMDisasmInstruction);
    LOAD(core, LLVMVerifyModule);
    LOAD(core, LLVMDisposeTargetMachine);

    LOAD(version, LLVMGetVersion);


	jitc_halide_version_major = ( int )HALIDE_VERSION_MAJOR;
	jitc_halide_version_minor = ( int )HALIDE_VERSION_MINOR;
	jitc_halide_version_patch = ( int )HALIDE_VERSION_PATCH;

	jitc_halide_llvm_version_major = Halide::get_llvm_version();

    return true;
}

void jitc_halide_api_shutdown() {
    if (!jitc_halide_handle)
        return;

    CLEAR(LLVMLinkInMCJIT);
    CLEAR(LLVMInitializeDrJitAsmPrinter);
    CLEAR(LLVMInitializeDrJitDisassembler);
    CLEAR(LLVMInitializeDrJitTarget);
    CLEAR(LLVMInitializeDrJitTargetInfo);
    CLEAR(LLVMInitializeDrJitTargetMC);
    CLEAR(LLVMCreateMessage);
    CLEAR(LLVMDisposeMessage);
    CLEAR(LLVMGetDefaultTargetTriple);
    CLEAR(LLVMGetHostCPUName);
    CLEAR(LLVMGetHostCPUFeatures);
    CLEAR(LLVMGetGlobalContext);
    CLEAR(LLVMCreateDisasm);
    CLEAR(LLVMDisasmDispose);
    CLEAR(LLVMSetDisasmOptions);
    CLEAR(LLVMAddModule);
    CLEAR(LLVMDisposeModule);
    CLEAR(LLVMCreateMemoryBufferWithMemoryRange);
    CLEAR(LLVMParseIRInContext);
    CLEAR(LLVMPrintModuleToString);
    CLEAR(LLVMGetGlobalValueAddress);
    CLEAR(LLVMRemoveModule);
    CLEAR(LLVMDisasmInstruction);
    CLEAR(LLVMVerifyModule);
    CLEAR(LLVMDisposeTargetMachine);

    // Version
    CLEAR(LLVMGetVersion);

    // Legacy pass manager
    CLEAR(LLVMCreatePassManager);
    CLEAR(LLVMRunPassManager);
    CLEAR(LLVMDisposePassManager);
    CLEAR(LLVMAddLICMPass);

    // New pass manager
    CLEAR(LLVMCreatePassBuilderOptions);
    CLEAR(LLVMPassBuilderOptionsSetLoopVectorization);
    CLEAR(LLVMPassBuilderOptionsSetLoopUnrolling);
    CLEAR(LLVMPassBuilderOptionsSetSLPVectorization);
    CLEAR(LLVMDisposePassBuilderOptions);
    CLEAR(LLVMRunPasses);

    // MCJIT
    CLEAR(LLVMModuleCreateWithName);
    CLEAR(LLVMGetExecutionEngineTargetMachine);
    CLEAR(LLVMCreateMCJITCompilerForModule);
    CLEAR(LLVMCreateSimpleMCJITMemoryManager);
    CLEAR(LLVMDisposeExecutionEngine);
    CLEAR(LLVMGetFunctionAddress);

    // ORCv2
    CLEAR(LLVMGetTargetFromTriple);
    CLEAR(LLVMCreateTargetMachine);
    CLEAR(LLVMOrcCreateNewThreadSafeContext);
    CLEAR(LLVMOrcDisposeThreadSafeContext);
    CLEAR(LLVMOrcCreateNewThreadSafeModule);
    CLEAR(LLVMOrcJITTargetMachineBuilderCreateFromTargetMachine);
    CLEAR(LLVMOrcCreateLLJITBuilder);
    CLEAR(LLVMOrcLLJITBuilderSetJITTargetMachineBuilder);
    CLEAR(LLVMOrcCreateLLJIT);
    CLEAR(LLVMGetErrorMessage);
    CLEAR(LLVMOrcLLJITAddLLVMIRModule);
    CLEAR(LLVMOrcLLJITLookup);
    CLEAR(LLVMOrcLLJITGetMainJITDylib);
    CLEAR(LLVMOrcLLJITBuilderSetObjectLinkingLayerCreator);
    CLEAR(LLVMOrcCreateRTDyldObjectLinkingLayerWithMCJITMemoryManagerLikeCallbacks);
    CLEAR(LLVMOrcDisposeLLJIT);
    CLEAR(LLVMOrcJITDylibClear);

#if !defined(_WIN32)
    if (jitc_halide_handle != RTLD_NEXT)
        dlclose(jitc_halide_handle);
#else
    FreeLibrary((HMODULE) jitc_halide_handle);
#endif

    jitc_halide_handle = nullptr;
    jitc_halide_has_core = false;
    jitc_halide_has_version = false;
    jitc_halide_has_mcjit = false;
    jitc_halide_has_orcv2 = false;
    jitc_halide_has_pb_legacy = false;
    jitc_halide_has_pb_new = false;
    jitc_halide_version_major = -1;
    jitc_halide_version_minor = -1;
    jitc_halide_version_patch = -1;
}

bool jitc_halide_api_has_core() { return jitc_halide_has_core; }
bool jitc_halide_api_has_mcjit() { return jitc_halide_has_mcjit; }
bool jitc_halide_api_has_orcv2() { return jitc_halide_has_orcv2; }
bool jitc_halide_api_has_pb_legacy() { return jitc_halide_has_pb_legacy; }
bool jitc_halide_api_has_pb_new() { return jitc_halide_has_pb_new; }

#endif
