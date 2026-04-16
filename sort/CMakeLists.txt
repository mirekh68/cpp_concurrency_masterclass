add_executable(s4_parallel_quick_sort main.cpp)
target_link_libraries(s4_parallel_quick_sort PRIVATE common Threads::Threads)
