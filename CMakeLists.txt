cmake_minimum_required(VERSION 3.20)

project(NQ-Browser
    VERSION 0.0.1
    LANGUAGES CXX C
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(PkgConfig REQUIRED)

pkg_check_modules(GTKMM REQUIRED IMPORTED_TARGET gtkmm-4.0)
pkg_check_modules(WEBKIT REQUIRED IMPORTED_TARGET webkitgtk-6.0)
pkg_check_modules(ADWAITA REQUIRED IMPORTED_TARGET libadwaita-1)
pkg_check_modules(UUID REQUIRED IMPORTED_TARGET uuid)

find_program(GLIB_COMPILE_RESOURCES glib-compile-resources REQUIRED)

add_custom_command(
    OUTPUT ${CMAKE_CURRENT_SOURCE_DIR}/resources/generated/resources.c
    
    COMMAND ${GLIB_COMPILE_RESOURCES}
        ${CMAKE_CURRENT_SOURCE_DIR}/resources/nq.gresource.xml
        --target=${CMAKE_CURRENT_SOURCE_DIR}/resources/generated/resources.c
        --generate-source
        --sourcedir=${CMAKE_CURRENT_SOURCE_DIR}/resources
    
    DEPENDS
        resources/nq.gresource.xml
        resources/generated/main.ui
        resources/generated/main.css
        resources/pages/home/index.html
        resources/pages/home/script.js
        resources/pages/home/style.css
        resources/logo/monochrome/light.svg
        resources/logo/monochrome/dark.svg
        resources/logo/logo.svg

    COMMENT "Compiling resources"
    VERBATIM
)

find_program(BLUEPRINT_COMPILER blueprint-compiler REQUIRED)

add_custom_command(
    OUTPUT ${CMAKE_CURRENT_SOURCE_DIR}/resources/generated/main.ui

    COMMAND ${BLUEPRINT_COMPILER} compile
        --output ${CMAKE_CURRENT_SOURCE_DIR}/resources/generated/main.ui
        ${CMAKE_CURRENT_SOURCE_DIR}/blueprint-ui/main.blp
    
    DEPENDS
        ${CMAKE_CURRENT_SOURCE_DIR}/blueprint-ui/main.blp

    COMMENT "Compiling Blueprint UI"
    VERBATIM
)

add_custom_command(
    OUTPUT ${CMAKE_CURRENT_SOURCE_DIR}/resources/generated/main.css

    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_CURRENT_SOURCE_DIR}/blueprint-ui/main.css
        ${CMAKE_CURRENT_SOURCE_DIR}/resources/generated/main.css
    
    DEPENDS
        ${CMAKE_CURRENT_SOURCE_DIR}/blueprint-ui/main.css

    COMMENT "Copying CSS resources"
    VERBATIM
)

set_source_files_properties(
    ${CMAKE_CURRENT_SOURCE_DIR}/resources/generated/resources.c
    PROPERTIES GENERATED TRUE
)

set_source_files_properties(
    ${CMAKE_CURRENT_SOURCE_DIR}/resources/generated/main.ui
    PROPERTIES GENERATED TRUE
)

add_custom_target(blueprint-ui DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/resources/generated/main.ui)
add_custom_target(css-resources DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/resources/generated/main.css)

add_executable(nq-browser
    src/main.cpp
    src/api/nq.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/resources/generated/resources.c
)

target_include_directories(nq-browser PRIVATE
    ${PROJECT_SOURCE_DIR}/include
)

target_link_libraries(nq-browser PRIVATE
    PkgConfig::GTKMM
    PkgConfig::WEBKIT
    PkgConfig::ADWAITA
    PkgConfig::UUID
)

add_dependencies(nq-browser blueprint-ui css-resources)