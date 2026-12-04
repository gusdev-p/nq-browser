cmake_minimum_required(VERSION 3.20)

project(NQ-Browser
    VERSION 0.0.1
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(PkgConfig REQUIRED)

pkg_check_modules(GTKMM REQUIRED IMPORTED_TARGET gtkmm-4.0)
pkg_check_modules(WEBKIT REQUIRED IMPORTED_TARGET webkitgtk-6.0)
pkg_check_modules(ADWAITA REQUIRED IMPORTED_TARGET libadwaita-1)

add_executable(nq-browser
    src/main.cpp
)

target_link_libraries(nq-browser PRIVATE
    PkgConfig::GTKMM
    PkgConfig::WEBKIT
    PkgConfig::ADWAITA
)