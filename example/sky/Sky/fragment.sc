$input v_worldPos, v_faceUV
#include <bgfx_shader.sh>
uniform vec4 GameTimeOfDay;
uniform highp vec4 CB_SkyFace; // x: -1 view, 0..5 cube; y: cube size; zw: view origin
#define SKY_CUBE_PASS (CB_SkyFace.x >= 0.0 && CB_SkyFace.y > 0.5)

vec3 cubeDirection(vec2 p, float face) {
    p.y = -p.y; // GLES cube t increases down the face.
    if (face < 0.5) return vec3(1.0,p.y,-p.x);
    if (face < 1.5) return vec3(-1.0,p.y,p.x);
    if (face < 2.5) return vec3(p.x,1.0,-p.y);
    if (face < 3.5) return vec3(p.x,-1.0,p.y);
    if (face < 4.5) return vec3(p.x,p.y,1.0);
    return vec3(-p.x,p.y,-1.0);
}
#include <utils/skygradient.glsl>

void main() {
    // For a separate reflection color, set gl_FragColor inside if (SKY_CUBE_PASS) and return early.
    vec3 ray = SKY_CUBE_PASS ? cubeDirection(v_faceUV, CB_SkyFace.x) : v_worldPos;
    gl_FragColor = vec4(skyGradient(normalize(ray), GameTimeOfDay.x), 1.0);
}
