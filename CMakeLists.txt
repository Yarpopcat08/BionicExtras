cmake_minimum_required(VERSION 3.20)

# Default to a release build for single-config generators.
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# Keep libintl inside the single shared object by using the static C++ runtime.
if(NOT DEFINED ANDROID_STL)
    set(ANDROID_STL c++_static CACHE STRING "Android STL")
endif()

project(bionicextras LANGUAGES C CXX ASM)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# -Oz is not supported by every compiler; fall back to -Os when it is rejected.
include(CheckCompilerFlag)

check_compiler_flag(C "-Oz" BIONIC_EXTRAS_C_SUPPORTS_OZ)
check_compiler_flag(CXX "-Oz" BIONIC_EXTRAS_CXX_SUPPORTS_OZ)

if(BIONIC_EXTRAS_C_SUPPORTS_OZ)
    set(BIONIC_EXTRAS_C_COLD_OPT "-Oz")
else()
    set(BIONIC_EXTRAS_C_COLD_OPT "-Os")
endif()

if(BIONIC_EXTRAS_CXX_SUPPORTS_OZ)
    set(BIONIC_EXTRAS_CXX_COLD_OPT "-Oz")
else()
    set(BIONIC_EXTRAS_CXX_COLD_OPT "-Os")
endif()

# Map the Android ABI (or the host processor) to the ucontext implementation.
if(ANDROID)
    if(ANDROID_ABI STREQUAL "arm64-v8a")
        set(BIONIC_EXTRAS_ARCH aarch64)
    elseif(ANDROID_ABI STREQUAL "armeabi-v7a")
        set(BIONIC_EXTRAS_ARCH arm)
    elseif(ANDROID_ABI STREQUAL "x86_64")
        set(BIONIC_EXTRAS_ARCH x86_64)
    elseif(ANDROID_ABI STREQUAL "x86")
        set(BIONIC_EXTRAS_ARCH x86)
    else()
        message(FATAL_ERROR "Unsupported ANDROID_ABI: ${ANDROID_ABI}")
    endif()
else()
    string(TOLOWER "${CMAKE_SYSTEM_PROCESSOR}" _bionic_extras_processor)
    if(_bionic_extras_processor MATCHES "^(aarch64|arm64|arm64-v8a)$")
        set(BIONIC_EXTRAS_ARCH aarch64)
    elseif(_bionic_extras_processor MATCHES "^(arm|armv7|armv7-a|armeabi-v7a)$")
        set(BIONIC_EXTRAS_ARCH arm)
    elseif(_bionic_extras_processor MATCHES "^(x86_64|amd64)$")
        set(BIONIC_EXTRAS_ARCH x86_64)
    elseif(_bionic_extras_processor MATCHES "^(x86|i[3-6]86)$")
        set(BIONIC_EXTRAS_ARCH x86)
    else()
        message(FATAL_ERROR "Unsupported processor: ${CMAKE_SYSTEM_PROCESSOR}")
    endif()
endif()

set(BIONIC_SOURCES
        glibc/__ctype_b_loc.c
        glibc/__ctype_tolower_loc.c
        glibc/__xpg_basename.c
        glibc/__xpg_strerror_r.c
        glibc/bionic.c
        glibc/dl_find_object.c
        glibc/locale.c
        glibc/wchar.c
        glibc/isoc23_stuff.c
        glibc/gnu_get_libc_version.c
)

set(PTHREAD_SOURCES
    pthread/pthread_cancel.c
    pthread/pthread_setcancelstate.c
    pthread/pthread_setcanceltype.c
    pthread/pthread_testcancel.c
)

set(UCONTEXT_SOURCES
    ucontext/libucontext_posix.c
    ucontext/arch/${BIONIC_EXTRAS_ARCH}/getcontext.S
    ucontext/arch/${BIONIC_EXTRAS_ARCH}/setcontext.S
    ucontext/arch/${BIONIC_EXTRAS_ARCH}/swapcontext.S
    ucontext/arch/${BIONIC_EXTRAS_ARCH}/makecontext.c
)

if(BIONIC_EXTRAS_ARCH STREQUAL "x86")
    list(APPEND UCONTEXT_SOURCES ucontext/arch/x86/startcontext.S)
else()
    list(APPEND UCONTEXT_SOURCES
        ucontext/arch/${BIONIC_EXTRAS_ARCH}/trampoline.c
    )
endif()

add_library(bionicextras SHARED
    main.c
    libresolv/libresolv.c
    libintl-lite/libintl.cpp
    ${BIONIC_SOURCES}
    ${PTHREAD_SOURCES}
    ${UCONTEXT_SOURCES}
)

set_target_properties(bionicextras PROPERTIES
    OUTPUT_NAME bionicextras
    C_VISIBILITY_PRESET hidden
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN ON
)

target_include_directories(bionicextras PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/ucontext/arch/${BIONIC_EXTRAS_ARCH}
)

target_compile_definitions(bionicextras PRIVATE
    EXPORT_UNPREFIXED
)

target_compile_options(bionicextras PRIVATE
    -Wall
    -Wextra
    $<$<COMPILE_LANGUAGE:C,CXX>:$<$<CONFIG:Release>:-Os>>
    $<$<COMPILE_LANGUAGE:C,CXX>:$<$<CONFIG:Release>:-flto>>
    $<$<CONFIG:Release>:-fomit-frame-pointer>
)

# Hot paths: inlining and branch layout matter more than a few hundred bytes.
set(BIONIC_EXTRAS_HOT_SOURCES
        glibc/bionic.c
        glibc/dl_find_object.c
    pthread/pthread_cancel.c
    pthread/pthread_setcancelstate.c
    pthread/pthread_setcanceltype.c
    pthread/pthread_testcancel.c
    ucontext/libucontext_posix.c
    ucontext/arch/${BIONIC_EXTRAS_ARCH}/makecontext.c
)

# Cold or data-dominated C code: prioritize size.
set(BIONIC_EXTRAS_COLD_SOURCES
    main.c
    libresolv/libresolv.c
        glibc/__ctype_b_loc.c
        glibc/__ctype_tolower_loc.c
        glibc/__xpg_basename.c
        glibc/__xpg_strerror_r.c
        glibc/locale.c
        glibc/wchar.c
        glibc/gnu_get_libc_version.c
)

set_source_files_properties(${BIONIC_EXTRAS_HOT_SOURCES} PROPERTIES
    COMPILE_OPTIONS "$<$<CONFIG:Release>:-O2>"
)

set_source_files_properties(${BIONIC_EXTRAS_COLD_SOURCES} PROPERTIES
    COMPILE_OPTIONS "$<$<CONFIG:Release>:${BIONIC_EXTRAS_C_COLD_OPT}>"
)

# libintl-lite is third-party and has a couple of intentionally unused params.
set_source_files_properties(libintl-lite/libintl.cpp PROPERTIES
    COMPILE_OPTIONS "$<$<CONFIG:Release>:${BIONIC_EXTRAS_CXX_COLD_OPT}>;-Wno-unused-parameter"
)

# The trampoline depends on register allocation details; keep it optimized even
# in Debug builds and never let the compiler add a frame pointer.
if(NOT BIONIC_EXTRAS_ARCH STREQUAL "x86")
    set_source_files_properties(
        ucontext/arch/${BIONIC_EXTRAS_ARCH}/trampoline.c
        PROPERTIES COMPILE_OPTIONS "-O2;-fomit-frame-pointer"
    )
endif()

target_link_libraries(bionicextras PRIVATE dl)

target_link_options(bionicextras PRIVATE
    $<$<CONFIG:Release>:-Os>
    $<$<CONFIG:Release>:-flto>
    $<$<CONFIG:Release>:-Wl,--strip-all>
)
