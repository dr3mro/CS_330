add_library(SpriteRenderer STATIC sprite_renderer.cpp)

target_include_directories(SpriteRenderer PUBLIC
  "${CMAKE_SOURCE_DIR}/includes/sprite_renderer"
)

target_link_libraries(SpriteRenderer PUBLIC
  glm::glm texture2d shader
)
