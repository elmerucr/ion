cmake_minimum_required(VERSION 3.25)

message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")

project(triton)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Toggle between fetched, vendored, or pre-installed SDL3
option(TRITON_FETCH "Fetch SDL3 from GitHub if not already populated" ON)
option(TRITON_USE_SYSTEM_SDL3 "Use system-installed SDL3 via find_package" OFF)

set(TRITON_SDL3_VERSION "release-3.4.22")

set(SDL_SHARED OFF CACHE BOOL "Build SDL3 shared library" FORCE)
set(SDL_STATIC ON  CACHE BOOL "Build SDL3 static library" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "Build SDL3 test library" FORCE)
set(SDL_TESTS        OFF CACHE BOOL "Build SDL3 tests" FORCE)
set(SDL_EXAMPLES     OFF CACHE BOOL "Build SDL3 examples" FORCE)
set(SDL_DISABLE_INSTALL ON CACHE BOOL "Skip SDL3 install rules" FORCE)

if(TRITON_USE_SYSTEM_SDL3)
    find_package(SDL3 REQUIRED CONFIG COMPONENTS SDL3-static)
elseif(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/SDL/CMakeLists.txt")
    add_subdirectory(third_party/SDL EXCLUDE_FROM_ALL)
elseif(TRITON_FETCH)
    include(FetchContent)
    FetchContent_Declare(
        sdl3
        GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
        GIT_TAG        ${TRITON_SDL3_VERSION}
        GIT_SHALLOW    TRUE
    )
    # Only print the banner if sdl3 hasn't been populated yet
    FetchContent_GetProperties(sdl3 POPULATED sdl3_populated)
    if(NOT sdl3_populated)
        message(STATUS "Fetching SDL3 ${TRITON_SDL3_VERSION} (first build only)...")
    endif()
    FetchContent_MakeAvailable(sdl3)
else()
    message(FATAL_ERROR
        "SDL3 not found. Either enable -DTRITON_FETCH=ON, "
        "enable -DTRITON_USE_SYSTEM_SDL3=ON, or vendor SDL under third_party/SDL."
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
