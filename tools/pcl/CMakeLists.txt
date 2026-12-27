# Build the PCL static libraries for this computer: macOS arm64, Linux x64 or Windows x64.
#   cmake -S tools/pcl -B .build/pcl -DCMAKE_BUILD_TYPE=Release
#   cmake --build .build/pcl --config Release --parallel
# The public PCL release is pinned so that every system uses the same sources.
cmake_minimum_required(VERSION 3.22)
set(CMAKE_OSX_DEPLOYMENT_TARGET 14.0 CACHE STRING "Minimum macOS version")
project(PCL LANGUAGES C CXX)
if(APPLE)
  enable_language(OBJCXX)
endif()
include(FetchContent)
FetchContent_Declare(pcl
  GIT_REPOSITORY https://gitlab.com/pixinsight/PCL.git
  GIT_TAG 64fd7fb2693f6e9987f44723cae85dd7287f7437) # 2026-11-25, API 0x188
FetchContent_MakeAvailable(pcl) # Only downloads: PCL has no CMake project.

# Definitions and options from the PCL makefiles and Visual Studio projects.
if(APPLE)
  add_compile_definitions(__PCL_MACOSX _REENTRANT)
  add_compile_options(-ffast-math -ffp-contract=on -fno-finite-math-only -ffunction-sections -fdata-sections -w)
elseif(WIN32)
  add_compile_definitions(WIN32 WIN64 _WINDOWS UNICODE __PCL_WINDOWS __PCL_NO_WIN32_MINIMUM_VERSIONS
    __PCL_AVX2 __PCL_FMA _CRT_SECURE_NO_WARNINGS _NDEBUG)
  add_compile_options(/MP /EHa /GS- /fp:fast /arch:AVX2 /Zc:__cplusplus /permissive- /w)
else()
  add_compile_definitions(__PCL_LINUX __PCL_AVX2 __PCL_FMA _REENTRANT)
  add_compile_options(-pthread -mavx2 -mfma -minline-all-stringops -ffast-math -fnon-call-exceptions
    -ffunction-sections -fdata-sections -w)
endif()
if(NOT MSVC)
  add_compile_options($<$<COMPILE_LANGUAGE:C>:-Wno-error=implicit-function-declaration>)
endif()
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)
set(CMAKE_VISIBILITY_INLINES_HIDDEN ON)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib$<0:>") # No per-configuration folder.
include_directories("${pcl_SOURCE_DIR}/include" "${pcl_SOURCE_DIR}/src/3rdparty")

file(GLOB sources "${pcl_SOURCE_DIR}/src/pcl/*.cpp")
if(APPLE)
  file(GLOB objc "${pcl_SOURCE_DIR}/src/pcl/*.mm")
  list(APPEND sources ${objc})
endif()
add_library(PCL-pxi STATIC ${sources})
foreach(dep IN ITEMS lz4 zlib zstd lcms)
  file(GLOB_RECURSE sources "${pcl_SOURCE_DIR}/src/3rdparty/${dep}/*.c")
  add_library(${dep}-pxi STATIC ${sources})
endforeach()
target_compile_definitions(zstd-pxi PRIVATE ZSTD_DISABLE_ASM=1)
target_compile_definitions(lcms-pxi PRIVATE CMS_NO_REGISTER_KEYWORD=1 CMS_NO_PTHREADS=1)
