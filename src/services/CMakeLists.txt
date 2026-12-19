# 服务模块：结果独立校验、多策略比较与推荐、合成图生成与基准测试
add_library(dagflow_services STATIC
    src/ResultValidator.cpp
    src/PolicyReview.cpp
    src/Benchmark.cpp
)
target_include_directories(dagflow_services PUBLIC include)
target_link_libraries(dagflow_services PUBLIC dagflow_config dagflow_algorithms)
