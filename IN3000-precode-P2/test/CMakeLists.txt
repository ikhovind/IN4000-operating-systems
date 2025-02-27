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
add_custom_target(build_kernel
  COMMAND make -C ../../2_pre
  VERBATIM
  COMMENT "Building kernel using external Makefile"
)

# Fetch GoogleTest
include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/heads/main.zip
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE  # Ensure the extracted files use the timestamp of extraction
)

set(OBJECT_FILES
  ${CMAKE_CURRENT_SOURCE_DIR}/../2_pre/lock.o
  ${CMAKE_CURRENT_SOURCE_DIR}/../2_pre/scheduler.o
  ${CMAKE_CURRENT_SOURCE_DIR}/../2_pre/util.o
  ${CMAKE_CURRENT_SOURCE_DIR}/../2_pre/print.o
)

FetchContent_MakeAvailable(googletest)
# Add the executable for the test
add_executable(lock_test lock_test.cpp ../2_pre/kernel.c ${OBJECT_FILES})

target_compile_definitions(lock_test PRIVATE TESTING)


set_target_properties(lock_test PROPERTIES C_STANDARD 99 COMPILE_OPTIONS "-m32" LINK_FLAGS "-m32")

add_dependencies(lock_test build_kernel)

target_link_libraries(lock_test gtest gtest_main)
# Link against GoogleTest
# target_link_libraries(lock_test gtest gtest_main)

# Add the test
add_test(NAME LockTest COMMAND lock_test)
