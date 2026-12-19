# 文本校验模块：UTF-8 与任务文本合法性，不依赖任何其它模块
add_library(dagflow_model STATIC src/TextValidation.cpp)
target_include_directories(dagflow_model PUBLIC include)
target_link_libraries(dagflow_model PUBLIC dagflow_config)
