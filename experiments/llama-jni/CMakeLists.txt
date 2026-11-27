cmake_minimum_required(VERSION 3.22.1)
project(needle_llama_jni LANGUAGES C CXX)

if(NOT DEFINED LLAMA_CPP_SOURCE_DIR)
    message(FATAL_ERROR "LLAMA_CPP_SOURCE_DIR must point to the pinned llama.cpp checkout")
endif()

set(LLAMA_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(LLAMA_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(LLAMA_BUILD_SERVER OFF CACHE BOOL "" FORCE)
set(LLAMA_BUILD_APP OFF CACHE BOOL "" FORCE)
set(GGML_OPENMP OFF CACHE BOOL "" FORCE)
set(GGML_LLAMAFILE OFF CACHE BOOL "" FORCE)

# Android 15/16 16 KB page-size compatibility for every shared library.
set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} -Wl,-z,max-page-size=16384 -Wl,-z,common-page-size=16384 -Wl,-z,relro")

add_subdirectory("${LLAMA_CPP_SOURCE_DIR}" llama.cpp)

add_library(needle_llama_jni SHARED needle_llama_jni.cpp)
target_compile_features(needle_llama_jni PRIVATE cxx_std_17)
target_link_libraries(needle_llama_jni PRIVATE llama log android)
