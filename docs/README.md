# Custom Buffers for Android

Learn how to add refraction, depth-based water tint, sky reflections, shoreline foam, and shadows to Minecraft Bedrock materials with Custom Buffers.

## Get started

1. [Install Custom Buffers](../README.md#installation) in LeviLauncher.
2. Use a compatible GLES shader loader to load your resource pack. The native mod and the shader pack are separate installs.
3. Choose the [sky and water examples](../example/sky/README.md) or the [shadow example](../example/shadow/README.md). The examples use Android OpenGL ES and the Bedrock shader includes.

## Customize water

| To create this effect | Follow this guide | Edit these materials |
| --- | --- | --- |
| Distort the view through shallow water | [ScreenBuffer effects](screenbuffer.md) | RenderChunk |
| Tint water according to the distance behind the surface | [SceneDepthBuffer effects](scenedepthbuffer.md) | RenderChunk |
| Reflect the sky on water, including directions outside the camera view | [SkyCube reflections](skycube.md) | Sky and RenderChunk |
| Fade foam as water gets deeper | [Camera depth with NearFar](nearfar.md) | RenderChunk |

## Customize lighting

[Shadows](shadows.md) explains how to cast and receive terrain, entity, and transparent shadows.

## Reference

| Name | Type | Purpose |
| --- | --- | --- |
| [s_ScreenBuffer](screenbuffer.md#sampler-reference) | `sampler2D` | Samples scene color captured before the first use. |
| [s_SceneDepthBuffer](scenedepthbuffer.md#sampler-reference) | `sampler2D` | Reads raw scene depth from the red channel. |
| [SkyCubeResolution](skycube.md#set-the-face-resolution) | `vec4` | Sets the size of each sky face in pixels. |
| [CB_SkyFace](skycube.md#render-the-six-faces) | `vec4` | Identifies the face being drawn. |
| [s_SkyCube](skycube.md#sample-the-sky-in-water) | `samplerCube` | Samples the captured sky in a world-space direction. |
| [NearFar](nearfar.md#uniform-reference) | `vec4` | Supplies the near and far camera distances in blocks. |
