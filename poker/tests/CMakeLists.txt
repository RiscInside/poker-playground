add_executable(TestRanges TestRanges.cpp)
add_executable(TestGameState TestGameState.cpp)

target_link_libraries(TestRanges PRIVATE poker games)
target_link_libraries(TestGameState PRIVATE poker games)
