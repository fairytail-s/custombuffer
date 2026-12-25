#ifndef SKY_WATER_GLSL
#define SKY_WATER_GLSL

// 1 flipped scene reflection, 2 refraction, 3 depth tint and foam, 4 combined
#ifndef WATER_EXAMPLE
#define WATER_EXAMPLE 4
#endif

#if WATER_EXAMPLE == 1 || WATER_EXAMPLE == 4
SAMPLERCUBE_HIGHP(s_SkyCube, s_SkyCube_REG);
#endif
#if WATER_EXAMPLE != 3
SAMPLER2D_HIGHP(s_ScreenBuffer, s_ScreenBuffer_REG);
#endif
#if WATER_EXAMPLE == 3 || WATER_EXAMPLE == 4
SAMPLER2D_HIGHP(s_SceneDepthBuffer, s_SceneDepthBuffer_REG);
uniform highp vec4 NearFar;

highp float linearDepth(highp float d) {
    return NearFar.x * NearFar.y / mix(NearFar.y, NearFar.x, d);
}
#endif

highp vec4 shadeWater(highp vec4 diffuse, highp vec3 eye, highp vec3 normal, vec3 light) {
    highp vec3 color = diffuse.rgb;
    highp float gap = -1.0;
    highp vec2 uv = (gl_FragCoord.xy - u_viewRect.xy) / u_viewRect.zw;
#if WATER_EXAMPLE == 2 || WATER_EXAMPLE == 4
    // The screen copy can be half size. Apply the offset in viewport pixels.
    if (textureSize(s_ScreenBuffer, 0).x > 1) {
        highp vec2 shift = mul(u_view, vec4(normal.x, 0.0, normal.z, 0.0)).xy * 140.0;
        highp vec2 sampleUV = uv + shift / u_viewRect.zw;
        color = mix(color, texture2D(s_ScreenBuffer, clamp(sampleUV, 0.0, 1.0)).rgb, 0.35);
    }
#endif
#if WATER_EXAMPLE == 3 || WATER_EXAMPLE == 4
    // Keep the depth lookup at the unshifted surface pixel.
    if (textureSize(s_SceneDepthBuffer, 0).x > 7 && NearFar.x > 0.0 && NearFar.y > NearFar.x) {
        ivec2 size = textureSize(s_SceneDepthBuffer, 0);
        ivec2 pixel = clamp(ivec2(uv * vec2(size)), ivec2(0), size - ivec2(1));
        highp float d = texelFetch(s_SceneDepthBuffer, pixel, 0).r;
        if (d < 1.0) gap = linearDepth(d) - linearDepth(gl_FragCoord.z);
        float tint = smoothstep(0.0, 4.0, gap);
        color = mix(color, vec3(0.02, 0.18, 0.30), 0.6 * tint);
    }
#endif
#if WATER_EXAMPLE == 1 || WATER_EXAMPLE == 4
    highp vec4 reflection;
    highp vec3 reflected = reflect(eye, normal);
    highp vec4 clip = mul(u_viewProj, vec4(reflected, 0.0));
    highp float w = clip.w;
    if (w > 0.0 && all(lessThanEqual(abs(clip.xy), vec2_splat(w)))
        && textureSize(s_ScreenBuffer, 0).x > 1) {
        highp vec2 reflectedUV = 0.5 + 0.5 * clip.xy / w;
        reflection = vec4(texture2D(s_ScreenBuffer, reflectedUV).rgb, 1.0);
    } else {
        reflection = textureCube(s_SkyCube, reflected);
    }
    float facing = clamp(dot(-eye, normal), 0.0, 1.0);
    float fresnel = 0.04 + 0.96 * pow(1.0 - facing, 5.0);
    color = mix(color, reflection.rgb, reflection.a * fresnel);
#endif
    diffuse.rgb = color;
#if WATER_EXAMPLE == 3 || WATER_EXAMPLE == 4
    diffuse = addFoam(diffuse, gap, light);
#endif
    return diffuse;
}
#endif
