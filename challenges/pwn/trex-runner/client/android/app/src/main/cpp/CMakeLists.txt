cmake_minimum_required(VERSION 3.22.1)
project(trexcore)

# The SAME deterministic core the server runs as WASM — single source of truth.
set(CORE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../../../../core)

add_library(gamecore SHARED
    native-bridge.cpp
    ${CORE_DIR}/src/game_core.cpp)

target_include_directories(gamecore PRIVATE ${CORE_DIR}/include)

# Symbols are intentionally kept (no -fvisibility=hidden, plus -g for debug info):
# the intended solve is to hook the live core with Frida, not to reverse a
# stripped binary. The APK also ships the .so unstripped (see app/build.gradle.kts
# `keepDebugSymbols`). For a tougher challenge, hide symbols / add an obfuscator
# (e.g. OLLVM) here — see README.
target_compile_options(gamecore PRIVATE -O2 -g -fno-rtti -fno-exceptions)

find_library(log-lib log)
target_link_libraries(gamecore ${log-lib})
