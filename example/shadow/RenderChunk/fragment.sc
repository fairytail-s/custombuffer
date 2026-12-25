$input v_texcoord0, v_color0, v_fog, v_lightmapUV, v_shadow, v_rel, v_sun
#ifdef TRANSPARENT
    $input v_localXZ, v_sourceAlpha
#endif

#include <bgfx_shader.sh>

#ifndef DEPTH_ONLY_OPAQUE
  SAMPLER2D_AUTOREG(s_LightMapTexture);
  SAMPLER2D_AUTOREG(s_MatTexture);

  #if defined(SEASONS) && (defined(ALPHA_TEST) || defined(OPAQUE))
    SAMPLER2D_AUTOREG(s_SeasonsTexture);
  #endif
#endif

#ifdef TRANSPARENT
  SAMPLER2D_HIGHP(s_ScreenBuffer, s_ScreenBuffer_REG);
  SAMPLERCUBE_HIGHP(s_SkyCube, s_SkyCube_REG);
  SAMPLER2D_HIGHP(s_SceneDepthBuffer, s_SceneDepthBuffer_REG);
  uniform highp vec4 NearFar;
  #include <utils/watersurface.glsl>
#endif

#define SHADOW_RECEIVER 1
#include <utils/shadow.h>

highp vec3 faceNormal(highp vec3 rel) {
  highp vec3 n = cross(dFdx(rel) * 64.0, dFdy(rel) * 64.0);
  highp float len = length(n);
  n = (len > 0.0) ? n / len : vec3(0.0, 1.0, 0.0);
  return (dot(n, rel) > 0.0) ? -n : n;
}

void main() {
  #ifndef DEPTH_ONLY_OPAQUE
    #if defined(SHADOW) && !defined(ALPHA_TEST)
      if (ShadowPass.x > 0.5) {
        gl_FragColor = vec4(1.0, 1.0, 1.0, 0.0);
        return;
      }
    #endif

    vec4 diffuse = texture2D(s_MatTexture, v_texcoord0);

    #ifdef ALPHA_TEST
      if (diffuse.a < 0.5) { discard; }
    #endif

    #if defined(SHADOW) && defined(ALPHA_TEST)
      if (ShadowPass.x > 0.5) {
        gl_FragColor = vec4(1.0, 1.0, 1.0, 0.0);
        return;
      }
    #endif

    #ifdef SHADOW_TRANSPARENT
      if (ShadowTransparentPass.x > 0.5) {
        vec4 caster = diffuse * v_color0;
        if (caster.a < 0.1) { discard; }
        gl_FragColor = caster;
        return;
      }
    #endif

    highp vec4 color = v_color0;
    #if defined(SEASONS) && (defined(ALPHA_TEST) || defined(OPAQUE))
      diffuse.rgb *= mix(vec3_splat(1.0), 2.0 * texture2D(s_SeasonsTexture, color.xy).rgb, color.y);
      diffuse.rgb *= color.aaa;
    #else
      diffuse *= color;
    #endif

    vec3 waterLight = texture2D(s_LightMapTexture, v_lightmapUV).xyz;
    diffuse.rgb *= waterLight;

    #ifdef SHADOW_RECEIVE
      float skyExposure = clamp(v_lightmapUV.y * 1.2, 0.0, 1.0);
      if (skyExposure > 0.0 && v_shadow.w > 0.0) {
        highp vec3 sunlight = shadowLit(v_shadow, dot(faceNormal(v_rel), normalize(v_sun)));
        diffuse.rgb *= mix(vec3_splat(1.0), mix(vec3_splat(SHADOW_BRIGHTNESS), vec3_splat(1.0), sunlight), skyExposure);
      }
    #endif

    // The scene copy already includes fog. Fog the base before compositing it.
    diffuse.rgb = mix(diffuse.rgb, v_fog.rgb, v_fog.a);
    #ifdef TRANSPARENT
      highp vec3 normal = faceNormal(v_rel);
      if (abs(normal.y) > 0.9 && v_sourceAlpha < 0.95 && ShadowTransparentPass.x < 0.5) {
        normal = waterNormal(normal);
        highp vec3 eye = normalize(v_rel - ViewPositionAndTime.xyz);
        // Viewport UVs work with both full- and half-resolution scene copies.
        highp vec2 uv = (gl_FragCoord.xy - u_viewRect.xy) / u_viewRect.zw;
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
        float fresnel = 0.04 + 0.96 * pow(1.0 - clamp(dot(-eye, normal), 0.0, 1.0), 5.0);
        diffuse.rgb = mix(diffuse.rgb, reflection.rgb, reflection.a * fresnel);

        // Shoreline depth stays at the original water pixel.
        if (textureSize(s_SceneDepthBuffer, 0).x > 7 && NearFar.x > 0.0 && NearFar.y > NearFar.x) {
          ivec2 size = textureSize(s_SceneDepthBuffer, 0);
          ivec2 pixel = clamp(ivec2(uv * vec2(size)), ivec2(0), size - ivec2(1));
          highp float d = texelFetch(s_SceneDepthBuffer, pixel, 0).r;
          highp float behind = NearFar.x * NearFar.y / mix(NearFar.y, NearFar.x, d);
          highp float here = NearFar.x * NearFar.y / mix(NearFar.y, NearFar.x, gl_FragCoord.z);
          if (d < 1.0) diffuse = addFoam(diffuse, behind - here, waterLight);
        }
      }
    #endif
    gl_FragColor = diffuse;
  #else
    gl_FragColor = vec4_splat(0.0);
  #endif
}
