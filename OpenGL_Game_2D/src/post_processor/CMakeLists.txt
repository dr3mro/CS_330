add_library(PostProcessor STATIC
  post_processor.cpp
)

target_include_directories(PostProcessor PUBLIC
  "${CMAKE_SOURCE_DIR}/includes/post_processor"
)

target_link_libraries(PostProcessor PUBLIC
  glad glm::glm shader SpriteRenderer texture2d
)
