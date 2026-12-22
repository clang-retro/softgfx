# softgfx

[![built with clang-retro](https://clang-retro.github.io/assets/brand/badges/built-with.svg)](https://clang-retro.github.io/)

softgfx is a clean-room implementation of the graphics APIs of old PC
games: WinG, DirectDraw, Direct3D (immediate mode up to Direct3D 9, and
retained mode),
DirectInput, DirectSound, DirectMusic, DirectPlay (with DirectPlay Voice), Glide 2.x, Direct2D,
DirectWrite and WIC (BMP and PNG). It operates on Linux and other Unix systems, Mac OS X,
Windows 3.x and 32-bit DOS. Each API is a separate static library, so a
program links only the APIs that it uses. Direct3D and Glide draw
with [softgl](https://github.com/clang-retro/softgl).

## Quick start

    git clone https://github.com/clang-retro/softgl ../softgl
    make -C ../softgl NURBS=0
    make check
    make examples
    build/examples/d3dcube

## Documentation

Refer to [docs/index.md](docs/index.md).

## License

Apache License v2.0 with LLVM Exceptions. Refer to [LICENSE](LICENSE)
and [docs/license.md](docs/license.md).
