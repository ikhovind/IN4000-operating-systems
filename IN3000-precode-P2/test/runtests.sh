#!/bin/bash

# You may have to run cmake .. in the build directory before running this script
if [ ! -d "$DIR" ] ; then
  mkdir build
  cd build 
  cmake ..
  cd ..
fi


cd build 
make
ctest --verbose
