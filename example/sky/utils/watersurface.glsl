#ifndef CB_WATER_SURFACE
#define CB_WATER_SURFACE
uniform vec4 ViewPositionAndTime;

// Water foam (delete #define SCENE_DEPTH_FOAM to remove)
#define SCENE_DEPTH_FOAM
#define SCENE_DEPTH_FOAM_WIDTH 0.35  // foam band width in blocks
#define SCENE_DEPTH_FOAM_SPEED 0.6  // speed
#define SCENE_DEPTH_FOAM_SCALE 16.0 // pixels per block

highp float foamHash(highp vec2 p) {
  return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);
}
highp float foamNoise(highp vec2 p) {
  highp vec2 i = floor(p);
  highp vec2 f = fract(p);
  f = f * f * (3.0 - 2.0 * f);
  return mix(mix(foamHash(i), foamHash(i + vec2(1.0, 0.0)), f.x),
             mix(foamHash(i + vec2(0.0, 1.0)), foamHash(i + vec2(1.0, 1.0)), f.x), f.y);
}

// Quantize the slopes as well as the positions. Both waves repeat every
// 16 blocks so neighboring chunk meshes meet at the same phase.
highp vec3 waterNormal(highp vec3 normal) {
    highp vec2 p = floor(v_localXZ * 16.0) * (6.2831853 / 256.0);
    highp float t = floor(ViewPositionAndTime.w * 8.0) * 0.125;
    highp float a = sin(dot(p, vec2(5.0, 11.0)) + t * 1.4);
    highp float b = sin(dot(p, vec2(13.0, -4.0)) - t);
    highp vec2 slope = floor(vec2(b + 0.4*a, a - 0.3*b) * 3.0 + 0.5) * 0.004;
    return normalize(normal + vec3(slope.x, 0.0, slope.y));
}

highp vec4 addFoam(highp vec4 diffuse, highp float thickness, vec3 light) {
#ifdef SCENE_DEPTH_FOAM
    if (thickness >= 0.0 && thickness < SCENE_DEPTH_FOAM_WIDTH && v_fog.a < 0.999) {
        // Pixel grid and stepped animation like a 16x16 animated texture.
        highp vec2 cell = floor(v_localXZ * SCENE_DEPTH_FOAM_SCALE);
        highp float tick = floor(ViewPositionAndTime.w * SCENE_DEPTH_FOAM_SPEED * 8.0);
        highp float phase = tick * 0.19634954;
        float patchNoise = foamNoise(cell * 0.21 + vec2(sin(phase), cos(phase)) * 0.55);
        float grain = foamHash(cell);
        float band = thickness / SCENE_DEPTH_FOAM_WIDTH;
        float crest = 0.16 + 0.46 * patchNoise + 0.08 * sin(phase);
        float edge = crest - band + (grain - 0.5) * 0.10;
        float fleck = step(0.86, grain) * smoothstep(-0.18, -0.10, edge);
        float foam = max(smoothstep(-0.04, 0.04, edge), fleck);
        float white = max(smoothstep(0.09, 0.17, edge), step(0.72, grain));
        vec3 foamColor = mix(vec3(0.64, 0.87, 0.96), vec3(0.96, 0.99, 1.0), white);
        foam *= mix(0.78, 1.0, white);
        foam *= 1.0 - v_fog.a;
        diffuse.rgb = mix(diffuse.rgb, foamColor * light, foam);
        diffuse.a = max(diffuse.a, foam);
    }
#endif
    return diffuse;
}
#endif
