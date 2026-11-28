# VoxelFox Game Engine

<p align="center">
  <a href="https://github.com/Lipaanek/VoxelFox/releases">
    <img width=100% alt="VoxelFox Banner" src="https://github.com/user-attachments/assets/950bd84a-a679-4879-8f1a-a31513f6bef9" />
  </a>
</p>

## Open-Source 3D Voxel Game Engine

**VoxelFox** is an open-source 3D voxel game engine built with **C++** and **OpenGL**.

It provides a collection of unified systems and tools for game development, allowing developers to focus on building their games instead of reinventing core engine functionality.

VoxelFox also includes a **voxelizer** tool that makes it easy to convert 3D models into voxel representations while preserving their original colors and shape.

## Open Source & Free to Use

VoxelFox is open source and developed by [Lipaanek](https://github.com/Lipaanek). The project is released under the [MIT License](https://github.com/Lipaanek/VoxelFox/blob/main/LICENSE).

There are **no royalties, licensing fees, or strings attached**. You are free to use VoxelFox in your own projects, including commercial games.

The project is also open to community contributions. Whether you're interested in improving the engine, adding new features, or fixing bugs, contributions help shape VoxelFox and its future.

If you use VoxelFox in your game, **a credit is always appreciated**. Feel free to mention VoxelFox in your game's credits, description, or other project information.

## How to Download VoxelFox

To build VoxelFox from source and also execute it, run the following command from the project root:
```bash
make run
```
The executable starts in editor mode by default. Pass `--playback` to run the
scene without the editor dockspace and with runtime UI locked in place:
```bash
build/voxelfox.exe --playback
```
`--export` uses the same locked runtime UI mode; it does not itself package or
export a game.

On Windows, the engine executable statically links the MinGW runtime libraries.
GLFW is still a DLL, so a standalone build needs `glfw3.dll` beside the
executable and the `assets/` folder available from the working directory.

To build and run tests, run the following command from the project root:
```bash
make test
```

For additional build information and downloadable releases, visit the [Releases](https://github.com/Lipaanek/VoxelFox/releases) page.

> [!NOTE]
> A precompiled `.exe` is currently available in the latest release.

![GitHub tag](https://img.shields.io/github/v/tag/Lipaanek/VoxelFox)

<img width="100%" alt="Current state of the game engine." src="https://github.com/user-attachments/assets/f6f6987a-00de-466c-b09d-1ef0f525f947" />
