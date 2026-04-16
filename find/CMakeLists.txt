add_executable(s4_parallel_find main.cpp)
target_link_libraries(s4_parallel_find PRIVATE common Threads::Threads tbb)
