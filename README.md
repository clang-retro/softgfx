# softgfx

[![built with clang-retro](https://clang-retro.github.io/assets/brand/badges/built-with.svg)](https://clang-retro.github.io/)

softgfx is a clean-room implementation of the graphics, sound and input
APIs of old PC games. It has WinG, DirectDraw, Direct3D, DirectInput,
DirectSound, DirectMusic, DirectPlay, Glide 2.x, Direct2D, DirectWrite
and WIC. It operates on Linux and other UNIX systems, Mac OS X,
Windows 3.x and 32-bit DOS. Each API is a separate library, so a program
links only the APIs that it uses. Direct3D and Glide draw with
[softgl](https://github.com/clang-retro/softgl).

## Get started

- [Quick start](docs/quick-start.md)
- [Using the libraries](docs/using.md)

## Documentation

- [All documentation](docs/index.md)
- [Supported platforms](docs/platforms.md)
- [Tests](docs/tests.md)

## License

Apache License v2.0 with LLVM Exceptions. Refer to [LICENSE](LICENSE)
and [docs/license.md](docs/license.md).
