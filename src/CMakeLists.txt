add_subdirectory(lua-5.5.1/src/)
add_subdirectory(physfs-release-3.2.0/src/)
add_subdirectory(resid-0.16/)

# Specify the C++ file and the Lua file(s) it embeds
set_source_files_properties(system.cpp PROPERTIES
    OBJECT_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/base.lua;${CMAKE_CURRENT_SOURCE_DIR}/hero.bin"
)

add_library(system STATIC
    analog.cpp
    host.cpp
    hud.cpp
    proton.cpp
    storage.cpp
    sound.cpp
    stats.cpp
    system.cpp
    timer.cpp
    vdc.cpp
)

target_link_libraries(system resid)
