# 数据结构模块：邻接表图、id 哈希索引、循环队列、有序表、小顶堆、图编辑
add_library(dagflow_structures STATIC
    src/TaskGraph.cpp
    src/CircularQueue.cpp
    src/ReadyOrder.cpp
    src/OrderedList.cpp
    src/MinHeap.cpp
    src/GraphEditor.cpp
)
target_include_directories(dagflow_structures PUBLIC include)
target_link_libraries(dagflow_structures PUBLIC dagflow_config dagflow_model)
