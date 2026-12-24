cmake_minimum_required(VERSION 3.20)
project(stm32f4_gateway_core C)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

add_library(gateway_core
  Core/Src/gateway_ring.c
  Core/Src/modbus_rtu.c
  Core/Src/pid_incremental.c
  Core/Src/mqtt_backoff.c)
target_include_directories(gateway_core PUBLIC Core/Inc)
if(MSVC)
  target_compile_options(gateway_core PRIVATE /W4)
else()
  target_compile_options(gateway_core PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()

add_executable(core_tests tests/core_tests.c)
target_link_libraries(core_tests PRIVATE gateway_core)
enable_testing()
add_test(NAME core_tests COMMAND core_tests)
