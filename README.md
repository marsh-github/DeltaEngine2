![DeltaEngine2](https://raw.githubusercontent.com/marsh-github/DeltaEngine2/refs/heads/master/deltaengine2.png)

# DeltaEngine2
![mit](https://img.shields.io/badge/MIT-green) ![cpp](https://img.shields.io/badge/C%2B%2B-00599C?logo=c%2B%2B&logoColor=white)

---

DeltaEngine2 is a game engine written in C++, and the modern successor to [DeltaEngine](https://github.com/marsh-github/DeltaEngine).
It utilizes multiple modern libraries and APIs to provide a high-performance, immersive experience on Windows. It is designed to be modular, allowing developers to easily extend its functionality.

# Stack
DeltaEngine2 uses a modern software stack to provide a high-performance, immersive experience on Windows. Here's what was used:

| Component                     | Purpose                 |
|-------------------------------|-------------------------|
| Win32 API                     | Windowing/Input         |
| DX11, DXGI, DXC, SPIRV-Cross  | Graphics                |
| DirectXMath                   | High-Speed Math Library |
| XAudio2                       | Audio                   |

# Features

- Graphics Engine
- Physics Engine
- Cross-platform Blinn-Phong 3D Shader Program
- Cross-platform Unlit SDF + MSDF 2D Shader Program (for UI)

# Future

I'd like to improve cross-platform compatability by introducing this software stack:

| OS      | Windowing/Input | Graphics (Main / Backup)      | High-Speed Math           | Audio     |
|---------|-----------------|-------------------------------|---------------------------|-----------|
| Windows | Win32 API       | DirectX 11 or Vulkan / OpenGL | DirectXMath               | XAudio2   |
| macOS   | Cocoa           | Metal / OpenGL                | DirectXMath (Header-only) | CoreAudio |
| iOS     | UIKit           | Metal / OpenGL                | DirectXMath (Header-only) | CoreAudio |
| Linux   | Wayland + X11   | Vulkan / OpenGL               | DirectXMath (Header-only) | PipeWire  |
| Android | Android NDK     | Vulkan / OpenGL               | DirectXMath (Header-only) | AAudio    |

This will likely be changed in the future as I'm still working things out.