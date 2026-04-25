find_package(GTest CONFIG REQUIRED)

add_executable(test_scrum334 test_scrum334.cpp)

target_link_libraries(test_scrum334 PRIVATE
    GTest::gtest
    GTest::gtest_main
    DungeonGameLib
)

target_include_directories(test_scrum334 PRIVATE
    ${PROJECT_SOURCE_DIR}/src
    ${PROJECT_SOURCE_DIR}/src/Game
    ${PROJECT_SOURCE_DIR}/src/Engine
    ${PROJECT_SOURCE_DIR}/src/ECS
)

add_test(NAME test_scrum334 COMMAND test_scrum334)
