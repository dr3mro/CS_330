add_library(ParticleGenerator STATIC particle_generator.cpp)

target_include_directories(ParticleGenerator PUBLIC
"${CMAKE_SOURCE_DIR}/includes/particle_generator")

target_link_libraries(ParticleGenerator PUBLIC
glad glm::glm GameObject texture2d shader)
