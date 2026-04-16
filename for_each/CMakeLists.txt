add_executable(s4_parallel_for_each main.cpp)
target_link_libraries(s4_parallel_for_each PRIVATE common Threads::Threads tbb)
