add_library(powerups STATIC powerups.cpp)

target_include_directories(powerups PUBLIC
"${CMAKE_SOURCE_DIR}/includes/powerups")

target_link_libraries(powerups glad glm::glm GameObject texture2d)
