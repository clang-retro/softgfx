# softgfx

[![built with clang-retro](https://clang-retro.github.io/assets/brand/badges/built-with.svg)](https://clang-retro.github.io/)

softgfx is a clean-room implementation of the graphics APIs of old PC
games: WinG and DirectDraw now, and Direct3D, DirectSound, DirectInput
and Glide later. It operates on Linux and other Unix systems, Mac OS X,
Windows 3.x and 32-bit DOS. Each API is a separate static library, so a
program links only the APIs that it uses. For 3D drawing, softgfx will
use [softgl](https://github.com/clang-retro/softgl).

## Quick start

    make check
    make examples
    build/examples/ddplasma

## Documentation

Refer to [docs/index.md](docs/index.md).

## License

Apache License v2.0 with LLVM Exceptions. Refer to [LICENSE](LICENSE)
and [docs/license.md](docs/license.md).
