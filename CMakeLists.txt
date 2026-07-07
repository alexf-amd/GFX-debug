cmake_minimum_required(VERSION 3.20)
project(gfx-debug)

set(GFX_ENABLE_SCENE ON CACHE BOOL "" FORCE)

include(FetchContent)
FetchContent_Declare(gfx GIT_REPOSITORY https://github.com/gboisse/gfx.git GIT_TAG master)
FetchContent_MakeAvailable(gfx)

add_executable(main main.cpp)
target_link_libraries(main PRIVATE gfx)

add_custom_command(TARGET main POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_RUNTIME_DLLS:main> $<TARGET_FILE_DIR:main>
    COMMAND_EXPAND_LISTS)
