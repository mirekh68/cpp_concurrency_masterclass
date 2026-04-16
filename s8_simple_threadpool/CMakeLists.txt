add_executable(s8_simple_threadpool main.cpp)
target_link_libraries(s8_simple_threadpool PRIVATE common Threads::Threads)
