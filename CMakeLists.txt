cmake_minimum_required(VERSION 3.22)
project(elf_jni_patcher CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(SOURCES
    src/elf_patcher.cpp
)

if(ANDROID)
    list(APPEND SOURCES src/android_compat.cpp)
endif()

add_library(elf_jni_patcher SHARED ${SOURCES})

if(ANDROID)
    target_link_libraries(elf_jni_patcher PRIVATE log)
elseif(WIN32)
    find_package(JNI REQUIRED)
    target_link_libraries(elf_jni_patcher PRIVATE JNI::JNI)
elseif(UNIX AND NOT APPLE)
    # vcpkg giving me grief with find_package when running from WSL
    target_include_directories(elf_jni_patcher PRIVATE
        "${JAVA_HOME}/include"
        "${JAVA_HOME}/include/linux"
    )
endif()

find_package(lief CONFIG REQUIRED)
target_link_libraries(elf_jni_patcher PRIVATE LIEF::LIEF)