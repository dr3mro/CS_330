add_library(texture2d STATIC texture2d.cpp)

target_include_directories(texture2d PUBLIC
"${CMAKE_SOURCE_DIR}/includes/texture2d")

target_link_libraries(texture2d PUBLIC  glad )
