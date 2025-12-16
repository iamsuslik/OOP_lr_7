cmake_minimum_required(VERSION 3.10)
project(lab7_async)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG release-1.12.1
)

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(googletest)

find_package(Threads REQUIRED)

add_executable(lab7_async
    main_async.cpp
    src/game.cpp
    src/dice.cpp
    src/factory.cpp
    src/npc.cpp
    src/observer.cpp
    src/visitor.cpp
    src/slaver.cpp
    src/knight.cpp
    src/squirrel.cpp
)

target_include_directories(lab7_async PRIVATE include)
target_link_libraries(lab7_async Threads::Threads)

if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/test/test_all.cpp)
    add_executable(tests
        test/test_all.cpp
        test/test_factory.cpp
        src/npc.cpp
        src/observer.cpp
        src/visitor.cpp
        src/slaver.cpp
        src/knight.cpp
        src/squirrel.cpp
    )

    target_include_directories(tests PRIVATE include)

    target_link_libraries(tests
        PRIVATE
        gtest
        gtest_main
        Threads::Threads
    )
    
    include(GoogleTest)
    gtest_discover_tests(tests)
    
    message(STATUS "Тесты скомпилированы: используйте 'make tests' и './tests' или 'ctest'")
else()
    message(WARNING "Файл test/test_all.cpp не найден, тесты не будут собраны")
endif()
