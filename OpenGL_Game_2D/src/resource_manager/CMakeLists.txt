add_library(ResourceManager STATIC
    resource_manager.cpp
)

target_include_directories(ResourceManager PUBLIC
"${CMAKE_SOURCE_DIR}/includes/resource_manager")


target_link_libraries(ResourceManager PUBLIC
    shader texture2d glad PRIVATE stb
)
