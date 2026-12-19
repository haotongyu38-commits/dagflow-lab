# 文本校验模块：UTF-8 与任务文本合法性，不依赖任何其它模块
add_library(dagflow_model STATIC TextValidation.cpp)
target_link_libraries(dagflow_model PUBLIC dagflow_config)
