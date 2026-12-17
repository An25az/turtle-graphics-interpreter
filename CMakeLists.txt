cmake_minimum_required(VERSION 3.21)
project(TurtleGraphicsM6 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(TURTLE_BUILD_GUI "Build the SDL2 graphical application and rendering tests" ON)

add_library(turtle_core src/parser.cpp src/turtle.cpp src/interpreter.cpp)
target_include_directories(turtle_core PUBLIC src)

include(CTest)
if(TURTLE_BUILD_GUI)
    find_package(SDL2 2.0.18 CONFIG QUIET)
    if(NOT TARGET SDL2::SDL2 AND NOT TARGET SDL2::SDL2-static)
        include(FetchContent)
        set(SDL_SHARED OFF CACHE BOOL "Build shared SDL2")
        set(SDL_STATIC ON CACHE BOOL "Build static SDL2")
        set(SDL_TEST OFF CACHE BOOL "Build SDL2 test library")
        if(POLICY CMP0135)
            cmake_policy(SET CMP0135 NEW)
        endif()
        FetchContent_Declare(SDL2
            URL https://libsdl.org/release/SDL2-2.32.10.tar.gz
            URL_HASH SHA256=5f5993c530f084535c65a6879e9b26ad441169b3e25d789d83287040a9ca5165)
        FetchContent_MakeAvailable(SDL2)
    endif()

    if(TARGET SDL2::SDL2-static)
        set(turtle_sdl SDL2::SDL2-static)
    else()
        set(turtle_sdl SDL2::SDL2)
    endif()

    add_library(turtle_canvas src/canvas.cpp)
    target_link_libraries(turtle_canvas PUBLIC turtle_core ${turtle_sdl})

    add_executable(turtle_graphics src/main.cpp)
    target_link_libraries(turtle_graphics PRIVATE turtle_canvas)

    function(copy_sdl_dll target)
        if(WIN32)
            get_target_property(turtle_sdl_type ${turtle_sdl} TYPE)
            if(turtle_sdl_type STREQUAL "SHARED_LIBRARY")
                add_custom_command(TARGET ${target} POST_BUILD COMMAND
                    ${CMAKE_COMMAND} -E copy_if_different
                    "$<TARGET_FILE:${turtle_sdl}>" "$<TARGET_FILE_DIR:${target}>"
                    VERBATIM)
            endif()
        endif()
    endfunction()
    copy_sdl_dll(turtle_graphics)
endif()

if(BUILD_TESTING)
    add_executable(turtle_tests tests/core_tests.cpp)
    target_link_libraries(turtle_tests PRIVATE turtle_core)
    add_test(NAME turtle_core COMMAND turtle_tests "${CMAKE_CURRENT_SOURCE_DIR}/examples")

    if(TURTLE_BUILD_GUI)
        add_executable(turtle_canvas_tests tests/canvas_tests.cpp)
        target_link_libraries(turtle_canvas_tests PRIVATE turtle_canvas)
        copy_sdl_dll(turtle_canvas_tests)
        add_test(NAME turtle_sdl_rendering COMMAND turtle_canvas_tests)
        add_test(NAME turtle_summary COMMAND ${CMAKE_COMMAND}
            "-DTURTLE_APP=$<TARGET_FILE:turtle_graphics>"
            "-DEXAMPLES=${CMAKE_CURRENT_SOURCE_DIR}/examples"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/cli_test.cmake")
    endif()
endif()
