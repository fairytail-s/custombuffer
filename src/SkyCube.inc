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
    GLuint texture = 0, spare = 0, fbo = 0, sourceFbo = 0;
    int size = 128, spareSize = 0, publishedSize = 0;
    unsigned frame = 0, firstDrawFrame = 0;
    GLuint firstProgram = 0;
    bool valid = false, refresh = false;

    void invalidate() {
        valid = false;
        firstProgram = 0;
    }
};

// Only called after the game has submitted the visible draw.
template<class Redraw>
void renderSky(SkyCube& cube, unsigned frame, GLuint program, const Units& u, Redraw&& draw) {
    if (!cube.firstProgram || cube.firstDrawFrame != frame) {
        if (cube.firstProgram != program) {
            cube.invalidate();
            cube.size = u.resolution < 0 ? 64 : 128;
        }
        cube.firstProgram = program;
        cube.firstDrawFrame = frame;
        if (u.resolution >= 0) {
            float setting[16]{};
            real.GetUniformfv(program, u.resolution, setting);
            const float side = setting[0];
            if (side >= 8 && side <= 1024 && side == std::floor(side) && int(side) != cube.size) {
                cube.size = int(side);
                cube.refresh = true;
            }
        }
    }
    const bool first = !cube.valid || cube.frame != frame;
    if (first && cube.valid && !cube.refresh && frame - cube.frame < 8) return;
    // glUniform4f targets the current program, even if the cached location
    // came from a different one. Skip replay after a missed program switch.
    GLint current = 0;
    real.GetIntegerv(GL_CURRENT_PROGRAM, &current);
    if (current != static_cast<GLint>(program)) return;
    const int side = cube.size;
    GLint oldFbo, oldRead, oldCube, vp[4];
    real.GetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &oldFbo);
    real.GetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &oldRead);
    real.GetIntegerv(kCubeBinding, &oldCube);
    real.GetIntegerv(GL_VIEWPORT, vp);
    if (vp[2] <= 0 || vp[3] <= 0) return;
    if (!cube.fbo) real.GenFramebuffers(1, &cube.fbo);
    if (!first && !cube.sourceFbo) real.GenFramebuffers(1, &cube.sourceFbo);
    if (!cube.fbo || (!first && !cube.sourceFbo)) return;
    if (!cube.spare || cube.spareSize != side) {
        if (cube.spare) real.DeleteTextures(1, &cube.spare);
        cube.spare = 0;
        real.GenTextures(1, &cube.spare);
        if (!cube.spare) return;
        cube.spareSize = side;
        real.BindTexture(kCube, cube.spare);
        int levels = 1;
        for (int s = side; s > 1; s >>= 1) ++levels;
        real.TexStorage2D(kCube, levels, GL_RGBA8, side, side);
        real.TexParameteri(kCube, GL_TEXTURE_MIN_FILTER, 0x2703); // LINEAR_MIPMAP_LINEAR
        real.TexParameteri(kCube, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        for (auto wrap : {GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T, kWrapR})
            real.TexParameteri(kCube, wrap, GL_CLAMP_TO_EDGE);
        real.BindTexture(kCube, oldCube);
    }
    // Never draw into the texture water can sample. Later layers start
    // with the previous complete base level and retain their own blending.
    real.BindFramebuffer(GL_DRAW_FRAMEBUFFER, cube.fbo);
    if (!first) real.BindFramebuffer(GL_READ_FRAMEBUFFER, cube.sourceFbo);
    constexpr GLenum caps[] = {GL_DEPTH_TEST, GL_SCISSOR_TEST, GL_RASTERIZER_DISCARD, kCullFace};
    GLboolean enabled[4], mask[4];
    real.GetBooleanv(GL_COLOR_WRITEMASK, mask);
    for (int i=0; i<4; ++i) {
        enabled[i] = real.IsEnabled(caps[i]);
        real.Disable(caps[i]);
    }
    float clear[4]{};
    if (first) {
        real.GetFloatv(GL_COLOR_CLEAR_VALUE, clear);
        real.ClearColor(0,0,0,0);
    }
    real.ColorMask(1,1,1,1);
    real.Viewport(0,0,side,side);
    float original[16]{};
    bool complete = true, modified = false;
    for (int i=0; i<6; ++i) {
        real.FramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, kPositiveX+i, cube.spare, 0);
        if (!first)
            real.FramebufferTexture2D(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, kPositiveX+i, cube.texture, 0);
        if (real.CheckFramebufferStatus(GL_DRAW_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE ||
            (!first && real.CheckFramebufferStatus(GL_READ_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)) {
            complete = false;
            break;
        }
        if (first) real.Clear(GL_COLOR_BUFFER_BIT);
        else real.BlitFramebuffer(0,0,side,side,0,0,side,side,GL_COLOR_BUFFER_BIT,GL_NEAREST);
        if (i == 0) {
            real.GetUniformfv(program, u.face, original);
            modified = true;
        }
        real.Uniform4f(u.face, float(i), float(side), float(vp[0]), float(vp[1]));
        draw();
    }
    // A later attachment can fail after some faces have already drawn.
    if (modified) real.Uniform4f(u.face, original[0], original[1], original[2], original[3]);
    if (first) real.ClearColor(clear[0],clear[1],clear[2],clear[3]);
    real.BindFramebuffer(GL_DRAW_FRAMEBUFFER, oldFbo);
    real.BindFramebuffer(GL_READ_FRAMEBUFFER, oldRead);
    real.Viewport(vp[0],vp[1],vp[2],vp[3]);
    real.ColorMask(mask[0],mask[1],mask[2],mask[3]);
    for (int i=0; i<4; ++i) setEnabled(caps[i],enabled[i]);
    if (!complete) {
        cube.spareSize = 0; // recreate failed storage on retry
        return;
    }
    real.BindTexture(kCube, cube.spare);
    real.GenerateMipmap(kCube);
    real.BindTexture(kCube, oldCube);
    if (real.GetError() != 0) return;
    std::swap(cube.texture, cube.spare);
    std::swap(cube.publishedSize, cube.spareSize);
    cube.frame = frame;
    cube.valid = true;
    cube.refresh = false;
}
