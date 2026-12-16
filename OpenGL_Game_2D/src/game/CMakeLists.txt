add_library(game STATIC game.cpp)

target_include_directories(game PUBLIC "${CMAKE_SOURCE_DIR}/includes/game")

target_link_libraries(game PUBLIC glfw
  SpriteRenderer
  ResourceManager
  GameLevel
  BallObject
  ParticleGenerator
  PostProcessor
  sound
  powerups
  TextRenderer
)
