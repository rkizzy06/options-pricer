cmake_minimum_required(VERSION 3.14)
project(options_pricer CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

include_directories(include)
add_library(pricing src/option.cpp src/black_scholes.cpp src/binomial.cpp)

add_executable(pricer src/main.cpp)
target_link_libraries(pricer pricing)

add_executable(tests tests/tests.cpp)
target_link_libraries(tests pricing)
