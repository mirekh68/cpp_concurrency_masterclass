add_executable(parallel_stl main.cpp matrix_multiplication.cpp)
target_link_libraries(parallel_stl PRIVATE Threads::Threads tbb)
