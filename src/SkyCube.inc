// GLES clip space covers -w..+w. For a rigid view transform the depth
// row equals a times the w row plus the camera-space depth intercept.
bool projectionPlanes(const float* m, float& nearZ, float& farZ) {
    double ww = 0, zw = 0;
    for (int i = 0; i < 12; i += 4) {
        ww += double(m[i+3]) * m[i+3];
        zw += double(m[i+2]) * m[i+3];
    }
    if (!(ww > 1e-10)) return false;
    const double a = zw / ww, b = (m[14] - a * m[15]) / std::sqrt(ww);
    if (!std::isfinite(a) || !std::isfinite(b) || std::abs(a) < 0.99999) return false;
    const double n = std::abs(b) / (std::abs(a) + 1);
    const double f = std::min(1e7, std::abs(b) / std::max(1e-12, std::abs(a) - 1));
    if (!(n > 0 && f > n)) return false;
    nearZ = float(n);
    farZ = float(f);
    return true;
}

constexpr GLenum kCube = 0x8513, kCubeBinding = 0x8514, kPositiveX = 0x8515;
constexpr GLenum kWrapR = 0x8072, kCullFace = 0x0B44;
struct SkyCube {
    GLuint texture = 0, fbo = 0;
    int size = 128;
    unsigned frame = 0;
    bool attempted = false, valid = false;
};

template<class Redraw>
void renderSky(SkyCube& cube, unsigned frame, GLuint program, const Units& u, Redraw&& draw) {
    if (u.face < 0 || u.resolution < 0 || (cube.attempted && frame - cube.frame < 8)) return;
    cube.attempted = true;
    cube.frame = frame;
    float setting[16]{}, previous[16]{};
    real.GetUniformfv(program, u.resolution, setting);
    real.GetUniformfv(program, u.face, previous);
    const float value = setting[0];
    int side = (value >= 8 && value <= 1024 && value == std::floor(value)) ? int(value) : cube.size;

    GLint oldFbo, oldCube, vp[4];
    real.GetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &oldFbo);
    real.GetIntegerv(kCubeBinding, &oldCube);
    real.GetIntegerv(GL_VIEWPORT, vp);
    if (!cube.fbo) real.GenFramebuffers(1, &cube.fbo);
    if (!cube.fbo) return;
    GLuint tex = cube.texture;
    const bool resize = !tex || side != cube.size;
    if (resize) {
        real.GenTextures(1, &tex);
        if (!tex) return;
        real.BindTexture(kCube, tex);
        int levels = 1;
        for (int s = side; s > 1; s >>= 1) ++levels;
        real.TexStorage2D(kCube, levels, GL_RGBA8, side, side);
        real.TexParameteri(kCube, GL_TEXTURE_MIN_FILTER, 0x2703); // LINEAR_MIPMAP_LINEAR
        real.TexParameteri(kCube, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        for (auto wrap : {GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T, kWrapR})
            real.TexParameteri(kCube, wrap, GL_CLAMP_TO_EDGE);
        real.BindTexture(kCube, oldCube);
    }
    real.BindFramebuffer(GL_DRAW_FRAMEBUFFER, cube.fbo);
    real.FramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, kPositiveX, tex, 0);
    if (real.CheckFramebufferStatus(GL_DRAW_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        real.BindFramebuffer(GL_DRAW_FRAMEBUFFER, oldFbo);
        if (resize) real.DeleteTextures(1, &tex);
        return;
    }
    constexpr GLenum caps[] = {GL_BLEND, GL_DEPTH_TEST, GL_SCISSOR_TEST, GL_RASTERIZER_DISCARD, kCullFace};
    GLboolean enabled[5], mask[4];
    real.GetBooleanv(GL_COLOR_WRITEMASK, mask);
    for (int i=0; i<5; ++i) {
        enabled[i] = real.IsEnabled(caps[i]);
        real.Disable(caps[i]);
    }
    real.ColorMask(1,1,1,1);
    real.Viewport(0,0,side,side);
    // Sky's original full-screen quad covers each entire face. No texture
    // is sampled from this framebuffer during the six synchronous redraws.
    for (int i=0; i<6; ++i) {
        if (i) real.FramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, kPositiveX+i, tex, 0);
        real.Uniform4f(u.face, float(i), float(side), float(vp[0]), float(vp[1]));
        draw();
    }
    real.Uniform4f(u.face, previous[0], previous[1], previous[2], previous[3]);
    real.BindFramebuffer(GL_DRAW_FRAMEBUFFER, oldFbo);
    real.Viewport(vp[0],vp[1],vp[2],vp[3]);
    real.ColorMask(mask[0],mask[1],mask[2],mask[3]);
    for (int i=0; i<5; ++i) setEnabled(caps[i],enabled[i]);
    real.BindTexture(kCube, tex);
    real.GenerateMipmap(kCube);
    real.BindTexture(kCube, oldCube);
    if (resize && cube.texture) real.DeleteTextures(1, &cube.texture);
    cube.texture = tex;
    cube.size = side;
    cube.valid = true;
}
