# toolchain.cmake: clang on this machine aimed at 64-bit Linux (x86-64), against the sysroot SYSROOT (the Steam
# Runtime 3's, glibc 2.31), linked with LLVM's ld.lld: LLD. LLVM is the folder of llvm-ar: macOS's own ar makes no
# index of a Linux library's names.
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR x86_64)
set(CMAKE_C_COMPILER clang)
set(CMAKE_C_COMPILER_TARGET x86_64-linux-gnu)
set(CMAKE_AR ${LLVM}/llvm-ar)
set(CMAKE_RANLIB ${LLVM}/llvm-ranlib)
set(CMAKE_SYSROOT ${SYSROOT})
set(CMAKE_EXE_LINKER_FLAGS_INIT "--ld-path=${LLD}")
set(CMAKE_FIND_ROOT_PATH ${SYSROOT})
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_TRY_COMPILE_PLATFORM_VARIABLES SYSROOT LLD LLVM)
