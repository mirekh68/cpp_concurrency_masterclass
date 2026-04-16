add_executable(s4_thread_safe_queue main.cpp)
target_link_libraries(s4_thread_safe_queue PRIVATE Threads::Threads)
