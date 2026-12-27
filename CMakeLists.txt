cmake_minimum_required(VERSION 3.18)
project(AZAMotion VERSION 0.3.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(aza_core
    Engine/Core/Engine.cpp
    Engine/Math/Vec3.cpp
    Engine/Renderer/WorldRenderer/RenderGraph.cpp
)

target_include_directories(aza_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

add_executable(aza_motion App/main.cpp)
target_link_libraries(aza_motion PRIVATE aza_core)

if(ANDROID)
    target_link_libraries(aza_motion PRIVATE android log)
endif()

if(ANDROID)
    add_executable(aza_gpu_probe App/egl_probe.cpp)
    target_link_libraries(aza_gpu_probe PRIVATE
        aza_core EGL GLESv3
    )
else()
    if(EXISTS "/system/lib64/libEGL.so"
       AND EXISTS "/system/lib64/libGLESv3.so")
        add_executable(aza_gpu_probe App/egl_probe.cpp)
        target_link_libraries(aza_gpu_probe PRIVATE
            aza_core
            /system/lib64/libEGL.so
            /system/lib64/libGLESv3.so
        )
    endif()
endif()
