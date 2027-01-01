cmake_minimum_required(VERSION 3.21)

project(NoctalysEditorUtils VERSION 1.0.1 LANGUAGES CXX)

if (NOT DEFINED ENV{GEODE_SDK})
    message(FATAL_ERROR "GEODE_SDK is not set. Point it at the Geode v6.2.1 SDK.")
endif()

file(GLOB_RECURSE MOD_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
)

add_library(${PROJECT_NAME} SHARED ${MOD_SOURCES})

# Geode v6's current example projects use C++23.
target_compile_features(${PROJECT_NAME} PUBLIC cxx_std_23)
set_target_properties(${PROJECT_NAME} PROPERTIES
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN YES
)

add_subdirectory("$ENV{GEODE_SDK}" "${CMAKE_CURRENT_BINARY_DIR}/geode")

# Exact SDK pin. setup_geode_mod also performs its own Geode/GD compatibility checks.
if (DEFINED GEODE_VERSION_FULL AND NOT GEODE_VERSION_FULL VERSION_EQUAL "6.2.1")
    message(FATAL_ERROR
        "Noctaly's Editor Utils requires Geode SDK 6.2.1; found ${GEODE_VERSION_FULL}."
    )
endif()

setup_geode_mod(${PROJECT_NAME})

target_include_directories(${PROJECT_NAME} PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
)
