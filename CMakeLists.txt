cmake_minimum_required(VERSION 3.18)
project(AZAMotion VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(aza_core
    Engine/Core/Engine.cpp
    Engine/Math/Vec3.cpp
)
target_include_directories(aza_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

if(ANDROID)
    add_executable(aza_motion App/main.cpp)
    target_link_libraries(aza_motion PRIVATE aza_core android log)
else()
    add_executable(aza_motion App/main.cpp)
    target_link_libraries(aza_motion PRIVATE aza_core)
endif()
