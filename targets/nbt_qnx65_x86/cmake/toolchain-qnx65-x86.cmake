# CMake toolchain file for BMW HU_NBT (QNX SDP 6.5.0, 32-bit x86, GCC 4.4.2).
# Source the licensed SDP environment first. qcc selects target headers via QNX_TARGET.

set(CMAKE_SYSTEM_NAME QNX)
set(CMAKE_SYSTEM_PROCESSOR x86)

if(NOT IS_ABSOLUTE "$ENV{QNX_HOST}" OR NOT IS_ABSOLUTE "$ENV{QNX_TARGET}"
   OR NOT EXISTS "$ENV{QNX_HOST}/usr/bin/qcc" OR NOT IS_DIRECTORY "$ENV{QNX_TARGET}/x86"
   OR NOT EXISTS "$ENV{QNX_HOST}/usr/bin/ntox86-ar"
   OR NOT EXISTS "$ENV{QNX_HOST}/usr/bin/ntox86-ranlib"
   OR NOT IS_DIRECTORY "$ENV{QNX_TARGET}/usr/include")
    message(FATAL_ERROR "Set QNX_HOST and QNX_TARGET from your QNX 6.5.0 SDP before cross-compiling.")
endif()

set(QNX_HOST "$ENV{QNX_HOST}")
set(QNX_TARGET "$ENV{QNX_TARGET}")

set(CMAKE_CXX_COMPILER "${QNX_HOST}/usr/bin/qcc")
set(CMAKE_CXX_FLAGS_INIT "-V4.4.2,gcc_ntox86_cpp -lang-c++")

set(CMAKE_AR "$ENV{QNX_HOST}/usr/bin/ntox86-ar" CACHE FILEPATH "QNX x86 archiver")
set(CMAKE_RANLIB "$ENV{QNX_HOST}/usr/bin/ntox86-ranlib" CACHE FILEPATH "QNX x86 ranlib")
set(CMAKE_FIND_ROOT_PATH "$ENV{QNX_TARGET}/x86" "$ENV{QNX_TARGET}")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
