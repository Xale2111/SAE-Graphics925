# Graphics925: your Computer Graphics samples, on top of RomulanLib.
#
# RomulanLib (external/RomulanLib, a git submodule) owns the window, the Vulkan
# device, the swapchain, the frame loop and ImGui. You write samples under
# samples/<id>/ and list them in src/main.cc. Update RomulanLib with
#
#     git submodule update --remote external/RomulanLib
#
# Read the comments below once; you should not need to edit this file to add
# a sample.

cmake_minimum_required(VERSION 4.2)

# ---------------------------------------------------------------------------
# THESE MUST COME BEFORE project().
# ---------------------------------------------------------------------------

# RomulanLib is built from C++23 modules and uses `import std`, which CMake only
# enables if this is set before the CXX language is enabled -- and project()
# enables it. Below project(), every module fails with "could not find module
# 'std'".
include(${CMAKE_CURRENT_SOURCE_DIR}/external/RomulanLib/cmake/import_std.cmake)

# vcpkg installs the libraries listed in RomulanLib's own vcpkg.json, so a
# RomulanLib update that needs a new library works without any change here.
# vcpkg reads this when project() runs.
set(VCPKG_MANIFEST_DIR "${CMAKE_CURRENT_SOURCE_DIR}/external/RomulanLib"
    CACHE PATH "The vcpkg manifest (vcpkg.json) to install from")

# The Profiling preset turns this on: Tracy, a profiler (vcpkg feature
# "profiling"). Also read when project() runs.
option(ENABLE_PROFILER "Build with the Tracy profiler" OFF)
if(ENABLE_PROFILER)
    list(APPEND VCPKG_MANIFEST_FEATURES "profiling")
endif()

project(Graphics925 CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Programs go to <build>/<Config>/ (e.g. cmake-build-debug/Debug/), one level
# below the <build>/data/ tree they read their shaders and assets from.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIG>")

# RomulanLib: the libraries romulan::renderer and romulan::core, and the CMake
# helpers used below.
add_subdirectory(external/RomulanLib)

# GPR925_EngineLib (external/GPR925_EngineLib, a git submodule): the course's
# header-only maths library, target EngineLib (vectors, matrices, fixed point).
add_subdirectory(external/GPR925_EngineLib)

# ---------------------------------------------------------------------------
# The samples program
# ---------------------------------------------------------------------------
add_executable(samples src/main.cc)

# romulan::renderer brings everything else with it: Vulkan, SDL3, GLM, VMA,
# ImGui. EngineLib is the maths library.
target_link_libraries(samples PRIVATE romulan::renderer EngineLib)

# Warnings at /W4, and a warning is an error (/WX). Fix the warning, do not
# silence it. Third-party headers (vcpkg, RomulanLib's externals/) are left
# out; RomulanLib's modules are checked too, since they are compiled with
# these flags when a sample imports them.
romulan_enable_warnings(samples)

# Every sample folder under samples/: its .cppm modules and its .slang shaders.
#   samples/<id>/*.cppm   -> compiled into `samples`
#   samples/<id>/*.slang  -> <build>/data/shaders/<id>/<file>.<Entry>.spv
# A new folder or file is picked up by the next build. Extra slangc options go
# in SLANG_FLAGS, e.g.
#   romulan_add_samples(samples SLANG_FLAGS -capability spvRayQueryKHR)
romulan_add_samples(samples)

# Copy assets/ to <build>/data/.
romulan_stage_shared_assets(
    ASSET_DIR   ${CMAKE_CURRENT_SOURCE_DIR}/assets
    TARGET_NAME samples_assets)
add_dependencies(samples samples_assets)
