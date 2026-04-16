add_executable(s2_dead_locks main.cpp)
target_link_libraries(s2_dead_locks PRIVATE Threads::Threads)
