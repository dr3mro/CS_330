cmake_minimum_required(VERSION 3.10)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(PROJECT_NAME OpenGL2DGame)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

project(${PROJECT_NAME})

# std::filesystem (main.cpp) needs C++17; MSVC defaults to C++14
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(deps)
add_subdirectory(src)

find_package(OpenGL REQUIRED)

# On macOS build a double-clickable OpenGL2DGame.app; assets go in
# Contents/Resources. Elsewhere they sit next to the executable.
if(APPLE)
  set(APP_ICON "${CMAKE_SOURCE_DIR}/resources/AppIcon.icns")
  set_source_files_properties(${APP_ICON} PROPERTIES
    MACOSX_PACKAGE_LOCATION "Resources")
  add_executable(${PROJECT_NAME} MACOSX_BUNDLE main.cpp ${APP_ICON})
  set_target_properties(${PROJECT_NAME} PROPERTIES
    MACOSX_BUNDLE_ICON_FILE "AppIcon"
    MACOSX_BUNDLE_BUNDLE_NAME "Breakout"
    MACOSX_BUNDLE_GUI_IDENTIFIER "com.dr3mro.breakout"
    MACOSX_BUNDLE_BUNDLE_VERSION "1.0"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "1.0")
  set(ASSET_DIR "$<TARGET_BUNDLE_CONTENT_DIR:${PROJECT_NAME}>/Resources")
else()
  add_executable(${PROJECT_NAME} main.cpp)
  set(ASSET_DIR "$<TARGET_FILE_DIR:${PROJECT_NAME}>")
endif()

target_link_libraries(${PROJECT_NAME} PUBLIC
OpenGL::GL game)

add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory
          "${CMAKE_SOURCE_DIR}/shaders"
          "${ASSET_DIR}/shaders"
  COMMAND ${CMAKE_COMMAND} -E copy_directory
          "${CMAKE_SOURCE_DIR}/textures"
          "${ASSET_DIR}/textures"
  COMMAND ${CMAKE_COMMAND} -E copy_directory
          "${CMAKE_SOURCE_DIR}/levels"
          "${ASSET_DIR}/levels"
  COMMAND ${CMAKE_COMMAND} -E copy_directory
          "${CMAKE_SOURCE_DIR}/audio"
          "${ASSET_DIR}/audio"
  COMMAND ${CMAKE_COMMAND} -E copy_directory
          "${CMAKE_SOURCE_DIR}/fonts"
          "${ASSET_DIR}/fonts"
  COMMENT "Copying assets to build dir")
