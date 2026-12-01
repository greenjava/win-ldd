cmake_minimum_required(VERSION 3.16...3.31)

project(ldd
    VERSION 1.0.0
    DESCRIPTION "ldd for Windows: list the DLL dependencies of a PE file"
    LANGUAGES CXX
)

include(GNUInstallDirs)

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

install(TARGETS ldd
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
