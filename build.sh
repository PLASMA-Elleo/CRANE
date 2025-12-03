#!/bin/bash

BuildType=$1

rm -rf build
mkdir build

if [[ $BuildType == 'debug' ]]; then
  cmake -DCMAKE_CXX_COMPILER=g++ -DCMAKE_C_COMPILER=gcc -DCMAKE_BUILD_TYPE:STRING=debug -S src -B build/
else
  cmake -DCMAKE_CXX_COMPILER=g++ -DCMAKE_C_COMPILER=gcc -S src -B build/
fi

cd build
make -j4
cd ..


