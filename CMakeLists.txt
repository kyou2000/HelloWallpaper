cmake_minimum_required(VERSION 3.16)
project(WallPaper LANGUAGES C CXX OBJCXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(BACKGROUNDRENDER "wallpaperrender")
set(WALLPAPER "wallpaper")

set(WALLPAPER_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/ui/src")
set(RENDER_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/renderer/src")

# 额外的依赖
set(METALCPP_HOME $ENV{METALCPP_HOME})
set(STB_PATH $ENV{STB_PATH})
set(SQLITE_HOME $ENV{SQLITE_HOME})

message(STATUS "METALCPP_HOME : ${METALCPP_HOME}")
message(STATUS "STB_PATH : ${STB_PATH}")
message(STATUS "SQLITE_HOME : ${SQLITE_HOME}")

add_executable(${WALLPAPER} 
    ${WALLPAPER_SOURCE}/main.cpp
    ${WALLPAPER_SOURCE}/utils/utils.cpp
    ${WALLPAPER_SOURCE}/utils/file.cpp
    ${WALLPAPER_SOURCE}/ui/app.cpp
    ${WALLPAPER_SOURCE}/ui/viewmenu.cpp
    ${WALLPAPER_SOURCE}/ui/sdlctx.cpp
    ${WALLPAPER_SOURCE}/ui/widget.cpp
    ${WALLPAPER_SOURCE}/ui/player.cpp
    ${WALLPAPER_SOURCE}/ui/dropdownmenu.cpp
    ${WALLPAPER_SOURCE}/ui/rightclickmenu.cpp
    ${WALLPAPER_SOURCE}/decode/decodecpu.cpp
    ${WALLPAPER_SOURCE}/decode/framesolt.cpp
    ${WALLPAPER_SOURCE}/decode/decodemetal.mm
    ${WALLPAPER_SOURCE}/childprocess/childprocess.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/screenmanager/screen.mm
)

add_executable(${BACKGROUNDRENDER} 
    ${RENDER_SOURCE}/main.cpp
    ${RENDER_SOURCE}/utils.cpp
    ${RENDER_SOURCE}/framesolt.cpp
    ${RENDER_SOURCE}/background.mm
    ${RENDER_SOURCE}/backgroundrender.cpp
    ${RENDER_SOURCE}/metal_impl.cpp
    ${RENDER_SOURCE}/videodecodergpu.mm
)

if(APPLE)
    if(NOT SQLITE_HOME)
        message(FATAL_ERROR "SQLITE_HOME is not set. Run ./build.sh or export SQLITE_HOME before configuring")
    endif()

    find_package(SDL3 REQUIRED)
    find_package(SDL3_ttf REQUIRED)
    find_path(FFMPEG_INCLUDE_DIR libavformat/avformat.h REQUIRED)
    find_library(AVCODEC_LIBRARY avcodec REQUIRED)
    find_library(AVFORMAT_LIBRARY avformat REQUIRED)
    find_library(AVUTIL_LIBRARY avutil REQUIRED)
    find_library(SWSCALE_LIBRARY swscale REQUIRED)
    if(EXISTS "${SQLITE_HOME}/libsqlite3.a")
        set(SQLITE_STATIC_LIBRARY "${SQLITE_HOME}/libsqlite3.a")
    elseif(EXISTS "${SQLITE_HOME}/lib/libsqlite3.a")
        set(SQLITE_STATIC_LIBRARY "${SQLITE_HOME}/lib/libsqlite3.a")
    else()
        message(FATAL_ERROR "libsqlite3.a not found in ${SQLITE_HOME} or ${SQLITE_HOME}/lib; a static SQLite build is required")
    endif()
    message(STATUS "SQLite static library: ${SQLITE_STATIC_LIBRARY}")
endif()

target_include_directories(${WALLPAPER} PRIVATE 
    ${CMAKE_CURRENT_SOURCE_DIR}/ui/include
    ${CMAKE_CURRENT_SOURCE_DIR}/ipc
    ${CMAKE_CURRENT_SOURCE_DIR}/3rdparty
    ${CMAKE_CURRENT_SOURCE_DIR}/screenmanager
    ${STB_PATH}
)

target_include_directories(${BACKGROUNDRENDER} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/renderer/include
    ${CMAKE_CURRENT_SOURCE_DIR}/screenmanager
    ${CMAKE_CURRENT_SOURCE_DIR}/ipc
    ${STB_PATH}
    ${METALCPP_HOME}
)

if(TARGET SDL3::SDL3_main)
    target_link_libraries(${WALLPAPER} PRIVATE SDL3::SDL3_main)
endif()

# macOS需要链接框架，并提供专用宏
if(APPLE)
    message(STATUS "Apple platform")
    target_link_libraries(${WALLPAPER} PRIVATE SDL3::SDL3 SDL3_ttf::SDL3_ttf)
    target_include_directories(${WALLPAPER} PRIVATE ${FFMPEG_INCLUDE_DIR})
    target_link_libraries(${WALLPAPER} PRIVATE ${AVFORMAT_LIBRARY} ${AVCODEC_LIBRARY} ${AVUTIL_LIBRARY} ${SWSCALE_LIBRARY})
    target_link_libraries(${WALLPAPER} PRIVATE "${SQLITE_STATIC_LIBRARY}")
    target_compile_definitions(${WALLPAPER} PRIVATE MacOSX_)
    add_library(wallpaper_macos_frameworks INTERFACE)
    target_link_libraries(wallpaper_macos_frameworks INTERFACE
            "-framework VideoToolbox"
            "-framework Metal"
            "-framework QuartzCore"
            "-framework AppKit"
            "-framework Foundation"
            "-framework AVFoundation"
            "-framework CoreVideo"
            "-framework CoreMedia"
            "-framework CoreGraphics"
            "-framework CoreFoundation"
            objc
    )
    target_link_libraries(${WALLPAPER} PRIVATE wallpaper_macos_frameworks)
    target_link_libraries(${BACKGROUNDRENDER} PRIVATE wallpaper_macos_frameworks)
endif()
