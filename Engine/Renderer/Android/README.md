# AZA MOTION Android Renderer

Backend: EGL + OpenGL ES 3.x

Responsibilities:
- EGL display and context management
- OpenGL ES capability detection
- GPU vendor and renderer detection
- Shader compilation and diagnostics
- Framebuffer management
- Resource lifecycle

Important:
Headers being installed does not prove that an EGL display
or GLES context can be created from the current Termux session.

A native Android window integration is required for actual
on-screen rendering.
