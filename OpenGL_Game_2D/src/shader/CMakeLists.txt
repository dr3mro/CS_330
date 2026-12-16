add_library(shader STATIC shader.cpp)

target_include_directories(shader PUBLIC "${CMAKE_SOURCE_DIR}/includes/shader")

target_link_libraries(shader PUBLIC glm::glm glad )
