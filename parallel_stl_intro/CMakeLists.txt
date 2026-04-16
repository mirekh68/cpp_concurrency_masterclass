add_executable(s4_parallel_stl_intro main.cpp)
target_link_libraries(s4_parallel_stl_intro PRIVATE common Threads::Threads tbb)
