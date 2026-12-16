add_library(GameLevel STATIC game_level.cpp
)
target_include_directories(GameLevel PUBLIC
"${CMAKE_SOURCE_DIR}/includes/game_level")

target_link_libraries(GameLevel PUBLIC
GameObject SpriteRenderer ResourceManager)
