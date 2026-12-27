# SceneDepthBuffer effects

Use `s_SceneDepthBuffer` to find the depth of the surface behind a water pixel. You can use that information to fade from a shallow-water tint near the shore to a deeper color farther from land.

This guide uses the transparent pass in [RenderChunk](../example/shadow/RenderChunk/fragment.sc). You'll first visualize the captured depth, then convert it into a distance for tinting water.

## Multisample depth

With forward depth, the nearest covered surface has the smallest depth value.
The GLES 3.1 resolve shader takes the minimum across samples of a multisample
depth texture. On GLES 3.2 it can also copy a compatible renderbuffer into
multisample texture storage first. The default framebuffer and unsupported
copies use the driver's depth blit, which can select a different sample at
silhouettes. Check for the 1 x 1 fallback before using the result.

## Sampler reference

| Property | Value |
| --- | --- |
| Material buffer | `SceneDepthBuffer` |
| Shader sampler | `s_SceneDepthBuffer` (`sampler2D`) |
| Depth channel | `.r`, from 0 to 1 |
| Example slot | 4 |
| Filtering and wrapping | Point, clamp to edge |
| Capture size | Full viewport size |
| Fallback | 1 × 1 white texture whose red channel reads 1.0 |

The mod copies the depth buffer before the first draw that samples it each frame. The copy includes surfaces that have written depth up to that point. A transparent surface can be visible in the color copy without writing depth.

> [!IMPORTANT]
> A raw value of 1.0 can be a valid depth sample. Check the texture dimensions to identify the fallback. Keep point filtering enabled so a sample at a block edge doesn't average the depths of two different surfaces.

## Add the depth buffer

1. Copy [SceneDepthBuffer.json](../example/shadow/RenderChunk/buffers/SceneDepthBuffer.json) into your material's `buffers` folder. The example already includes it. If slot 4 is occupied, change `register_slot` and `binding_slot` together.
2. Declare the sampler once in the fragment shader. Keep the declaration and its uses inside the transparent pass.

```glsl
#ifdef TRANSPARENT
  SAMPLER2D_HIGHP(s_SceneDepthBuffer, s_SceneDepthBuffer_REG);
#endif
```

## Visualize the depth texture

Temporarily insert this code in the water branch of `main`, after any shadow-caster return. Magenta indicates the fallback texture. The grayscale view assumes conventional depth and expands the small differences near 1.0.

```glsl
if (textureSize(s_SceneDepthBuffer, 0).x <= 1) {
    gl_FragColor = vec4(1.0, 0.0, 1.0, 1.0);
    return;
}
highp vec2 uv = (gl_FragCoord.xy - u_viewRect.xy) / u_viewRect.zw;
highp float d = texture2D(s_SceneDepthBuffer, uv).r;
highp float shade = clamp((1.0 - d) * 100.0, 0.0, 1.0);
gl_FragColor = vec4(vec3_splat(shade), 1.0);
return;
```

Look at a sloped shoreline. Nearby blocks should appear brighter than distant blocks. Remove the diagnostic code before adding the tint.

## Tint water by depth

Raw perspective depth is nonlinear. Subtracting two raw samples gives different results for the same separation at different distances. Add [NearFar.json](../example/shadow/RenderChunk/uniforms/NearFar.json) and the [linearDepth helper](nearfar.md#convert-depth-to-blocks) to convert each sample to blocks first. Declare `uniform highp vec4 NearFar;` above the helper if your material doesn't already declare it.

Place this code in the water branch before fog. It keeps the original color near shore and gradually adds a blue tint over four blocks of separation along the camera's forward axis.

```glsl
if (textureSize(s_SceneDepthBuffer, 0).x > 1) {
    highp vec2 uv = (gl_FragCoord.xy - u_viewRect.xy) / u_viewRect.zw;
    highp float d = texture2D(s_SceneDepthBuffer, uv).r;
    highp float gap = max(linearDepth(d) - linearDepth(gl_FragCoord.z), 0.0);
    float amount = smoothstep(0.0, 4.0, gap);
    diffuse.rgb = mix(diffuse.rgb, vec3(0.02, 0.18, 0.30), 0.6 * amount);
}
```

> [!NOTE]
> For reversed depth, use `d` for the grayscale preview and pass `1.0 - d` and `1.0 - gl_FragCoord.z` to the conversion helper. The gap measures view-space separation, so it can change as you tilt the camera.

## Check the result

Stand at the edge of a pool with steps leading down. The deeper steps should show more tint. Change `4.0` to `2.0` to reach the maximum tint sooner.

If the color and depth edges don't line up, sample both with the same unshifted viewport UV first. [ScreenBuffer](screenbuffer.md#match-the-captured-image-to-the-viewport) can be half resolution. Each buffer also captures on its own first use, so check whether an earlier pass requested just one of them.

## Related content

- [Create shoreline foam with NearFar](nearfar.md#create-shoreline-foam)
- [ScreenBuffer effects](screenbuffer.md)
- [Custom Buffers for Android](README.md)
