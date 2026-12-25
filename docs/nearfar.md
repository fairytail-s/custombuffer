# Camera depth with NearFar

You can use the distance between a water surface and the terrain behind it to place foam along a shoreline. The depth texture stores a nonlinear value. The `NearFar` uniform gives you the camera distances you need to convert that value into blocks.

This guide uses the transparent pass in [RenderChunk/fragment.sc](../example/shadow/RenderChunk/fragment.sc).

## Uniform reference

| Component | Meaning | Example fallback |
| --- | --- | --- |
| `NearFar.x` | Distance to the near clipping plane, in blocks | 0.05 |
| `NearFar.y` | Distance to the far clipping plane, in blocks | 512 |
| `NearFar.zw` | Reserved. The mod writes zeros when it supplies a valid pair. | 0, 0 |

The far plane describes the camera projection. Fog and the loaded terrain can end closer to the camera.

## Add the uniform to your material

1. Add [NearFar.json](../example/shadow/RenderChunk/uniforms/NearFar.json) to your material's `uniforms` folder.

```json
{
  "name": "NearFar",
  "type": "vec4",
  "count": 1,
  "default": [0.05, 512.0, 0.0, 0.0]
}
```

2. For shoreline foam, add [SceneDepthBuffer.json](../example/shadow/RenderChunk/buffers/SceneDepthBuffer.json) to the material's `buffers` folder. Use point filtering to keep foreground and background depths separate at edges.
3. Declare both inputs in the fragment shader and use them in the transparent pass.

```glsl
#ifdef TRANSPARENT
  uniform highp vec4 NearFar;
  SAMPLER2D_HIGHP(s_SceneDepthBuffer, s_SceneDepthBuffer_REG);
#endif
```

The mod checks the linked program for `u_proj`, then tries `u_viewProj` if the first uniform is absent. It calculates the two distances once per program per frame, supplies them during the draw, and restores the previous uniform afterward. If the projection is missing or unusable, the material keeps its own values.

> [!NOTE]
> Editing the JSON changes the fallback values. It does not change the camera's clipping planes. Make sure the program uses a perspective matrix and that the compiler keeps both the matrix and `NearFar` active.

## Convert depth to blocks

Place this helper above `main`, after the uniform declaration. For conventional perspective depth, 0 maps to the near plane and 1 maps to the far plane.

```glsl
#ifdef TRANSPARENT
highp float linearDepth(highp float d) {
    return NearFar.x * NearFar.y / mix(NearFar.y, NearFar.x, d);
}
#endif
```

The result measures distance along the camera's forward axis. Use high precision for the calculation, especially near the far plane.

> [!IMPORTANT]
> For reversed depth, pass `1.0 - d` to the helper for **both** the scene sample and the water fragment. The mod keeps the smaller distance in `NearFar.x` in either case.

## Create shoreline foam

Inside the transparent water branch, sample the scene depth at the water pixel. Convert both depths before subtracting them. This example fades the foam over the first 0.35 blocks of view-space separation.

```glsl
highp vec2 uv = gl_FragCoord.xy / vec2(textureSize(s_SceneDepthBuffer, 0));
highp float scene = linearDepth(texture2D(s_SceneDepthBuffer, uv).r);
highp float water = linearDepth(gl_FragCoord.z);
highp float gap = scene - water;
float foam = gap >= 0.0 ? 1.0 - smoothstep(0.0, 0.35, gap) : 0.0;
diffuse.rgb = mix(diffuse.rgb, vec3_splat(0.95), 0.45 * foam);
```

This example assumes the viewport starts at the origin and matches the depth texture dimensions. A negative gap means the sampled surface is closer to the camera than the water, so the example skips foam there.

## Check the result

Find a shallow shore beside deeper water. The foam should be strongest where water meets land and fade as the gap increases. Increase `0.35` to widen the band or decrease it to narrow the band. If foam covers the entire surface, check the depth convention and verify that the sampler points to the scene depth texture.

## Related content

- [ScreenBuffer effects](screenbuffer.md)
- [SceneDepthBuffer effects](scenedepthbuffer.md)
- [SkyCube reflections](skycube.md)
- [Custom Buffers for Android](README.md)
