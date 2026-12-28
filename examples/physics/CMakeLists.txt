cmake_minimum_required(VERSION 3.20)

# Also build directly from this directory without the graphics toolchain.
if (CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR)
    project(physics_example LANGUAGES C)
    include(CTest)
endif()

if (NOT TARGET box2d::box2d)
    find_package(box2d 3.1.1 EXACT CONFIG REQUIRED)
endif()

add_library(physics_demo STATIC simulation.c)
target_link_libraries(physics_demo PUBLIC box2d::box2d)
if (UNIX)
    target_link_libraries(physics_demo PUBLIC m)
endif()

add_executable(physics main.c)
target_link_libraries(physics PRIVATE physics_demo)
set_target_properties(physics physics_demo PROPERTIES
    C_STANDARD 11 C_STANDARD_REQUIRED YES C_EXTENSIONS NO)

if (BUILD_TESTING)
    enable_testing()
    add_executable(physics_tests tests.c)
    target_link_libraries(physics_tests PRIVATE physics_demo)
    set_target_properties(physics_tests PROPERTIES
        C_STANDARD 11 C_STANDARD_REQUIRED YES C_EXTENSIONS NO)
    add_test(NAME physics.behavior COMMAND physics_tests)
    add_test(NAME physics.demo COMMAND physics)
endif()

if (TARGET surv AND SURV_ENGINE_FRAMEWORK)
    add_executable(physics_window scene.c)
    target_link_libraries(physics_window PRIVATE physics_demo surv)
endif()
