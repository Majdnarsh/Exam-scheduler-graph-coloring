cmake_minimum_required(VERSION 3.10)
project(ExamScheduler CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

file(GLOB SOURCES ${CMAKE_SOURCE_DIR}/src/*.cpp)
add_executable(ExamScheduler ${SOURCES})
target_include_directories(ExamScheduler PRIVATE ${CMAKE_SOURCE_DIR}/src)

find_package(Threads REQUIRED)
target_link_libraries(ExamScheduler PRIVATE Threads::Threads)
if(WIN32)
  target_link_libraries(ExamScheduler PRIVATE ws2_32)
endif()
if(MSVC)
  target_compile_options(ExamScheduler PRIVATE /bigobj)
endif()
