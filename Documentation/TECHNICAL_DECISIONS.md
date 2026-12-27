# Technical decisions

- C++20 is the core language.
- CMake is the build system.
- Keep engine logic platform-independent.
- Android graphics will use EGL and OpenGL ES after capability checks.
- Windows 7 support must be tested against actual compiler, SDK and GPU driver versions.
- Do not assume DirectX 11 support implies OpenGL 3.3 or Vulkan support.
- Vulkan remains optional.
- Avoid unsupported APIs on the minimum target.
- No neural networks or generative AI are used in engine runtime.
