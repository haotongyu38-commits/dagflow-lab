# 服务模块：结果独立校验、多策略比较与推荐、合成图生成与基准测试
add_library(dagflow_services STATIC
    ResultValidator.cpp
    PolicyReview.cpp
    Benchmark.cpp
)
target_link_libraries(dagflow_services PUBLIC dagflow_config dagflow_algorithms)
