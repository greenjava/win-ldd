cmake_minimum_required(VERSION 3.16...3.31)

if(NOT DEFINED LDD_VERSION)
    set(LDD_VERSION 1.0.0)
endif()

project(ldd
    VERSION ${LDD_VERSION}
    DESCRIPTION "ldd for Windows: list the DLL dependencies of a PE file"
    LANGUAGES CXX
)

include(GNUInstallDirs)

option(LDD_STATIC_RUNTIME "Link the C and C++ runtime statically" ON)

# Set before any target is created (policy CMP0091 is NEW at this version).
if(LDD_STATIC_RUNTIME AND MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

add_executable(ldd
    src/main.cpp
)

set_target_properties(ldd PROPERTIES
    CXX_STANDARD 11
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
    DEBUG_POSTFIX "d"
)

if(MSVC)
    target_compile_options(ldd PRIVATE /W4)
else()
    target_compile_options(ldd PRIVATE -Wall -Wextra)
endif()

if(LDD_STATIC_RUNTIME AND MINGW)
    target_link_options(ldd PRIVATE -static)
endif()

install(TARGETS ldd
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
