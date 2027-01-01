cmake_minimum_required(VERSION 3.10)
project(alpina_carwith_nbt LANGUAGES CXX)

# Strict C++98 matches QNX SDP 6.5.0 GCC 4.4.2 (`-V4.4.2,gcc_ntox86_cpp -lang-c++`).
set(CMAKE_CXX_STANDARD 98)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(alpina_nbt STATIC
    src/core.cpp
    src/idrive_hmi.cpp
    src/carwith.cpp
    src/carlife_pb.cpp
    src/config.cpp
    src/carlife_client.cpp
    src/qnx_hal_stub.cpp
    src/replay.cpp
)

target_include_directories(alpina_nbt PUBLIC include)
target_compile_options(alpina_nbt PRIVATE -Wall -Wextra -Werror -pedantic)
if(QNXNTO)
    target_link_libraries(alpina_nbt PUBLIC socket)
else()
    target_compile_definitions(alpina_nbt PRIVATE _POSIX_C_SOURCE=200809L)
endif()

add_executable(alpina_carwith_nbt src/main.cpp)
target_link_libraries(alpina_carwith_nbt PRIVATE alpina_nbt)
target_compile_options(alpina_carwith_nbt PRIVATE -Wall -Wextra -Werror -pedantic)

include(CTest)
if(BUILD_TESTING)
    add_executable(alpina_parity_tests tests/parity_tests.cpp)
    target_link_libraries(alpina_parity_tests PRIVATE alpina_nbt)
    target_compile_options(alpina_parity_tests PRIVATE -Wall -Wextra -Werror -pedantic)
    target_compile_definitions(alpina_parity_tests PRIVATE
        ALPINA_OEM_REPLAY_PATH="${CMAKE_CURRENT_SOURCE_DIR}/../../packages/nbt_sim/examples/oem.json"
        ALPINA_EXAMPLE_CONFIG_PATH="${CMAKE_CURRENT_SOURCE_DIR}/../../config/alpina_b3_nbt.example.json"
    )
    add_test(NAME alpina_parity_tests COMMAND alpina_parity_tests)
endif()
