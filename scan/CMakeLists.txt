add_executable(s4_parallel_partial_sum main.cpp)
target_link_libraries(s4_parallel_partial_sum PRIVATE common Threads::Threads tbb)
