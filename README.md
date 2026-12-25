# Custom Buffers

An open-source native mod for Minecraft Bedrock on Android, made for [LeviLauncher](https://github.com/LiteLDev/LeviLaunchroid). It gives materials extra textures of the frame being drawn, and can render shadow maps.

## Changes in 1.2.1

- Sky reflections include all tagged layers. Each layer renders the camera view first and publishes all six faces with mipmaps before water samples them.
- Switching packs refreshes sampler assignments and discards stale sky captures when Minecraft replaces a sky program.
- [Multisample depth](docs/scenedepthbuffer.md#multisample-depth) uses the nearest covered sample on supported GLES targets, reducing gaps at terrain edges.

## Features

- `s_ScreenBuffer`: copy of the colour buffer drawn so far (half resolution when the game is not multisampled)
- `s_SceneDepthBuffer`: copy of the depth buffer drawn so far (raw depth in `.r`, 0 to 1)
- `s_ShadowMap`, `s_ShadowAll`, `s_ShadowColor`: shadow maps, including coloured shadows from glass and water
- `s_SkyCube` supplies the current Sky material on six mipmapped cube faces.
- `NearFar.xy` supplies the near and far camera distances in blocks.

## Requirements

- Android 9 or newer, 64-bit ARM (`arm64-v8a`)
- [LeviLauncher](https://github.com/LiteLDev/LeviLaunchroid)
- Minecraft Bedrock **26.52**

## Installation

1. Install LeviLauncher.
2. Import `CustomBuffers.levipack` in the launcher's mod manager and enable it.
3. Launch Minecraft through LeviLauncher.

## Switching shader packs

Apply the pack in Minecraft. The mod watches GLES program changes, including
links and binary loads on shared compiler threads. It checks active sampler
slots once per frame. If a reload event is missed, it repeats uniform
discovery on the next use after 8, 16 and 32 frames, then every 48–60 frames.
This continues even for shaders that initially exposed no custom uniforms.

Minecraft must load the materials. Editing files on disk alone does not
trigger a reload. If the new pack stops drawing tagged sky layers, the
previous cubemap expires after eight frames.

## Screen and depth buffers

See [ScreenBuffer effects](docs/screenbuffer.md) for refraction and [SceneDepthBuffer effects](docs/scenedepthbuffer.md) for depth-based tinting. Each buffer captures on its first use per frame. Use the original viewport coordinates for both, even when the color texture is half resolution.

```glsl
SAMPLER2D_AUTOREG(s_ScreenBuffer);
SAMPLER2D_AUTOREG(s_SceneDepthBuffer);

// Inside main, for a draw using the same viewport as the capture
highp vec2 uv = (gl_FragCoord.xy - u_viewRect.xy) / u_viewRect.zw;
vec3 screen = texture2D(s_ScreenBuffer, uv).rgb;
float depth = texture2D(s_SceneDepthBuffer, uv).r;
```

- Keep the depth sampler on **Point** filtering.
- Without the mod, the colour sampler is white and the depth sampler reads 1.0.
- When there is no copy for a draw (a world closing, a thumbnail render), the mod binds a 1x1 white texture. `textureSize(s_ScreenBuffer, 0).x < 8` tells a material to skip its effect.

### Camera depth with [NearFar](docs/nearfar.md)

Declare `uniform highp vec4 NearFar;` in a material with a live `u_proj` or `u_viewProj`. The mod derives positive distances from the GLES perspective depth endpoints once per program per frame, including reversed projections. It writes near to x and far to y and zeros zw during the draw. An unusable projection leaves the material default unchanged. The example uses [0.05, 512, 0, 0]. For conventional depth d in [0,1], linear depth is `NearFar.x * NearFar.y / mix(NearFar.y, NearFar.x, d)`. Use 1-d for reversed depth. The transparent terrain example uses this for shoreline foam.

## Shadows

The mod redraws the world from the sun into a depth map and gives it back to materials. The material decides what casts and what receives. A complete working pack is in [`example/shadow/`](example/shadow/), and [docs/shadows.md](docs/shadows.md) explains it step by step.

| Uniform / sampler | Declared by | Meaning |
| --- | --- | --- |
| `ShadowPass` (`vec4`) | opaque casters | `x = 1` while the mod redraws that program into the map |
| `ShadowTransparentPass` (`vec4`) | transparent casters (glass, water) | same, into the coloured all-casters map |
| `s_ShadowMap`, `s_ShadowAll`, `s_ShadowColor` | receivers | opaque depth, all-casters depth, colour of the nearest caster |
| `ShadowRes` (`vec4`) | casters | `x` = texels per side per cascade (256-4096, default 1024 if unset), `y` = depth bits (16 default, 24, 32 = float) |
| `ShadowCull` (`vec4`) | terrain casters | `x` = map radius in blocks (default 64), `y` = depth range (default 400), `z = 1` skips chunk draws outside the map |

- Every caster draw is issued into the shadow atlas; chunks outside the map volume are culled automatically.
- Receivers read the map finished in the **previous** frame, so use `LastCameraPosition` to line up with it.
- 2-Cascade Shadow Mapping (CSM) uses stabilized linear orthographic projection (Filament / MJP standard) with a 2-tile atlas:
  - Cascade 0 (near, 16 blocks radius): 32 texels/block at 1024 resolution for razor-sharp contact shadows.
  - Cascade 1 (far, 64 blocks radius): 8 texels/block covering the full 64-block view distance.
- Soft shadow edges use 4-tap PCF with smooth cascade blending and dynamic slope bias.
- The depth format fallback and polygon-offset bias are constants at the top of `src/GlHooks.cpp`.

## SkyCube

Use `s_SkyCube` to reflect the sky on water, even when the reflected direction is outside the camera view. The mod renders the Sky material into six RGBA8 faces and generates mipmaps on the first eligible sky draw and every eight frames thereafter. Every tagged layer contributes on refresh frames. Each camera draw runs first, then water can sample the completed layer and its mipmaps in the same frame.

| Uniform / sampler | Declared by | Meaning |
| --- | --- | --- |
| `SkyCubeResolution` (`vec4`) | Sky | `x` sets the side length of each face in pixels. Whole numbers from 8 to 1024 are supported. The default is 128. |
| `CB_SkyFace` (`vec4`) | Sky | During capture, `x` selects the face (+X, −X, +Y, −Y, +Z, −Z), `y` gives the actual size, and `zw` gives the viewport origin. |
| `s_SkyCube` (`samplerCube`) | Reflective materials | Samples the captured sky using a world-space direction. The example uses slot 9. |

Set the first value in [SkyCubeResolution.json](example/sky/Sky/uniforms/SkyCubeResolution.json) and rebuild only Sky. A Sky program with only `CB_SkyFace` uses the Windows default of 64 pixels. The first tagged program sets the size for all layers. Invalid sizes retain the last valid size.

In the receiving material, add [SkyCube.json](example/sky/RenderChunk/buffers/SkyCube.json) and sample the cube with a reflected direction. Here, `eye` points from the camera to the surface and `normal` is the unit surface normal.

```glsl
SAMPLERCUBE_HIGHP(s_SkyCube, s_SkyCube_REG);

// Inside the water branch
highp vec3 reflected = textureCube(s_SkyCube, reflect(eye, normal)).rgb;
```

Before the first successful capture, the material keeps its original cube binding. See the [sky and water examples](example/sky/README.md) and the [SkyCube guide](docs/skycube.md) for setup and troubleshooting.

## Build

Requires Android NDK r28c, Python 3, and xmake or CMake 3.22+.

```sh
# xmake
xmake f -y -p android -a arm64-v8a -m release --ndk=/path/to/android-ndk-r28c --ndk_sdkver=28
xmake -y

# CMake
cmake -S . -B build-cmake -DCMAKE_TOOLCHAIN_FILE=/path/to/android-ndk-r28c/build/cmake/android.toolchain.cmake -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-28 -DANDROID_STL=c++_shared -DCMAKE_BUILD_TYPE=Release
cmake --build build-cmake --parallel
```

Both produce `CustomBuffers.so` and `CustomBuffers.levipack`.

## Host tests

Run the renderer tests without an Android device from the repository root on Linux.

```sh
g++ -std=c++20 -pthread -O1 -Iinclude tests/fake_gl_test.cpp -o /tmp/fake_gl_test
/tmp/fake_gl_test
```
