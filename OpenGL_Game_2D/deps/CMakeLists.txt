
# GLFW configuration
set(GLFW_BUILD_DOCS OFF CACHE BOOL "Don't build GLFW documentation" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "Don't build GLFW tests" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "Don't build GLFW examples" FORCE)

add_subdirectory(glad)
add_subdirectory(glfw3)
add_subdirectory(glm)
add_subdirectory(stb)
add_subdirectory(miniaudio)
add_subdirectory(freetype)
