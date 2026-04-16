add_executable(s3_shared_futures main.cpp)
target_link_libraries(s3_shared_futures PRIVATE Threads::Threads)
