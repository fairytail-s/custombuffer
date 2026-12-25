# Sky and water examples

Use these Android GLES materials with Custom Buffers 1.2.0 and a compatible shader loader. The examples work independently of the shadow example.

## Run a prebuilt pack

1. Enable `CustomBuffers.levipack` in LeviLauncher and restart Minecraft.
2. Extract `SkyExamples.zip`. Import `4-Combined-Water.mcpack` for all four effects, or choose a single effect from the table below.
3. Activate one example pack at a time. Disable any other pack that replaces Sky or RenderChunk.
4. Load a world with clear water and a shallow shore. Look across the water for reflections, then look down at submerged block edges to check refraction and foam.

Reflection modes flip the camera-to-water direction across a horizontal plane and project it through the camera. The mirror follows the horizon as you look up and down. The shader uses the original surface alpha to identify water at any rendered distance. It samples the sky cubemap when the reflected direction leaves the screen or the scene copy is unavailable. A single image lookup can still misalign nearby objects with their shoreline.

## Edit an example

For the capture side, start with the [Sky material README](Sky/README.md). For the water effects, use the switch below.

Set `WATER_EXAMPLE` in [utils/skywater.glsl](utils/skywater.glsl) to one of the values below and rebuild RenderChunk. The default is 4.

| Value | Example | What to look for |
| --- | --- | --- |
| 1 | Flipped reflection | Look across still water at a tree or building. Its mirrored image strengthens at shallow angles. |
| 2 | Screen refraction | Look through water at straight block edges. The color lookup shifts by up to two viewport pixels. |
| 3 | Depth tint and foam | Stand next to submerged steps. The water darkens with depth and a narrow band of foam marks the shore. |
| 4 | Combined | Watch the stepped ripples bend the reflection while foam stays along the shore. |

## Build the materials

1. Use this folder as an include root alongside the Bedrock shader headers. Merge [Sky](Sky/material.json) and [RenderChunk](RenderChunk/material.json) with the matching Android base materials in your shader project.
2. Compile both materials for ESSL 3.10. Place the resulting `Sky.material.bin` and `RenderChunk.material.bin` in your resource pack's `renderer/materials` folder.
3. Enable the native mod and the resource pack, then reload the game. Keep other packs that replace Sky or RenderChunk disabled while testing.

## Customize the effects

[watersurface.glsl](utils/watersurface.glsl) animates the water normals on a 16×16 grid per block. Foam uses the original depth sample before refraction. It appears only where the scene lies less than 0.35 blocks behind the surface in view space. Adjust `SCENE_DEPTH_FOAM_SPEED` for the animation or remove `#define SCENE_DEPTH_FOAM` to keep just the ripples.

- **Sky capture.** [Sky/vertex.sc](Sky/vertex.sc) and [Sky/fragment.sc](Sky/fragment.sc) draw the camera view and the six faces. Set the first value in [SkyCubeResolution.json](Sky/uniforms/SkyCubeResolution.json) to 8–1024 pixels per side, then rebuild Sky. The default is 128. Edit [skygradient.glsl](utils/skygradient.glsl) to change the sky colors.
- **Water.** [RenderChunk/fragment.sc](RenderChunk/fragment.sc) treats upward-facing translucent surfaces as water. Other transparent blocks with similar geometry and alpha can also receive the effect.
- **Sampling.** [ScreenBuffer](RenderChunk/buffers/ScreenBuffer.json) uses slot 3, [SceneDepthBuffer](RenderChunk/buffers/SceneDepthBuffer.json) uses slot 4, and [SkyCube](RenderChunk/buffers/SkyCube.json) uses slot 9. The depth lookup stays at the original pixel when the color shifts.
- **Depth.** [NearFar.xy](RenderChunk/uniforms/NearFar.json) supplies the camera clipping distances in blocks. The depth example assumes conventional GLES depth. For reversed depth, pass `1.0 - d` and `1.0 - gl_FragCoord.z` to `linearDepth`.

For more detail, see the [creator guides](../../docs/README.md).
