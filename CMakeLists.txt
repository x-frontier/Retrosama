cmake_minimum_required(VERSION 3.16)
project(Retrosama C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(retrosama
    src/main.cpp
)

# SDL2 comes from the devkitPro Wii U portlibs (wiiu-sdl2).
find_package(PkgConfig REQUIRED)
pkg_check_modules(SDL2 REQUIRED sdl2)

target_include_directories(retrosama PRIVATE ${SDL2_INCLUDE_DIRS})
target_link_directories(retrosama PRIVATE ${SDL2_LIBRARY_DIRS})
target_link_libraries(retrosama PRIVATE ${SDL2_LIBRARIES} wut)

# Wii U packaging helpers provided by the devkitPro/WUT CMake toolchain.
if(COMMAND wut_create_rpx)
    wut_create_rpx(retrosama)
endif()

if(COMMAND wut_create_wuhb)
    wut_create_wuhb(retrosama
        NAME "Retrosama"
        SHORTNAME "Retrosama"
        AUTHOR "Aurou"
        ICON meta/icon.png
        TVSPLASH meta/splash-tv.png
        DRCSPLASH meta/splash-drc.png
        CONTENT content
    )
endif()
