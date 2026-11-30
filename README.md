# Rasterizer

## Overview

width: ``1280`` (see RASTERIZER_WIDTH) <br>
height: ``720`` (see RASTERIZER_HEIGHT) <br>
coordinate system: ``right-hand`` <br>
matricies: ``row-major`` <br>
camera: looking at negative Z

## Commands

General Usage: ``rasterizer.exe -flag <args>``

``-l``: draw a line<br>
Usage: ``rasterizer.exe -l x1 y1 x2 y2``<br>

``-t``: draw a triangle<br>
Usage: ``rasterizer.exe -t x1 y1 x2 y2 x3 y3``<br>

``-m``: render a model <br>
Usage: ``rasterizer.exe -m <path_to_model> <path_to_model2>``<br>

``-b``: enable benchmarking mode <br>
Usage: ``rasterizer.exe -b -m <path_to_model> <path_to_model2>``<br>


## Installation

Note: most of these commands depend on the system, hence they might have to be adjusted.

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

Boggie, Diablo3 pose and the african head are used as test models. All models were taken from https://github.com/ssloy/tinyrenderer/tree/master/obj.

Diablo3: ``rasterizer.exe -m ./objects/diablo3/diablo3_pose.obj``
African Head: ``rasterizer.exe -m ./objects/african_head/african_head.obj ./objects/african_head/african_head_eye_inner.obj``
Boggie: ``rasterizer.exe -m ./objects/boggie/body.obj ./objects/boggie/eyes.obj ./objects/boggie/head.obj``
Simple: ``rasterizer.exe -m ./objects/simple/sample_model.obj``

# Benchmarking

### 1. Configure benchmarker

Adjust the configuration in benchmarks/config.json to whatever will be benchmarked. Ensure that the spinup_time is equal to the SPINUP_TIME defined in ``constants.h``.

### 2. Run the script

Run the python script from the root dir using ``python benchmarks/main.py``

### (Optional) 3. Analyze the results

Optionally analyze the data saved in ``samples/<date_and_time>-results.json`` in a program of your choice.
