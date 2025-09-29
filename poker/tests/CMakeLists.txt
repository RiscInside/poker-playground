add_executable(TestRanges TestRanges.cpp)
add_executable(TestGameState TestGameState.cpp)
add_executable(PrintPokerGame PrintPokerGame.cpp)
add_executable(TestRangeLoader TestRangeLoader.cpp)

target_link_libraries(TestRanges PRIVATE poker games)
target_link_libraries(TestGameState PRIVATE poker games)
target_link_libraries(PrintPokerGame PRIVATE poker games)
target_link_libraries(TestRangeLoader PRIVATE poker games)
