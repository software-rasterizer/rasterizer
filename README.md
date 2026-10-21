# Rasterizer

## Overview

width: ``1024`` (see RASTERIZER_WIDTH) <br>
height: ``512`` (see RASTERIZER_HEIGHT) <br>
coordinate system: ``right-hand`` <br>
matricies: ``row-major`` <br>
camera: looking at negative Z

## Commands

Available commands: ``line``, ``triangle``, ``model``

General Usage: ``rasterizer.exe <command>``

``line``: draw a line<br>
Usage: ``rasterizer.exe line x1 y1 x2 y2``<br>

``triangle``: draw a triangle<br>
Usage: ``rasterizer.exe triangle x1 y1 x2 y2 x3 y3``<br>

``model``: render a model <br>
Usage: ``rasterizer.exe model <path_to_model>``<br>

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

# Models

Boggie, Diablo3 pose and the african head are used as test models. All models were taken from https://github.com/ssloy/tinyrenderer/tree/master/obj, with the permissions from their respective creators.

Diablo3: ``rasterizer.exe model ./objects/diablo3/diablo3_pose.obj``
African Head: ``rasterizer.exe model ./objects/african_head/african_head.obj ./objects/african_head/african_head_eye_inner.obj``
Boggie: ``rasterizer.exe model ./objects/boggie/body.obj ./objects/boggie/eyes.obj ./objects/boggie/head.obj``
