cmake_minimum_required(VERSION 3.16)
project(SemesterPlanner VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
  add_compile_options(/W4 /utf-8)
else()
  add_compile_options(-Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

add_library(semester
  src/calendar.cpp
  src/console.cpp
  src/event.cpp
  src/file_storage.cpp
  src/planner.cpp
)
target_include_directories(semester PUBLIC include)

add_executable(planner src/main.cpp)
target_link_libraries(planner PRIVATE semester)

include(CTest)
if(BUILD_TESTING)
  add_executable(planner_tests tests/tests.cpp)
  target_link_libraries(planner_tests PRIVATE semester)
  add_test(NAME planner_tests COMMAND planner_tests)
endif()
