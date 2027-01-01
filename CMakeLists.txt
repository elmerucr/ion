cmake_minimum_required(VERSION 3.25)

project(ion)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ---------------------------------------------------------------------------
# Optimization. Must come before SDL3 and src/ so that all targets inherit it.
# ---------------------------------------------------------------------------

# Single-config generators build without optimization if no type is given
get_property(ION_MULTI_CONFIG GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(NOT ION_MULTI_CONFIG AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")

if(NOT MSVC)
    set(CMAKE_C_FLAGS_RELEASE   "-O3 -DNDEBUG")
    set(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG")
endif()

# Link-time optimization: inlines across source files and libraries
option(ION_LTO "Link-time optimization for release builds" ON)
if(ION_LTO)
    include(CheckIPOSupported)
    check_ipo_supported(RESULT ion_ipo_ok OUTPUT ion_ipo_error)
    if(ion_ipo_ok)
        # also honour the setting in subprojects with an old cmake_minimum_required
        set(CMAKE_POLICY_DEFAULT_CMP0069 NEW)
        set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_RELEASE ON)
    else()
        message(WARNING "LTO not supported: ${ion_ipo_error}")
    endif()
endif()

# Tune for the CPU of the build machine. The binary may not run elsewhere.
option(ION_NATIVE "Optimize for this machine's CPU" ON)
if(ION_NATIVE AND NOT MSVC)
    include(CheckCXXCompilerFlag)
    check_cxx_compiler_flag(-march=native ION_HAS_MARCH_NATIVE)
    if(ION_HAS_MARCH_NATIVE)
        add_compile_options($<$<CONFIG:Release>:-march=native>)
    endif()
endif()

# Toggle between fetched, vendored, or pre-installed SDL3
option(ION_FETCH "Fetch SDL3 from GitHub if not already populated" ON)
option(ION_USE_SYSTEM_SDL3 "Use system-installed SDL3 via find_package" OFF)

set(ION_SDL3_VERSION "release-3.4.22")

set(SDL_SHARED OFF CACHE BOOL "Build SDL3 shared library" FORCE)
set(SDL_STATIC ON  CACHE BOOL "Build SDL3 static library" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "Build SDL3 test library" FORCE)
set(SDL_TESTS        OFF CACHE BOOL "Build SDL3 tests" FORCE)
set(SDL_EXAMPLES     OFF CACHE BOOL "Build SDL3 examples" FORCE)
set(SDL_DISABLE_INSTALL ON CACHE BOOL "Skip SDL3 install rules" FORCE)

if(ION_USE_SYSTEM_SDL3)
    find_package(SDL3 REQUIRED CONFIG COMPONENTS SDL3-static)
elseif(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/SDL/CMakeLists.txt")
    add_subdirectory(third_party/SDL EXCLUDE_FROM_ALL)
elseif(ION_FETCH)
    include(FetchContent)
    FetchContent_Declare(
        sdl3
        GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
        GIT_TAG        ${ION_SDL3_VERSION}
        GIT_SHALLOW    TRUE
    )
    # Only print the banner if sdl3 hasn't been populated yet
    FetchContent_GetProperties(sdl3 POPULATED sdl3_populated)
    if(NOT sdl3_populated)
        message(STATUS "Fetching SDL3 ${ION_SDL3_VERSION} (first build only)...")
    endif()
    FetchContent_MakeAvailable(sdl3)
else()
    message(FATAL_ERROR
        "SDL3 not found. Either enable -DION_FETCH=ON, "
        "enable -DION_USE_SYSTEM_SDL3=ON, or vendor SDL under third_party/SDL."
    )
endif()

if(NOT TARGET SDL3::SDL3 AND NOT TARGET SDL3::SDL3-static)
    message(FATAL_ERROR "SDL3 target not found after configuration.")
endif()

set(SDL3_TARGET SDL3::SDL3)
if(NOT TARGET SDL3::SDL3 AND TARGET SDL3::SDL3-static)
    set(SDL3_TARGET SDL3::SDL3-static)
endif()

include_directories(
	${sdl3_SOURCE_DIR}/include
    src/
    src/lua-5.5.1/src/
    src/physfs-release-3.2.0/src/
    src/resid-0.16/
)

add_subdirectory(src/)

add_executable(${PROJECT_NAME} src/main.cpp)
target_link_libraries(${PROJECT_NAME} PRIVATE system lua physfs::physfs ${SDL3_TARGET})
