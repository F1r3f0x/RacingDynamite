cmake_minimum_required(VERSION 3.22)
project(racing_dynamite_port LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(RD_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" ON)

set(RD_COMMON_FLAGS
    -Wall
    -Wextra
    -Wpedantic
    -Werror=return-type
    -fsigned-char
    -fwrapv
    -ffp-contract=off
    -fno-fast-math
    -fno-strict-aliasing
)

if(RD_ENABLE_SANITIZERS)
    list(APPEND RD_COMMON_FLAGS -fsanitize=address,undefined -fno-omit-frame-pointer -g -O1)
    set(RD_LINK_FLAGS -fsanitize=address,undefined)
else()
    list(APPEND RD_COMMON_FLAGS -O2 -g)
    set(RD_LINK_FLAGS "")
endif()

add_library(rd_core STATIC
    core/src/context.cpp
    core/src/engine.cpp
)
target_include_directories(rd_core PUBLIC core/include)
target_compile_options(rd_core PUBLIC ${RD_COMMON_FLAGS})

add_library(rd_backend_headless STATIC
    backends/headless/headless_backend.cpp
)
target_include_directories(rd_backend_headless PUBLIC backends/headless)
target_link_libraries(rd_backend_headless PUBLIC rd_core)
target_compile_options(rd_backend_headless PRIVATE ${RD_COMMON_FLAGS})

add_executable(rd_headless
    apps/rd_headless/main.cpp
)
target_link_libraries(rd_headless PRIVATE rd_backend_headless)
target_link_options(rd_headless PRIVATE ${RD_LINK_FLAGS})

enable_testing()
add_executable(rd_core_tests
    tests/test_core.cpp
)
target_link_libraries(rd_core_tests PRIVATE rd_backend_headless)
target_link_options(rd_core_tests PRIVATE ${RD_LINK_FLAGS})
add_test(NAME rd_core_tests COMMAND rd_core_tests)
