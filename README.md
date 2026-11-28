# WinMIPS64 

WinMIPS64 is a simulator of the MIPS architecture, created by Mike Scott (mscott@indigo.ie). Original Website: http://indigo.ie/~mscott

Nowadays it is still used for teaching in various spanish-speaking universities.

## Qt6 port

A portable Qt6/C++17 implementation lives in [`qt/`](qt/README.md). It reuses
the simulator engine, rebuilds the MFC interface with Qt Widgets and can be
built on Linux, Windows and macOS. The original MFC project is kept unchanged.

```sh
cmake -S qt -B qt/build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build qt/build
./qt/build/winmips64qt
```
