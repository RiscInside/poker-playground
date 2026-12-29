set(LIBPOKER_SOURCES
    GameState.cpp
    Combinations.cpp
    Range.cpp
    PokerGame.cpp
    RangeLoader.cpp
)

add_library(poker STATIC ${LIBPOKER_SOURCES})
target_link_libraries(poker PUBLIC games)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
