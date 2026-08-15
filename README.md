# Rasterizer

## Overview

width: ``1024`` (see RASTERIZER_WIDTH) <br>
height: ``512`` (see RASTERIZER_HEIGHT) <br>
coordinate system: ``right-hand`` <br>
matricies: ``row-major``


## Optimizations

TODO

## Install Building Tools

#### Quick

````bash setup.sh````

#### Individually

All commands unix based

#### CMake

```bash
wget https://github.com/Kitware/CMake/releases/download/v4.3.1/cmake-4.3.1-linux-x86_64.sh
chmod +x cmake-4.3.1-linux-x86_64.sh
sudo ./cmake-4.3.1-linux-x86_64.sh --prefix=/usr/local --skip-license
rm cmake-4.3.1-linux-x86_64.sh
cmake --version
```

#### Ninja C Generator

Installation from github

```bash 
sudo wget -qO /usr/local/bin/ninja.gz https://github.com/ninja-build/ninja/releases/latest/download/ninja-linux.zip
sudo gunzip /usr/local/bin/ninja.gz
sudo chmod a+x /usr/local/bin/ninja
ninja --version
```

#### gcc

```bash
sudo apt-get install -y gcc
```

## Build executable

```bash
cmake -B build -G Ninja

cmake --build build -j 8
```

