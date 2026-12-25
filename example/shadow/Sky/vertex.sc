$input a_color0, a_position, a_texcoord0
#ifdef INSTANCING
$input i_data1, i_data2, i_data3
#endif
$output v_worldPos, v_faceUV
#include <bgfx_shader.sh>

uniform highp vec4 CB_SkyFace;
uniform vec4 SkyCubeResolution; // x = pixels per cube face

void main() {
  vec4 pos = vec4(a_position.xzy, 1.0);
  pos.xy = 2.0 * clamp(pos.xy, -0.5, 0.5);
  v_worldPos = mul(u_invViewProj, pos).xyz;
  // The original sky quad doubles as the cube-face quad. All varyings
  // keep their normal material values, including on cubemap draws.
  v_faceUV = pos.xy;
  bool cubePass = CB_SkyFace.x >= 0.0 && CB_SkyFace.y > 0.5;
  // Keep the requested size live without changing normalized quad coordinates.
  float side = clamp(SkyCubeResolution.x, 8.0, 1024.0);
  gl_Position = cubePass ? vec4(v_faceUV * side, 0.0, side)
                         : pos;
}
