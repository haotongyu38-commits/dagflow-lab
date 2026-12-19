# 全部测试：单元测试（test/unit）+ 集成测试（test/integration）+ 跨语言校验（test/browser）
# 约定：单元测试用非零退出码报告失败；集成测试用 cmake -P 脚本跑真实可执行文件。
set(DAGFLOW_DATA ${PROJECT_SOURCE_DIR}/data)
set(DAGFLOW_WORK ${CMAKE_BINARY_DIR})

# P0 冒烟：版本号
add_test(NAME p0_smoke COMMAND dagflow --version)
set_tests_properties(p0_smoke PROPERTIES PASS_REGULAR_EXPRESSION "DagFlow Lab 0.1.0")

# P1 CSV 解析
add_executable(csv_reader_test unit/csv_reader_test.cpp)
target_link_libraries(csv_reader_test PRIVATE dagflow_io dagflow_config)
add_test(NAME p1_csv_reader COMMAND csv_reader_test)

# P1 建图与入度表
add_executable(graph_test unit/graph_test.cpp)
target_link_libraries(graph_test PRIVATE dagflow_io dagflow_config)
add_test(NAME p1_graph COMMAND graph_test ${DAGFLOW_DATA})

# P2 Kahn 拓扑排序与判环
add_executable(topology_test unit/topology_test.cpp)
target_link_libraries(topology_test PRIVATE dagflow_io dagflow_config)
add_test(NAME p2_topology COMMAND topology_test ${DAGFLOW_DATA})

# P3 串行优先级调度与菜单整体流程
add_executable(schedule_test unit/schedule_test.cpp)
target_link_libraries(schedule_test PRIVATE dagflow_io dagflow_config)
add_test(NAME p3_schedule COMMAND schedule_test ${DAGFLOW_DATA})
add_test(NAME p3_menu COMMAND ${CMAKE_COMMAND}
  -DPROGRAM=$<TARGET_FILE:dagflow> -DDATA=${DAGFLOW_DATA} -DWORK=${DAGFLOW_WORK}
  -P ${CMAKE_CURRENT_SOURCE_DIR}/integration/menu_test.cmake)

# P4 关键路径、并行调度、图编辑
add_executable(advanced_test unit/advanced_test.cpp)
target_link_libraries(advanced_test PRIVATE dagflow_io dagflow_config)
add_test(NAME p4_advanced COMMAND advanced_test ${DAGFLOW_DATA})

add_executable(editor_test unit/editor_test.cpp)
target_link_libraries(editor_test PRIVATE dagflow_io dagflow_config)
add_test(NAME p4_editor COMMAND editor_test)

# P5 策略比较、基准测试、结果导出
add_executable(policy_test unit/policy_test.cpp)
target_link_libraries(policy_test PRIVATE dagflow_services dagflow_config)
add_test(NAME p5_policy COMMAND policy_test)

add_executable(benchmark_test unit/benchmark_test.cpp)
target_link_libraries(benchmark_test PRIVATE dagflow_services dagflow_config)
add_test(NAME p5_benchmark COMMAND benchmark_test)

add_executable(export_test unit/export_test.cpp)
target_link_libraries(export_test PRIVATE dagflow_io dagflow_config)
add_test(NAME p5_export COMMAND export_test ${DAGFLOW_DATA} ${DAGFLOW_WORK})

# P6 报告前的整链验收（非交互导出 + 保存并退出）
add_test(NAME p6_pre_report COMMAND ${CMAKE_COMMAND}
  -DPROGRAM=$<TARGET_FILE:dagflow> -DDATA=${DAGFLOW_DATA} -DWORK=${DAGFLOW_WORK}
  -P ${CMAKE_CURRENT_SOURCE_DIR}/integration/pre_report_test.cmake)

# 加固：独立参考实现对比、非法输入、十万规模压测
add_executable(stress_test unit/stress_test.cpp)
target_link_libraries(stress_test PRIVATE dagflow_algorithms dagflow_config)
add_test(NAME hardening_core_stress COMMAND stress_test)

add_executable(io_stress_test unit/io_stress_test.cpp)
target_link_libraries(io_stress_test PRIVATE dagflow_io dagflow_config)
add_test(NAME hardening_io_stress COMMAND io_stress_test)

add_executable(validator_scale_test unit/validator_scale_test.cpp)
target_link_libraries(validator_scale_test PRIVATE dagflow_services dagflow_config)
add_test(NAME hardening_validator_scale COMMAND validator_scale_test)

# 跨语言校验：C++ 生成导出包，Node 脚本独立解析核对（需要本机有 node）
find_program(DAGFLOW_NODE_EXECUTABLE NAMES node nodejs)
if(DAGFLOW_NODE_EXECUTABLE)
  add_executable(bundle_matrix_driver unit/bundle_matrix_driver.cpp)
  target_link_libraries(bundle_matrix_driver PRIVATE dagflow_io dagflow_config)
  add_test(NAME hardening_bundle_matrix COMMAND ${CMAKE_COMMAND}
    -DDRIVER=$<TARGET_FILE:bundle_matrix_driver> -DNODE=${DAGFLOW_NODE_EXECUTABLE}
    -DVALIDATOR=${CMAKE_CURRENT_SOURCE_DIR}/browser/validation_test.js
    -DWORK=${DAGFLOW_WORK} -P ${CMAKE_CURRENT_SOURCE_DIR}/integration/bundle_matrix_test.cmake)
endif()
