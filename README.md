# CPU Path Tracer

Path Tracer that runs on CPU in C++.


## Latest Renders:<br>
- 04/12/26 add triangles and 3d models

![BVH visualization](renders/BVHVis.png)<br>
![demonskull](renders/demonskull.png)<br>
![1kballs](renders/1kballs.png)<br>
![1kballsnight](renders/1kballsnight.png)<br>
![LightBall](renders/lightball.png)<br>
![LightBall](renders/lightballwide.png)<br>


# Building from source

## Windows
- install a c++ compiler, cmake and ninja <br>
```batch
winget install cmake
winget install LLVM.LLVM
winget install Ninja-build.Ninja

```
- clone the repo. <br>
```batch
git clone --recursive https://github.com/fahad-cpp/PathTracer PathTracer
cd PathTracer

```
- build using cmake with ninja and run <br>
```batch
cmake -S . -B build -G "Ninja" -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
build\PathTracer.exe

```
## Linux
- install a c++ compiler, cmake and ninja using your package manager <br>
```bash
sudo pacman -S clang ninja cmake

```
- clone the repo
```bash
git clone --recursive https://github.com/fahad-cpp/PathTracer PathTracer
cd PathTracer

```
- build using cmake with ninja and run <br>
```bash
cmake -S . -B build -G "Ninja" -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
./build/PathTracer

```

# Input
- `R` - Render again
- `P` - Print to PPM
- `ESC` - Exit
