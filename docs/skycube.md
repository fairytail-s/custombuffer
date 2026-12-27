# SkyCube reflections

Water can reflect a sunset even when the sun is behind the camera. To create this effect, render the sky in six directions with the Sky material. Then sample the resulting cubemap from the water surface in RenderChunk.

This guide uses the [Android example pack](../example/shadow/README.md). Start with its [Sky vertex shader](../example/shadow/Sky/vertex.sc) and [Sky fragment shader](../example/shadow/Sky/fragment.sc).

> [!NOTE]
> The cubemap contains what the Sky shader draws. Trees, terrain, buildings, and clouds rendered in separate passes are absent. For objects already visible on screen, see [screen and depth buffers](../README.md#screen-and-depth-buffers).

## Set the face resolution

1. Open [Sky/uniforms/SkyCubeResolution.json](../example/shadow/Sky/uniforms/SkyCubeResolution.json).
2. Change the first number in `default`. The following example creates six 256 × 256 faces.
3. Recompile Sky and reload the resource pack. Changing the resolution requires no changes to RenderChunk or the native mod.

```json
{
  "name": "SkyCubeResolution",
  "type": "vec4",
  "count": 1,
  "default": [256, 0, 0, 0]
}
```

| Component | Accepted value | Default |
| --- | --- | --- |
| `SkyCubeResolution.x` | Whole number from 8 through 1024, in pixels per side | 128 |
| `SkyCubeResolution.yzw` | Reserved | 0, 0, 0 |

The mod reads the value from the active Sky program at capture time. An invalid size keeps the last valid size. Before the first capture, the fallback is 128.

> [!TIP]
> Start with 128 on mobile. Doubling the side length to 256 quadruples the number of pixels rendered during each capture. Increase it when fine sky details look blurry.

## Render the six faces

The mod replays the Sky draw for all six faces, generates mipmaps, and restores the original draw state. It captures on the first eligible Sky draw and refreshes on the next eligible draw after at least eight frames.

Keep [CB_SkyFace](../example/shadow/Sky/uniforms/CB_SkyFace.json) active in each contributing program. The visible draw keeps Minecraft’s original uniforms. Use a zero face size or negative face index for the camera. Only the offscreen draws change `CB_SkyFace`, and the mod restores all four components after capture. The first layer determines the size for the frame. Programs without `SkyCubeResolution` can lead a capture at 64 pixels per side. The Android example requests 128.

Only the first layer clears the faces. Subsequent layers start from the previous complete image and use their own blending. After each six-face pass the mod generates mipmaps and swaps the finished cube into the sampling slot. A failed update leaves the previous complete image available.

`SkyCubeResolution` must be active to override the default. A compiler can remove a uniform that never affects the output. The example vertex shader uses the requested side length to scale the cube quad's clip coordinates while preserving its screen coverage.

| Component | Value during capture |
| --- | --- |
| `CB_SkyFace.x` | Face index from 0 to 5, in order +X, −X, +Y, −Y, +Z, −Z |
| `CB_SkyFace.y` | Actual face size in pixels |
| `CB_SkyFace.zw` | Original viewport origin in pixels |

In the example, the normal camera pass has a zero face size. Check the size as well as the index because face 0 is a valid capture. The following excerpt uses the example's `cubeDirection` helper, which handles the GLES face orientation.

```glsl
bool cubePass = CB_SkyFace.x >= 0.0 && CB_SkyFace.y > 0.5;
vec3 ray = cubePass ? cubeDirection(v_faceUV, CB_SkyFace.x) : v_worldPos;
gl_FragColor = vec4(skyGradient(normalize(ray), GameTimeOfDay.x), 1.0);
```

### Give reflections their own sky color

You can write the cubemap color directly to `gl_FragColor` inside `SKY_CUBE_PASS` and then use `return;` to skip the rest of `main()`. This example uses a simple gradient for reflections and keeps the time-of-day sky for the camera.

```glsl
void main() {
    if (SKY_CUBE_PASS) {
        vec3 dir = normalize(cubeDirection(v_faceUV, CB_SkyFace.x));
        vec3 color = mix(vec3(0.8, 0.9, 1.0), vec3(0.2, 0.4, 0.8), max(dir.y, 0.0));
        gl_FragColor = vec4(color, 1.0);
        return;
    }
    gl_FragColor = vec4(skyGradient(normalize(v_worldPos), GameTimeOfDay.x), 1.0);
}
```

> [!IMPORTANT]
> Keep `s_SkyCube` out of the Sky program. The mod skips capture for a program that samples the same cube it would render into.

## Sample the sky in water

1. Add [SkyCube.json](../example/shadow/RenderChunk/buffers/SkyCube.json) to the receiving material's `buffers` folder. The example uses a `textureCube` with register and binding slot 9. If that slot is occupied, set both values to the same free slot.
2. Declare the sampler in the transparent pass of [RenderChunk/fragment.sc](../example/shadow/RenderChunk/fragment.sc).

```glsl
#ifdef TRANSPARENT
  SAMPLERCUBE_HIGHP(s_SkyCube, s_SkyCube_REG);
#endif
```

3. Inside the water branch, reflect the direction from the camera to the surface around the surface normal. Use the same world-space axes for both vectors. The example provides `v_rel` and `faceNormal`.

```glsl
highp vec3 eye = normalize(v_rel);
highp vec3 normal = faceNormal(v_rel);
highp vec4 sky = textureCube(s_SkyCube, reflect(eye, normal));
float facing = clamp(dot(-eye, normal), 0.0, 1.0);
float fresnel = 0.04 + 0.96 * pow(1.0 - facing, 5.0);
diffuse.rgb = mix(diffuse.rgb, sky.rgb, sky.a * fresnel);
```

## Check the result

Stand beside still water at sunset. Look across the surface, then look straight down. The reflection should be stronger at a shallow viewing angle. Change the time of day and allow at least eight frames for the next capture.

If the water shows a flat fallback color, verify that the Sky and RenderChunk materials are both loaded. Before the first successful capture, the mod leaves the receiving material's original cube binding in place.

## Related content

- [ScreenBuffer effects](screenbuffer.md)
- [SceneDepthBuffer effects](scenedepthbuffer.md)
- [Camera depth with NearFar](nearfar.md)
- [Custom Buffers for Android](README.md)
