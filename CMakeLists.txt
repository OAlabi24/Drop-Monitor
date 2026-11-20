cmake_minimum_required(VERSION 3.16)
project(BotSniper CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)   # benchmarks need optimizations on
endif()

include_directories(src store)

add_library(botcore
  src/scheduler/RoundRobinScheduler.cpp
  src/scheduler/HeapScheduler.cpp
  src/scheduler/TimingWheel.cpp
  src/dedup/BloomFilter.cpp
  src/dedup/HashSetDedup.cpp
  src/monitor/Monitor.cpp
  store/SimulatedStore.cpp
)

add_executable(botsniper        src/main.cpp)
add_executable(bench_scheduler  benchmarks/bench_scheduler.cpp)
add_executable(bench_bloom      benchmarks/bench_bloom.cpp)
add_executable(run_tests        tests/test_main.cpp)

target_link_libraries(botsniper       botcore)
target_link_libraries(bench_scheduler botcore)
target_link_libraries(bench_bloom     botcore)
target_link_libraries(run_tests       botcore)
