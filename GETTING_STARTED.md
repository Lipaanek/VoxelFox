# Getting Started

## Download a release

Download a precompiled build from the [VoxelFox Releases](https://github.com/Lipaanek/VoxelFox/releases) page.
On Windows, keep `glfw3.dll` beside the executable and make sure the `assets/`
folder is available from the working directory.

## Build from source

The current Makefile targets Windows with the MinGW-w64 cross-compiler and
requires GNU Make. From the repository root, build and run the editor with:

```bash
make run
```

Build and run the tests with:

```bash
make test
```

## Create a project and Playtest

The editor opens the project hub. Create a project or open an existing
`.vfp` project file. Once a project is active, choose **File > Playtest**.
VoxelFox saves the project and starts a separate playback process, leaving the
editor open.

The playback window uses the project's name as its title and reads its display
mode, windowed resolution, V-Sync, MSAA, and screen clear color before creating
the window. Projects that do not contain a Display Mode setting default to
Maximized. The current runtime still loads the demo scene; project scene
persistence is not implemented yet.

You can also start playback directly from a terminal:

```bash
build/voxelfox.exe --playback --project "path/to/project.vfp"
```

Starting `--playback` without `--project` continues to run the demo scene with
default window settings. `--export` currently runs the same runtime mode; it
does not package or export a game.
