cmake_minimum_required(VERSION 3.10)
project(TradingPipeline)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(include)

add_executable(trading_pipeline src/main.cpp)

find_package(Threads REQUIRED)
target_link_libraries(trading_pipeline Threads::Threads)
