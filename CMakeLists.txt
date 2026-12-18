cmake_minimum_required(VERSION 3.21)

project(
    glyphwave
    VERSION 1.0.0
    DESCRIPTION "A minimalist ASCII video player"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(
        CMAKE_BUILD_TYPE Release
        CACHE STRING "Build type"
        FORCE
    )
endif()

find_package(
    Qt6 6.8 REQUIRED
    COMPONENTS
        Widgets
        Multimedia
        Concurrent
)

qt_add_executable(
    glyphwave
    src/main.cpp
    src/renderer.hpp
    src/themes.hpp
)

if(WIN32)
    # GUI app (no console window) + embedded .exe icon
    target_sources(glyphwave PRIVATE packaging/windows/glyphwave.rc)
    set_target_properties(glyphwave PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

target_link_libraries(
    glyphwave
    PRIVATE
        Qt6::Widgets
        Qt6::Multimedia
        Qt6::Concurrent
)

target_compile_definitions(
    glyphwave
    PRIVATE
        GLYPHWAVE_VERSION="${PROJECT_VERSION}"
)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(
        glyphwave
        PRIVATE
            -Wall
            -Wextra
            -Wpedantic
    )
endif()

include(GNUInstallDirs)

install(
    TARGETS glyphwave
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if(UNIX AND NOT APPLE)
    install(
        FILES packaging/glyphwave.desktop
        DESTINATION ${CMAKE_INSTALL_DATADIR}/applications
    )

    install(
        FILES packaging/glyphwave.svg
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps
    )

    foreach(size 16 24 32 48 64 128 256 512)
        install(
            FILES packaging/icons/glyphwave-${size}.png
            DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/${size}x${size}/apps
            RENAME glyphwave.png
        )
    endforeach()
endif()

install(
    FILES config/glyphwave.ini
    DESTINATION ${CMAKE_INSTALL_DATADIR}/glyphwave
)

