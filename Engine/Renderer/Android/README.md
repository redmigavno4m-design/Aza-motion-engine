# Android EGL backend - v0.3.0

The GPU probe attempts to create an EGL ES3 Pbuffer context
from the current Android process.

It reports:
- EGL version
- GL vendor
- GL renderer
- OpenGL ES version
- GLSL version
- Vertex and fragment shader compilation

A Pbuffer is an offscreen surface. It does not display a window.
On-screen rendering requires an Android Surface supplied by an app.
