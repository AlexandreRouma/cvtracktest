cmake_minimum_required(VERSION 3.13)
project(cvtest)

file(GLOB_RECURSE SRC "src/*.cpp")

add_executable(${PROJECT_NAME} ${SRC})

target_compile_features(${PROJECT_NAME} PRIVATE cxx_std_17)

target_include_directories(${PROJECT_NAME} PRIVATE "vendor/opencv/build/include")
target_link_directories(${PROJECT_NAME} PRIVATE "vendor/opencv/build/x64/vc16/lib")
target_link_libraries(${PROJECT_NAME} PRIVATE opencv_world4120d)