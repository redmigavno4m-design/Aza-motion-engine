# AZA MOTION ENGINE

A clean-code C++20 real-time environment engine.

**Goal:** develop our own rendering and simulation technology for terrain,
water, atmosphere, weather and vegetation. No neural networks, generative AI,
Unity or Unreal Engine.

## Development approach

- Shared C++20 engine core.
- Platform-specific backends.
- Android development from Termux.
- Windows desktop backend planned.
- Runtime capability detection and scalable graphics quality.

## Current status: v0.1.0 foundation

This first milestone contains only a small portable C++ core and vector math.
It is not yet a 3D renderer. Graphics APIs, Android NativeActivity integration,
terrain rendering, water and atmospheric effects are future milestones.

## Build core in Termux

    pkg install clang cmake make
    cmake -S . -B build
    cmake --build build

## Roadmap

See `Documentation/ROADMAP.md`.
