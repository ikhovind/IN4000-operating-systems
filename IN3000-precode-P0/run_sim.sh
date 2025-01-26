#!/bin/bash

cd 0_pre
make clean && make all
cd ..
bochs -f bochsrc-2021.txt
