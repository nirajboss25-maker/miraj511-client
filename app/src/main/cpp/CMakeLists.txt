cmake_minimum_required(VERSION 3.22.1)
project("miraj511")

add_library(native_app_glue STATIC
    ${ANDROID_NDK}/sources/android/native_app_glue/android_native_app_glue.c)

set(CMAKE_SHARED_LINKER_FLAGS
    "${CMAKE_SHARED_LINKER_FLAGS} -u ANativeActivity_onCreate")

add_library(miraj511 SHARED main.cpp)

target_include_directories(miraj511 PRIVATE
    ${ANDROID_NDK}/sources/android/native_app_glue)

target_link_libraries(miraj511
    android
    native_app_glue
    EGL
    GLESv3
    log)
