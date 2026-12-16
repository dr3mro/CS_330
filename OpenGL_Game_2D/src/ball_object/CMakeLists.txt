add_library(BallObject STATIC  ball_object.cpp)

target_include_directories(BallObject PUBLIC
"${CMAKE_SOURCE_DIR}/includes/ball_object")

target_link_libraries(BallObject PUBLIC glm glad texture2d GameObject)
