$input v_texcoord0, v_color0, v_fog, v_lightmapUV, v_rel

#include <bgfx_shader.sh>

#ifndef DEPTH_ONLY_OPAQUE
  SAMPLER2D_AUTOREG(s_LightMapTexture);
  SAMPLER2D_AUTOREG(s_MatTexture);

  #if defined(SEASONS) && (defined(ALPHA_TEST) || defined(OPAQUE))
    SAMPLER2D_AUTOREG(s_SeasonsTexture);
  #endif
#endif

#ifdef TRANSPARENT
  #include <utils/skywater.glsl>
#endif

highp vec3 faceNormal(highp vec3 rel) {
  highp vec3 n = cross(dFdx(rel) * 64.0, dFdy(rel) * 64.0);
  highp float len = length(n);
  n = (len > 0.0) ? n / len : vec3(0.0, 1.0, 0.0);
  return (dot(n, rel) > 0.0) ? -n : n;
}

void main() {
  #ifndef DEPTH_ONLY_OPAQUE
    vec4 diffuse = texture2D(s_MatTexture, v_texcoord0);

    #ifdef ALPHA_TEST
      if (diffuse.a < 0.5) { discard; }
    #endif

    highp vec4 color = v_color0;
    #if defined(SEASONS) && (defined(ALPHA_TEST) || defined(OPAQUE))
      diffuse.rgb *= mix(vec3_splat(1.0), 2.0 * texture2D(s_SeasonsTexture, color.xy).rgb, color.y);
      diffuse.rgb *= color.aaa;
    #else
      diffuse *= color;
    #endif

    diffuse.rgb *= texture2D(s_LightMapTexture, v_lightmapUV).xyz;

    #ifdef TRANSPARENT
      highp vec3 normal = faceNormal(v_rel);
      // Approximate water with horizontal translucent surfaces.
      if (normal.y > 0.9 && v_color0.a < 0.95) {
        diffuse.rgb = shadeWater(diffuse.rgb, normalize(v_rel), normal);
      }
    #endif
    diffuse.rgb = mix(diffuse.rgb, v_fog.rgb, v_fog.a);
    gl_FragColor = diffuse;
  #else
    gl_FragColor = vec4_splat(0.0);
  #endif
}
