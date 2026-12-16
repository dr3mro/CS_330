add_library(TextRenderer STATIC text_renderer.cpp)

target_include_directories(TextRenderer PUBLIC
${CMAKE_SOURCE_DIR}/includes/text_renderer)

target_link_libraries(TextRenderer PUBLIC
glad freetype texture2d shader ResourceManager)
