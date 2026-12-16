add_library(sound STATIC
    sound.cpp
)

target_include_directories(sound PUBLIC
    "${CMAKE_SOURCE_DIR}/includes/sound"
)

target_link_libraries(sound PUBLIC
    miniaudio
)
