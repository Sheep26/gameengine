#!/usr/bin/bash

shopt -s globstar
mkdir -p build

cd core
rm -f build/core/libcore.so
rm -rf build/include

cp -r include build/include
gcc -Ibuild/include -fPIC -c ./**/*.c
g++ -Ibuild/include -fPIC -c ./**/*.cpp

g++ -shared -o build/core/libcore.so ./*.o -lvulkan -lglfw
rm *.o

# gcc -Ibuild/include -lvulkan -lglfw -fPIC -shared ./**/*.c -o build/core/libcore.so
cd ../