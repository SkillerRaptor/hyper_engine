#-------------------------------------------------------------------------------------------
# Copyright (c) 2024-present, SkillerRaptor
#
# SPDX-License-Identifier: MIT
#-------------------------------------------------------------------------------------------

include(${CMAKE_SOURCE_DIR}/cmake/CPM.cmake)

#-------------------------------------------------------------------------------------------
# Catch2
#-------------------------------------------------------------------------------------------
CPMAddPackage(
        NAME Catch2
        GITHUB_REPOSITORY catchorg/Catch2
        GIT_TAG v3.16.1
        SYSTEM YES
        EXCLUDE_FROM_ALL YES
        OPTIONS
        "CATCH_INSTALL_DOCS OFF"
        "CATCH_INSTALL_EXTRAS ON"
        "CATCH_DEVELOPMENT_BUILD OFF"
        "CATCH_ENABLE_REPRODUCIBLE_BUILD ON"
        "CATCH_CONFIG_DISABLE_EXCEPTIONS ON"
        "CATCH_CONFIG_FAST_COMPILE ON")

#-------------------------------------------------------------------------------------------
# DirectXShaderCompiler
#-------------------------------------------------------------------------------------------
he_download_and_extract(
        https://github.com/microsoft/DirectXShaderCompiler/releases/download/v1.10.2611/dxc_2026_11_26.zip
        ${CMAKE_SOURCE_DIR}/third_party
        DirectXShaderCompiler)

add_library(DirectXShaderCompiler INTERFACE)
target_link_libraries(
        DirectXShaderCompiler
        INTERFACE
        ${CMAKE_SOURCE_DIR}/third_party/DirectXShaderCompiler/lib/x64/dxcompiler.lib)
target_include_directories(
        DirectXShaderCompiler
        SYSTEM
        INTERFACE
        ${CMAKE_SOURCE_DIR}/third_party/DirectXShaderCompiler/inc)

he_deploy_files(${CMAKE_CURRENT_LIST_DIR}/DirectXShaderCompiler/bin/x64/ hyper_engine/)

#-------------------------------------------------------------------------------------------
# fastgltf
#-------------------------------------------------------------------------------------------
CPMAddPackage(
        NAME fastgltf
        GITHUB_REPOSITORY spnda/fastgltf
        GIT_TAG v1.0.3
        SYSTEM YES
        EXCLUDE_FROM_ALL YES
        OPTIONS
        "FASTGLTF_USE_64BIT_FLOAT OFF"
        "FASTGLTF_ENABLE_CPP_MODULES OFF"
        "FASTGLTF_USE_STD_MODULE OFF"
        "FASTGLTF_DOWNLOAD_SIMDJSON ON"
        "FASTGLTF_DOWNLOAD_SIMDUTF ON"
        "FASTGLTF_WINDOWS_MEMORY_MAP ON"
        "FASTGLTF_DOWNLOAD_INSTALL OFF"
        "FASTGLTF_ENABLE_TESTS OFF"
        "FASTGLTF_ENABLE_EXAMPLES OFF"
        "FASTGLTF_ENABLE_DOCS OFF"
        "FASTGLTF_ENABLE_FUZZING OFF"
        "FASTGLTF_ENABLE_GLTF_RS OFF"
        "FASTGLTF_ENABLE_ASSIMP OFF")

#-------------------------------------------------------------------------------------------
# fmt
#-------------------------------------------------------------------------------------------
CPMAddPackage(
        NAME fmt
        GITHUB_REPOSITORY fmtlib/fmt
        GIT_TAG 12.2.1
        SYSTEM YES
        EXCLUDE_FROM_ALL YES
        OPTIONS
        "FMT_DOC OFF"
        "FMT_INSTALL OFF"
        "FMT_TEST OFF"
        "FMT_FUZZ OFF"
        "FMT_CUDA_TEST OFF"
        "FMT_OS ON"
        "FMT_MODULE OFF"
        "FMT_SYSTEM_HEADERS OFF"
        "FMT_UNICODE ON"
        "FMT_PEDANTIC OFF"
        "FMT_WERROR OFF")

#-------------------------------------------------------------------------------------------
# glm
#-------------------------------------------------------------------------------------------
CPMAddPackage(
        NAME glm
        GITHUB_REPOSITORY g-truc/glm
        GIT_TAG 1.0.3
        SYSTEM YES
        EXCLUDE_FROM_ALL YES
        OPTIONS
        "GLM_BUILD_LIBRARY OFF"
        "GLM_BUILD_TESTS OFF"
        "GLM_BUILD_INSTALL OFF"
        "GLM_ENABLE_CXX_17 OFF"
        "GLM_ENABLE_CXX_20 ON"
        "GLM_ENABLE_LANG_EXTENSIONS OFF"
        "GLM_DISABLE_AUTO_DETECTION OFF"
        "GLM_ENABLE_FAST_MATH OFF"
        "GLM_ENABLE_SIMD_SSE2 OFF"
        "GLM_ENABLE_SIMD_SSE3 OFF"
        "GLM_ENABLE_SIMD_SSSE3 OFF"
        "GLM_ENABLE_SIMD_SSE4_1 OFF"
        "GLM_ENABLE_SIMD_SSE4_2 OFF"
        "GLM_ENABLE_SIMD_AVX OFF"
        "GLM_ENABLE_SIMD_AVX2 OFF"
        "GLM_ENABLE_SIMD_NEON OFF"
        "GLM_FORCE_PURE OFF")

#-------------------------------------------------------------------------------------------
# meshoptimizer
#-------------------------------------------------------------------------------------------
CPMAddPackage(
        NAME meshoptimizer
        GITHUB_REPOSITORY zeux/meshoptimizer
        GIT_TAG v1.3
        SYSTEM YES
        EXCLUDE_FROM_ALL YES
        OPTIONS
        "MESHOPT_BUILD_DEMO OFF"
        "MESHOPT_BUILD_GLTFPACK OFF"
        "MESHOPT_BUILD_SHARED_LIBS OFF"
        "MESHOPT_STABLE_EXPORTS OFF"
        "MESHOPT_WERROR OFF"
        "MESHOPT_INSTALL OFF")

#-------------------------------------------------------------------------------------------
# SDL
#-------------------------------------------------------------------------------------------
CPMAddPackage(
        NAME SDL
        GITHUB_REPOSITORY libsdl-org/SDL
        GIT_TAG release-3.4.22
        SYSTEM YES
        EXCLUDE_FROM_ALL YES
        OPTIONS
        "SDL_SHARED OFF"
        "SDL_STATIC ON"
        "SDL_TEST_LIBRARY OFF"
        "SDL_TESTS OFF"
        "SDL_TESTS_LINK_SHARED OFF"
        "SDL_INSTALL_TESTS OFF"
        "SDL_EXAMPLES OFF"
        "SDL_EXAMPLES_LINK_SHARED OFF"
        "SDL_INSTALL OFF"
        "SDL_INSTALL_CPACK OFF"
        "SDL_INSTALL_DOCS OFF"
        "SDL_AUDIO OFF"
        "SDL_VIDEO ON"
        "SDL_GPU OFF"
        "SDL_RENDER OFF"
        "SDL_CAMERA OFF"
        "SDL_JOYSTICK OFF"
        "SDL_HAPTIC OFF"
        "SDL_HIDAPI OFF"
        "SDL_POWER OFF"
        "SDL_SENSOR OFF"
        "SDL_DIALOG OFF"
        "SDL_DUMMYVIDEO OFF"
        "SDL_OFFSCREEN OFF"
        "SDL_OPENGL OFF"
        "SDL_OPENGLES OFF")

#-------------------------------------------------------------------------------------------
# stb
#-------------------------------------------------------------------------------------------
CPMAddPackage(
        NAME stb
        GITHUB_REPOSITORY nothings/stb
        GIT_TAG 21866938dc8288aec83f31bb02e655a0d3847cd7
        DOWNLOAD_ONLY YES)

if (stb_ADDED)
    add_subdirectory(stb)
endif ()

#-------------------------------------------------------------------------------------------
# volk
#-------------------------------------------------------------------------------------------
CPMAddPackage(
        NAME volk
        GITHUB_REPOSITORY zeux/volk
        GIT_TAG 1.4.350
        SYSTEM YES
        EXCLUDE_FROM_ALL YES
        OPTIONS
        "VOLK_PULL_IN_VULKAN ON"
        "VOLK_INSTALL OFF"
        "VOLK_NAMESPACE ON"
        "VOLK_HEADERS_ONLY OFF")

#-------------------------------------------------------------------------------------------
# VulkanMemoryAllocator
#-------------------------------------------------------------------------------------------
CPMAddPackage(
        NAME VulkanMemoryAllocator
        GITHUB_REPOSITORY GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator
        GIT_TAG v3.5.0
        SYSTEM YES
        EXCLUDE_FROM_ALL YES
        OPTIONS
        "VMA_ENABLE_INSTALL OFF"
        "VMA_BUILD_DOCUMENTATION OFF"
        "VMA_BUILD_SAMPLES OFF")