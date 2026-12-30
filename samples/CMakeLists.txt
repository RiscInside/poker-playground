add_executable(SolveClairvoyanceGame SolveClairvoyanceGame.cpp)
target_link_libraries(SolveClairvoyanceGame PRIVATE gameSamples)

add_executable(SolveRockPaperScissors SolveRockPaperScissors.cpp)
target_link_libraries(SolveRockPaperScissors PRIVATE gameSamples)

add_executable(SolveRiver SolveRiver.cpp)
target_link_libraries(SolveRiver PRIVATE poker)

if(BUILD_TESTING)
    add_test(NAME SolveRiver COMMAND SolveRiver)
endif()
