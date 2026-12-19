#ifndef CB_SKY_GRADIENT
#define CB_SKY_GRADIENT
vec4 timeofday(float dayTime) {
    dayTime = fract(dayTime);
    float day = smoothstep(0.77, 0.82, dayTime) + (1.0 - smoothstep(0.18, 0.23, dayTime));
    float night = smoothstep(0.22, 0.27, dayTime) * (1.0 - smoothstep(0.73, 0.78, dayTime));
    float dawn = smoothstep(0.695, 0.745, dayTime) * (1.0 - smoothstep(0.78, 0.83, dayTime));
    float dusk = smoothstep(0.16, 0.21, dayTime) * (1.0 - smoothstep(0.255, 0.305, dayTime));
    vec4 weights = vec4(night, dawn, dusk, day);
    return weights / max(dot(weights, vec4(1.0, 1.0, 1.0, 1.0)), 0.0001);
}
vec3 horizonColor(vec4 t) {
    return t.x * vec3(0.075, 0.095, 0.17)
         + t.y * vec3(0.96, 0.69, 0.49)
         + t.z * vec3(0.94, 0.55, 0.36)
         + t.w * vec3(0.72, 0.83, 0.99);
}
vec3 skyHorizon(float dayTime) { return horizonColor(timeofday(dayTime)); }
vec3 skyGradient(vec3 dir, float dayTime) {
    vec4 t = timeofday(dayTime);
    vec3 zenith = t.x * vec3(0.025, 0.04, 0.095)
                + t.y * vec3(0.24, 0.43, 0.74)
                + t.z * vec3(0.27, 0.32, 0.61)
                + t.w * vec3(0.34, 0.57, 0.95);
    float h = smoothstep(0.0, 0.85, dir.y);
    return mix(horizonColor(t), zenith, h);
}
#endif
