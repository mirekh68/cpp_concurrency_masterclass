add_executable(s1_debugging debug.cpp)
target_link_libraries(s1_debugging PRIVATE common Threads::Threads tbb)
