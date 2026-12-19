cmake_minimum_required(VERSION 3.16)
project(DagFlowLab VERSION 0.1.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(DAGFLOW_SANITIZERS "Enable address and undefined behavior sanitizers" OFF)

# 可执行文件统一输出到构建根目录（README/CI 里都是 ./build/dagflow 这种写法）
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

# 全局编译配置：头文件搜索根目录为 src/，统一警告级别，可选 sanitizer。
# 所有模块库与可执行文件都链接它，省得每个文件重复写一遍编译选项。
add_library(dagflow_config INTERFACE)
target_include_directories(dagflow_config INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/src)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(dagflow_config INTERFACE -Wall -Wextra -Wpedantic)
  if(DAGFLOW_SANITIZERS)
    target_compile_options(dagflow_config INTERFACE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(dagflow_config INTERFACE -fsanitize=address,undefined)
  endif()
endif()

include(CTest)

add_subdirectory(src)
if(BUILD_TESTING)
  add_subdirectory(test)
endif()
