# RIFEMV

This fork exports RIFE optical flow as MVTools-compatible motion vectors. Interpolation is not part of this branch.

See [RIFEMV usage](RIFE/docs/readme.md), [GPU export modes](RIFE/docs/gpu-modes.md), and [SAD computation](RIFE/docs/sad_computation.md).

## Compilation

Requires `Vulkan SDK`.

```
git submodule update --init --recursive --depth 1
meson setup build
ninja -C build
build_rmv.bat
```

On Windows, `build_rmv.bat` stages the result as `build\rifemv.dll`. Install that file into the target VapourSynth plugin directory explicitly.
