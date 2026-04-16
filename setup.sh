#!/bin/bash

set -e

echo "--- installing cmake with github bash script ---"
wget https://github.com/Kitware/CMake/releases/download/v4.3.1/cmake-4.3.1-linux-x86_64.sh
chmod +x cmake-4.3.1-linux-x86_64.sh
sudo ./cmake-4.3.1-linux-x86_64.sh --prefix=/usr/local --skip-license
cmake --version

echo "--- installing ninja for faster c compilation ---"
sudo apt-get update && sudo apt-get install -y wget unzip
sudo wget -qO /tmp/ninja.zip https://github.com/ninja-build/ninja/releases/latest/download/ninja-linux.zip
sudo unzip -o /tmp/ninja.zip -d /usr/local/bin/
sudo chmod a+x /usr/local/bin/ninja
rm /tmp/ninja.zip
ninja --version

echo "--- installing gcc ---"
sudo apt-get install -y gcc g++

echo "--- building .exe with ninja ---"
cmake -B build -G Ninja
cmake --build build -j 8

echo "--- Build Complete ---"