# CMake toolchain file for BMW HU_NBT (QNX SDP 6.5.0, 32-bit x86, GCC 4.4.2).
# Flags verified from `valinet/nbt-aacp` (`scripts/build_qnx.py`).
# Requires a legitimately installed QNX 6.5.0 SDP with QNX_HOST and QNX_TARGET set.
# Typical QNX runtime link libraries: -lsocket -lm -lusbdi
# Optional local HU_NBT HMI libs (copy from your own NBT; never commit):
#   /opt/hmi/lib/libAppFramework.A.so
#   /opt/hmi/lib/libCoreFramework.A.so

set(CMAKE_SYSTEM_NAME QNX)
set(CMAKE_SYSTEM_PROCESSOR x86)

if(NOT DEFINED ENV{QNX_HOST} OR NOT DEFINED ENV{QNX_TARGET})
    message(FATAL_ERROR "Set QNX_HOST and QNX_TARGET from your QNX 6.5.0 SDP before cross-compiling.")
endif()

set(QNX_HOST "$ENV{QNX_HOST}")
set(QNX_TARGET "$ENV{QNX_TARGET}")

set(CMAKE_C_COMPILER "${QNX_HOST}/usr/bin/qcc")
set(CMAKE_CXX_COMPILER "${QNX_HOST}/usr/bin/qcc")
set(CMAKE_C_FLAGS_INIT "-V4.4.2,gcc_ntox86 -D_QNX_SOURCE")
set(CMAKE_CXX_FLAGS_INIT "-V4.4.2,gcc_ntox86_cpp -lang-c++ -D_QNX_SOURCE")

set(CMAKE_FIND_ROOT_PATH "${QNX_TARGET}")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
