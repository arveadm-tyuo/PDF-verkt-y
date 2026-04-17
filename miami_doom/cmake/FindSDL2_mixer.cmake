# Fallback FindSDL2_mixer.cmake for systems without SDL2_mixer CMake targets
# Only used when find_package(SDL2_mixer) doesn't provide SDL2_mixer::SDL2_mixer

find_package(PkgConfig QUIET)
if(PKG_CONFIG_FOUND)
    pkg_check_modules(SDL2_MIXER QUIET SDL2_mixer)
endif()

find_path(SDL2_MIXER_INCLUDE_DIR SDL_mixer.h
    HINTS ${SDL2_MIXER_INCLUDE_DIRS}
    PATH_SUFFIXES SDL2
)

find_library(SDL2_MIXER_LIBRARY
    NAMES SDL2_mixer
    HINTS ${SDL2_MIXER_LIBRARY_DIRS}
)

include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(SDL2_mixer
    REQUIRED_VARS SDL2_MIXER_LIBRARY SDL2_MIXER_INCLUDE_DIR
)

if(SDL2_mixer_FOUND AND NOT TARGET SDL2_mixer::SDL2_mixer)
    add_library(SDL2_mixer::SDL2_mixer UNKNOWN IMPORTED)
    set_target_properties(SDL2_mixer::SDL2_mixer PROPERTIES
        IMPORTED_LOCATION "${SDL2_MIXER_LIBRARY}"
        INTERFACE_INCLUDE_DIRECTORIES "${SDL2_MIXER_INCLUDE_DIR}"
    )
endif()

set(SDL2_MIXER_LIBRARIES ${SDL2_MIXER_LIBRARY})
set(SDL2_MIXER_INCLUDE_DIRS ${SDL2_MIXER_INCLUDE_DIR})
