# 输入输出模块：CSV 解析、任务表语义校验与建图、结果包导出
add_library(dagflow_io STATIC
    CsvReader.cpp
    TaskLoader.cpp
    ExportBundle.cpp
)
target_link_libraries(dagflow_io PUBLIC dagflow_config dagflow_model dagflow_structures dagflow_services)
