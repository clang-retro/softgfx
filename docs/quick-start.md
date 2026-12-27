# Quick start

softgfx needs [softgl](https://github.com/clang-retro/softgl) for
Direct3D and Glide. Put softgl next to softgfx and build it first. Then
build softgfx, run the tests, build the examples and run one:

```sh
git clone https://github.com/clang-retro/softgl ../softgl
make -C ../softgl NURBS=0
make check
make examples
build/examples/d3dcube
```

Refer to [Building](building.md) for the libraries and the settings.
