cmake_minimum_required(VERSION 3.22.1)
project("miraj511")

set(CMAKE_CXX_STANDARD 17)

add_library(native_app_glue STATIC
    ${ANDROID_NDK}/sources/android/native_app_glue/android_native_app_glue.c)

set(CMAKE_SHARED_LINKER_FLAGS
    "${CMAKE_SHARED_LINKER_FLAGS} -u ANativeActivity_onCreate")

set(IMGUI_DIR ${CMAKE_CURRENT_SOURCE_DIR}/imgui)

add_library(miraj511 SHARED
    main.cpp
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/backends/imgui_impl_android.cpp
    ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp)

target_compile_definitions(miraj511 PRIVATE IMGUI_IMPL_OPENGL_ES3)

target_include_directories(miraj511 PRIVATE
    ${ANDROID_NDK}/sources/android/native_app_glue
    ${IMGUI_DIR}
    ${IMGUI_DIR}/backends)

target_link_libraries(miraj511
    android
    native_app_glue
    EGL
    GLESv3
    log)
