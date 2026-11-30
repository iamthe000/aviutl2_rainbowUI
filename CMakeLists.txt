cmake_minimum_required(VERSION 3.21)
project(AviUtl2RainbowHell LANGUAGES CXX)

# Set AVIUTL2_SDK_DIR to a local checkout to avoid downloading the SDK at configure time.
set(AVIUTL2_SDK_DIR "" CACHE PATH "Path to AviUtl2 SDK root")
if(NOT AVIUTL2_SDK_DIR)
  include(FetchContent)
  FetchContent_Declare(aviutl2_sdk
    GIT_REPOSITORY https://github.com/aviutl2/aviutl2_sdk_mirror.git
    GIT_SHALLOW TRUE)
  # Headers only. Do not add the SDK's sample project as a subdirectory.
  FetchContent_GetProperties(aviutl2_sdk)
  if(NOT aviutl2_sdk_POPULATED)
    FetchContent_Populate(aviutl2_sdk)
  endif()
  set(AVIUTL2_SDK_DIR "${aviutl2_sdk_SOURCE_DIR}")
endif()

add_library(RainbowHell SHARED src/RainbowHell.cpp)
target_compile_features(RainbowHell PRIVATE cxx_std_17)
target_include_directories(RainbowHell PRIVATE "${AVIUTL2_SDK_DIR}/include/aviutl2_sdk")
target_compile_definitions(RainbowHell PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(RainbowHell PRIVATE
  $<$<CXX_COMPILER_ID:MSVC>:/utf-8 /W4 /permissive->
  $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall -Wextra -Wpedantic>)
set_target_properties(RainbowHell PROPERTIES
  PREFIX ""
  OUTPUT_NAME "RainbowHell"
  SUFFIX ".aux2")

