add_executable(s7_lock_free_hashtable hash_table_x.cpp main.cpp)
target_link_libraries(s7_lock_free_hashtable PRIVATE Threads::Threads)
