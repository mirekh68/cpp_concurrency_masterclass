add_executable(hashmap parallel_hashtable.cpp Source.cpp)
target_link_libraries(hashmap PRIVATE Threads::Threads)
