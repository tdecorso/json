cmake_minimum_required(VERSION 3.16)

project(json LANGUAGES C VERSION 0.1.0)

include_directories(include)

add_library(array src/array.c)
add_library(utf8 src/utf8.c)
add_library(json src/json.c)

target_link_libraries(utf8 PRIVATE array)
target_link_libraries(json PRIVATE utf8)

add_executable(demo src/main.c)
target_link_libraries(demo PRIVATE json)
