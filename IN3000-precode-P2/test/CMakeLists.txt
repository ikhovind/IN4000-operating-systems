cmake_minimum_required(VERSION 3.10)
project(P2_tests VERSION 1.0.0)  # Add version information here

project(LockTests)

# Set the C standard
set(CMAKE_C_STANDARD 11)

set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -m32")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -m32")
set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -m32")

# Enable testing
enable_testing()
# Kernel build using the external Makefile

# Fetch GoogleTest
include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/heads/main.zip
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE  # Ensure the extracted files use the timestamp of extraction
)

set(SOURCE_FILES
  ${CMAKE_CURRENT_SOURCE_DIR}/../2_pre/lock.c
  ${CMAKE_CURRENT_SOURCE_DIR}/../2_pre/util.c
  ${CMAKE_CURRENT_SOURCE_DIR}/../2_pre/print.c
  ${CMAKE_CURRENT_SOURCE_DIR}/../2_pre/kernel.c 
  ${CMAKE_CURRENT_SOURCE_DIR}/../2_pre/scheduler.c
)

FetchContent_MakeAvailable(googletest)

set(TEST_SOURCES
    lock_test.cpp
    scheduler_test.cpp
    # Add more test files as needed
)

# Iterate over each test file, create an executable and register it
foreach(test_source ${TEST_SOURCES})
    # Get the filename without an extension to use as the target name
    get_filename_component(test_name ${test_source} NAME_WE)
    
    # Add each test source file as an executable
    add_executable(${test_name} ${test_source} ${SOURCE_FILES})

    target_compile_definitions(${test_name} PRIVATE TESTING)
    #
    #
    set_target_properties(${test_name} PROPERTIES C_STANDARD 99 LINK_FLAGS "-m32")

    # Link the executable with gtest and any other necessary libraries
    target_link_libraries(${test_name} gtest gtest_main)  # Add additional libraries if needed

    # Add each test as a separate test to CTest
    add_test(NAME ${test_name} COMMAND ${test_name})
endforeach()
