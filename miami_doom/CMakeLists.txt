cmake_minimum_required(VERSION 3.16)
project(MiamiDoom VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Strict warnings
if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Fallback find-modules (for SDL2_mixer on distros without CMake targets)
list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/cmake")

# SDL2 discovery
find_package(SDL2 REQUIRED)
find_package(SDL2_image REQUIRED)
find_package(SDL2_mixer REQUIRED)

# Collect all source files
file(GLOB_RECURSE SOURCES "src/*.cpp")

add_executable(miami_doom ${SOURCES})

target_include_directories(miami_doom PRIVATE src)

# Link SDL2 libraries — try modern target names, fall back to variables
if(TARGET SDL2::SDL2)
    target_link_libraries(miami_doom PRIVATE SDL2::SDL2)
else()
    target_include_directories(miami_doom PRIVATE ${SDL2_INCLUDE_DIRS})
    target_link_libraries(miami_doom PRIVATE ${SDL2_LIBRARIES})
endif()

if(TARGET SDL2::SDL2main)
    target_link_libraries(miami_doom PRIVATE SDL2::SDL2main)
endif()

if(TARGET SDL2_image::SDL2_image)
    target_link_libraries(miami_doom PRIVATE SDL2_image::SDL2_image)
else()
    target_include_directories(miami_doom PRIVATE ${SDL2_IMAGE_INCLUDE_DIRS})
    target_link_libraries(miami_doom PRIVATE ${SDL2_IMAGE_LIBRARIES})
endif()

if(TARGET SDL2_mixer::SDL2_mixer)
    target_link_libraries(miami_doom PRIVATE SDL2_mixer::SDL2_mixer)
else()
    target_include_directories(miami_doom PRIVATE ${SDL2_MIXER_INCLUDE_DIRS})
    target_link_libraries(miami_doom PRIVATE ${SDL2_MIXER_LIBRARIES})
endif()

# Math library on Linux
if(UNIX AND NOT APPLE)
    target_link_libraries(miami_doom PRIVATE m)
endif()

# Copy assets to build directory after build
add_custom_target(copy_assets ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/assets"
        "${CMAKE_BINARY_DIR}/assets"
    COMMENT "Copying assets to build directory"
)
add_dependencies(miami_doom copy_assets)

# Copy SDL DLLs on Windows
if(WIN32)
    add_custom_command(TARGET miami_doom POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_RUNTIME_DLLS:miami_doom>
            $<TARGET_FILE_DIR:miami_doom>
        COMMAND_EXPAND_LISTS
    )
endif()

# Install
install(TARGETS miami_doom DESTINATION bin)
install(DIRECTORY assets DESTINATION share/miami_doom)
