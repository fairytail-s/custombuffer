# ScreenBuffer effects

Use `s_ScreenBuffer` to sample the color behind a transparent surface. For example, you can shift the view of a submerged block to make it look like ripples are passing over it.

In this guide, you'll add a color sampler to the [RenderChunk material](../example/shadow/RenderChunk/fragment.sc), check that the image lines up with the world, and add a small refraction effect.

## Sampler reference

| Property | Value |
| --- | --- |
| Material buffer | `ScreenBuffer` |
| Shader sampler | `s_ScreenBuffer` (`sampler2D`) |
| Color channels | `.rgb` |
| Example slot | 3 |
| Filtering and wrapping | Bilinear, clamp to edge |
| Capture size | Half the viewport width and height, rounded up, without multisampling. Full viewport size with multisampling. |
| Fallback | 1 × 1 white texture |

Custom Buffers copies the current viewport just before the first draw that uses this sampler each frame. Later draws reuse that copy. Objects drawn after the capture won't appear in it.

> [!TIP]
> Keep the sampler in the transparent pass. If an earlier pass samples it first, the copy may be missing terrain you expected to see through the water.

## Add the color buffer

1. Create `RenderChunk/buffers/ScreenBuffer.json` in your shader source. The following definition uses slot 3. If another texture uses that slot, set both slot numbers to the same free value.

```json
{
  "name": "ScreenBuffer",
  "register_slot": 3,
  "binding_slot": 3,
  "type": "texture2D",
  "precision": "highp",
  "access": "undefined",
  "texture_format": "",
  "default_texture": "white",
  "unordered_access": false,
  "slot_count": 1,
  "texture_path": "",
  "unknown": 0,
  "sampler_state": {
    "filter": "Bilinear",
    "wrapping": "Clamp"
  },
  "custom_type_info": {}
}
```

2. In `RenderChunk/fragment.sc`, declare the sampler after the Bedrock shader include and before `main`.

```glsl
#ifdef TRANSPARENT
  SAMPLER2D_HIGHP(s_ScreenBuffer, s_ScreenBuffer_REG);
#endif
```

## Match the captured image to the viewport

The fragment position is measured in viewport pixels. The captured texture may have fewer pixels. Convert the position to normalized coordinates using the viewport origin and size from `u_viewRect`.

```glsl
highp vec2 uv = (gl_FragCoord.xy - u_viewRect.xy) / u_viewRect.zw;
```

For a 1920 × 1080 viewport starting at the origin, the center maps to `(0.5, 0.5)` even when the color copy is 960 × 540. Dividing the fragment position by that smaller texture size would sample the corner instead.

> [!NOTE]
> These examples assume the draw uses the same viewport as the capture. For a pass with a different viewport, supply the original capture rectangle. On GLES, a direct lookup using `gl_FragCoord` already follows the framebuffer's vertical orientation.

## Add refraction to water

Place the following code in the transparent water branch after calculating `diffuse` and before applying fog. The example moves the sample horizontally by up to two viewport pixels. It keeps the material's original alpha.

```glsl
if (textureSize(s_ScreenBuffer, 0).x > 1) {
    highp vec2 uv = (gl_FragCoord.xy - u_viewRect.xy) / u_viewRect.zw;
    highp float shift = 2.0 * sin(uv.y * 80.0);
    uv.x += shift / u_viewRect.z;
    highp vec3 behind = texture2D(s_ScreenBuffer, clamp(uv, 0.0, 1.0)).rgb;
    diffuse.rgb = mix(diffuse.rgb, behind, 0.35);
}
```

The size check skips the effect when the mod supplies its fallback texture. To sample scene depth at the original water pixel, keep a copy of the unshifted coordinates for [SceneDepthBuffer](scenedepthbuffer.md).

## Check the result

1. Set the shift amplitude to `0.0` and the mix weight to `1.0`. Rebuild RenderChunk and reload the pack.
2. Look through shallow water at a straight block edge. The edge should stay aligned across the surface. Slight softness is expected with a half-resolution copy.
3. Restore the amplitude to `2.0` and the weight to `0.35`. The edge should now bend slightly. If one side stretches across the water, check that the UV calculation uses the viewport size.

## Related content

- [SceneDepthBuffer effects](scenedepthbuffer.md)
- [SkyCube reflections](skycube.md)
- [Custom Buffers for Android](README.md)
