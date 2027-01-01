cmake_minimum_required(VERSION 3.10)
project(alpina_carwith_nbt LANGUAGES CXX)

# Strict C++98 matches QNX SDP 6.5.0 GCC 4.4.2 (`-V4.4.2,gcc_ntox86_cpp -lang-c++`).
if(CMAKE_SYSTEM_NAME STREQUAL "QNX")
    if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4 OR NOT CMAKE_SYSTEM_PROCESSOR STREQUAL "x86")
        message(FATAL_ERROR "The HU_NBT target requires a 32-bit QNX x86 compiler")
    endif()
    # Avoid a second, unwrapped -std flag on older qcc drivers. Pass the
    # language mode and warnings directly to GCC through -Wc.
    add_compile_options(-Wc,-Wall,-Wextra,-Werror,-pedantic,-std=c++98)
    add_definitions(-D_QNX_SOURCE)
else()
    set(CMAKE_CXX_STANDARD 98)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
    set(CMAKE_CXX_EXTENSIONS OFF)
    add_compile_options(-Wall -Wextra -Werror -pedantic)
    add_definitions(-D_POSIX_C_SOURCE=200809L)
endif()

add_library(alpina_nbt STATIC
    src/core.cpp
    src/idrive_hmi.cpp
    src/carwith.cpp
    src/carlife_pb.cpp
    src/json.cpp
    src/config.cpp
    src/carlife_client.cpp
    src/probe_socket.cpp
    src/qnx_hal_stub.cpp
    src/replay.cpp
)

target_include_directories(alpina_nbt PUBLIC include)
if(CMAKE_SYSTEM_NAME STREQUAL "QNX")
    target_link_libraries(alpina_nbt PUBLIC socket)
else()
    find_package(Threads REQUIRED)
    target_link_libraries(alpina_nbt PUBLIC Threads::Threads)
endif()

add_executable(alpina_carwith_nbt src/main.cpp)
target_link_libraries(alpina_carwith_nbt PRIVATE alpina_nbt)

include(CTest)
if(BUILD_TESTING AND (NOT CMAKE_CROSSCOMPILING OR CMAKE_CROSSCOMPILING_EMULATOR))
    add_executable(alpina_parity_tests tests/parity_tests.cpp)
    target_link_libraries(alpina_parity_tests PRIVATE alpina_nbt)
    target_compile_definitions(alpina_parity_tests PRIVATE
        ALPINA_OEM_REPLAY_PATH="${CMAKE_CURRENT_SOURCE_DIR}/../../packages/nbt_sim/examples/oem.json"
        ALPINA_EXAMPLE_CONFIG_PATH="${CMAKE_CURRENT_SOURCE_DIR}/../../config/alpina_b3_nbt.example.json"
    )
    add_test(NAME alpina_parity_tests COMMAND alpina_parity_tests)
    set_tests_properties(alpina_parity_tests PROPERTIES TIMEOUT 20)
    if(NOT CMAKE_CROSSCOMPILING)
        # Optional, explicit cross-language check via tests/codec_parity.py.
        add_executable(alpina_codec_cases tests/codec_cases.cpp)
        target_link_libraries(alpina_codec_cases PRIVATE alpina_nbt)
        add_executable(alpina_socket_tests tests/socket_tests.cpp)
        target_include_directories(alpina_socket_tests PRIVATE src)
        target_link_libraries(alpina_socket_tests PRIVATE alpina_nbt)
        add_test(NAME alpina_socket_tests COMMAND alpina_socket_tests)
        set_tests_properties(alpina_socket_tests PROPERTIES TIMEOUT 20)
        if(CMAKE_VERSION VERSION_GREATER_EQUAL "3.12")
            find_package(Python3 3.8 COMPONENTS Interpreter QUIET)
            if(Python3_Interpreter_FOUND)
                add_test(NAME alpina_probe_loopback COMMAND "${Python3_EXECUTABLE}"
                    "${CMAKE_CURRENT_SOURCE_DIR}/../../tests/probe_loopback.py" $<TARGET_FILE:alpina_carwith_nbt>)
                set_tests_properties(alpina_probe_loopback PROPERTIES TIMEOUT 50)
            endif()
        endif()
    endif()
endif()
