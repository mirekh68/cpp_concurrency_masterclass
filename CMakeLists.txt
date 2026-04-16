cmake_minimum_required(VERSION 3.16)
project(cpp_concurrency_masterclass LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Threads REQUIRED)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Common utility library
add_subdirectory(common)

# Section 1: Thread management
add_subdirectory(S1_Thread_mgmt)
add_subdirectory(thread_local_demo)

# Section 2: Mutex and locking
add_subdirectory(s2_mutex)
add_subdirectory(s2_things_to_remember_when_using_mutex)
add_subdirectory(s2_thread_safe_stack_implementation)
add_subdirectory(s2_thread_safe_stack_implementation_race_conditions)
add_subdirectory(s2_dead_locks)
add_subdirectory(s2_unique_locks)

# Section 3: Condition variables, futures, async
add_subdirectory(s3_introduction_to_condition_variables)
add_subdirectory(s3_details_about_condition_variables)
add_subdirectory(s3_thread_safe_queue_implementation)
add_subdirectory(s3_introduction_to_futures_and_async_tasks)
add_subdirectory(s3_async_task_detail_discussion)
add_subdirectory(s3_parallel_accumulate_algorithm)
add_subdirectory(s3_introduction_to_package_tasks)
add_subdirectory(s3_communication_between_threads_using_promises)
add_subdirectory(s3_retrieving_exception_using_futures)
add_subdirectory(s3_shared_futures)

# Section 4: Parallel algorithms
add_subdirectory(sort)
add_subdirectory(find)
add_subdirectory(scan)
add_subdirectory(matrix)
add_subdirectory(for_each)
add_subdirectory(parallel_stl_intro)
add_subdirectory(s4_thread_safe_queue)

# Section 5: C++20 concurrency
add_subdirectory(barrier)
add_subdirectory(latch)
add_subdirectory(coroutines)
add_subdirectory(interruptible_thread)

# Section 7: Lock-free data structures
add_subdirectory(HashTableX)

# Section 8: Thread pools
add_subdirectory(s8_simple_threadpool)
add_subdirectory(s8_simple_threadpool_waiting)
add_subdirectory(s8_simple_threadpool_waiting_for_others)
add_subdirectory(s8_simple_threadpool_with_local_work_queue)
add_subdirectory(s8_simple_threadpool_with_work_stealing)

# Standalone examples
add_subdirectory(debug_test)
add_subdirectory(prime_number_generator)
add_subdirectory(parallel_stl)
