add_executable(s4_parallel_matrix main.cpp)
target_link_libraries(s4_parallel_matrix PRIVATE common Threads::Threads tbb)
