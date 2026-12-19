# 算法模块：Kahn 拓扑排序、DFS 找环、串行优先级调度、多处理器调度与 AOE 关键路径
add_library(dagflow_algorithms STATIC
    src/TopologicalSort.cpp
    src/CyclePath.cpp
    src/PriorityScheduler.cpp
    src/AdvancedScheduler.cpp
)
target_include_directories(dagflow_algorithms PUBLIC include)
target_link_libraries(dagflow_algorithms PUBLIC dagflow_config dagflow_structures)
