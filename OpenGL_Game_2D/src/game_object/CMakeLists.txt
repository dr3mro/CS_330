add_library(GameObject STATIC game_object.cpp
)
target_include_directories(GameObject PUBLIC
"${CMAKE_SOURCE_DIR}/includes/game_object")

target_link_libraries(GameObject PUBLIC glad glm texture2d SpriteRenderer)
