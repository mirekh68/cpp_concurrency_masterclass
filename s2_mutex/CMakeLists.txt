add_executable(s2_mutex main.cpp)
target_link_libraries(s2_mutex PRIVATE Threads::Threads)
