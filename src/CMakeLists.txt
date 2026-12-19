# 源码目录：五个模块库按依赖自下而上排列，最后是两个可执行文件。
# 依赖方向：model → structures → algorithms → services → io

add_subdirectory(model)
add_subdirectory(structures)
add_subdirectory(algorithms)
add_subdirectory(services)
add_subdirectory(io)

add_executable(dagflow main.cpp)
target_link_libraries(dagflow PRIVATE dagflow_io dagflow_services dagflow_config)

add_executable(dagflow_benchmark benchmark_main.cpp)
target_link_libraries(dagflow_benchmark PRIVATE dagflow_services dagflow_config)
