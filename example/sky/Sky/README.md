# Sky material

This Android GLES example draws the visible sky and supplies a real-time cubemap to [RenderChunk](../RenderChunk/fragment.sc). To run the example, follow the [pack setup guide](../README.md#run-a-prebuilt-pack).

## Change the sky

Edit [skygradient.glsl](../utils/skygradient.glsl) to change the colors used by both the visible sky and its reflection. Recompile Sky and reload the resource pack. Check sunrise, midday, and sunset to see how the gradient responds to the time of day.

## Set the cubemap resolution

Open [SkyCubeResolution.json](uniforms/SkyCubeResolution.json). Set the first number in the default array to the desired width of one square face. For example, this setting produces six 256 × 256 faces.

```json
{
  "name": "SkyCubeResolution",
  "type": "vec4",
  "count": 1,
  "default": [256, 0, 0, 0]
}
```

The default is 128. Use a whole number from 8 through 1024. Rebuild only Sky after changing this value. Custom Buffers reads the size from the active Sky program on the next capture.

## How capture works

| Input | Purpose |
| --- | --- |
| [GameTimeOfDay](uniforms/GameTimeOfDay.json) | Drives the gradient through the time override in [material.json](material.json). |
| [SkyCubeResolution.x](uniforms/SkyCubeResolution.json) | Requests the face size in pixels. |
| [CB_SkyFace](uniforms/CB_SkyFace.json) | The mod supplies the face index in x, actual face size in y, and viewport origin in zw. |

The [vertex shader](vertex.sc) draws the sky quad. The [fragment shader](fragment.sc) chooses the camera ray or a cube direction. Face zero is valid, so check that the face size is positive before switching to cube rendering.

Keep both capture uniforms active. Sample `s_SkyCube` in [the water shader](../utils/skywater.glsl). The mod skips capture if the Sky program itself samples the cube.

## Check the result

Look across still water and change the time of day. Allow at least eight frames for the next refresh. If the reflection stays unchanged, check that the pack supplies both Sky and RenderChunk and that no higher-priority pack replaces either one.

See [SkyCube reflections](../../../docs/skycube.md) for the GLES face order and sampling example.
