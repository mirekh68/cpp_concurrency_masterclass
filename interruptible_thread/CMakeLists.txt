add_executable(s5_jthread main.cpp)
target_link_libraries(s5_jthread PRIVATE Threads::Threads)
