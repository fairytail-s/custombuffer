// Forward depth clears to 1. A silhouette can cover any subset of samples.
bool prepareDepthResolve(DepthResolve& r) {
    if (r.program) return true;
    if (r.failed || !real.CreateProgram) return false;
    const char* vertex = R"(#version 310 es
void main() {
    vec2 p = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2);
    gl_Position = vec4(2.0 * p - 1.0, 0.0, 1.0);
})";
    const char* fragment = R"(#version 310 es
precision highp float;
uniform highp sampler2DMS sourceDepth;
uniform vec4 params;
void main() {
    ivec2 pixel = ivec2(gl_FragCoord.xy + params.xy);
    float nearest = texelFetch(sourceDepth, pixel, 0).r;
    for (int sampleIndex = 1; sampleIndex < int(params.z); ++sampleIndex)
        nearest = min(nearest, texelFetch(sourceDepth, pixel, sampleIndex).r);
    gl_FragDepth = nearest;
})";
    r.program = real.CreateProgram();
    auto attach = [&](GLenum type, const char* source) {
        GLuint shader = real.CreateShader(type);
        real.ShaderSource(shader, 1, &source, nullptr);
        real.CompileShader(shader);
        real.AttachShader(r.program, shader);
        real.DeleteShader(shader);
    };
    attach(0x8B31, vertex);
    attach(0x8B30, fragment);
    real.LinkProgram(r.program);
    GLint linked = 0;
    real.GetProgramiv(r.program, 0x8B82, &linked);
    if (!linked) {
        real.DeleteProgram(r.program);
        r.program = 0;
        r.failed = true;
        return false;
    }
    r.source = real.GetUniformLocation(r.program, "sourceDepth");
    r.params = real.GetUniformLocation(r.program, "params");
    return true;
}

// Called with the single-sample depth FBO bound for drawing. The caller
// restores framebuffer, scissor, discard and active texture state.
bool resolveNearestDepth(DepthResolve& r, const Probe& pr, int x, int y, int w, int h) {
    const Attach& a = pr.attachment;
    if (!a.object || (!a.texture && (!real.CopyImageSubData || !real.TexStorage2DMultisample))) return false;
    if (!a.texture && !r.scratch) {
        // Android exports dispatch stubs even when the context is GLES 3.1.
        GLint major = 0, minor = 0;
        real.GetIntegerv(0x821B /* MAJOR_VERSION */, &major);
        real.GetIntegerv(0x821C /* MINOR_VERSION */, &minor);
        if (major < 3 || (major == 3 && minor < 2)) return false;
    }
    if (!prepareDepthResolve(r)) return false;
    real.ActiveTexture(GL_TEXTURE0 + kScratchUnit);
    GLint oldTexture, sampler, program, viewport[4], depthFunc, depthMask;
    real.GetIntegerv(kBindingMS, &oldTexture);
    if (a.texture) {
        real.BindTexture(kTextureMS, a.object);
    } else {
        // GLES 3.2 can copy a multisample renderbuffer without resolving it.
        if (!r.scratch || r.width != pr.width || r.height != pr.height ||
            r.format != pr.format || r.samples != pr.samples) {
            if (r.scratch) real.DeleteTextures(1, &r.scratch);
            real.GenTextures(1, &r.scratch);
            real.BindTexture(kTextureMS, r.scratch);
            real.TexStorage2DMultisample(kTextureMS, pr.samples, pr.format, pr.width, pr.height, 1);
            r.width = pr.width;
            r.height = pr.height;
            r.format = pr.format;
            r.samples = pr.samples;
        } else real.BindTexture(kTextureMS, r.scratch);
        real.CopyImageSubData(a.object, GL_RENDERBUFFER, 0, x,y,0, r.scratch, kTextureMS, 0, x,y,0, w,h,1);
    }
    if (real.GetError() != 0) {
        real.BindTexture(kTextureMS, oldTexture);
        return false;
    }
    real.GetIntegerv(0x8919 /* SAMPLER_BINDING */, &sampler);
    real.GetIntegerv(GL_CURRENT_PROGRAM, &program);
    real.GetIntegerv(GL_VIEWPORT, viewport);
    real.GetIntegerv(GL_DEPTH_FUNC, &depthFunc);
    real.GetIntegerv(GL_DEPTH_WRITEMASK, &depthMask);
    constexpr GLenum caps[] = {GL_DEPTH_TEST, kCullFace, 0x0B90 /* stencil */, GL_POLYGON_OFFSET_FILL,
                               0x809E /* alpha to coverage */, 0x80A0 /* sample coverage */, 0x8E51 /* sample mask */};
    GLboolean enabled[std::size(caps)];
    for (size_t i = 0; i < std::size(caps); ++i) {
        enabled[i] = real.IsEnabled(caps[i]);
        setEnabled(caps[i], caps[i] == GL_DEPTH_TEST);
    }
    real.BindSampler(kScratchUnit, 0);
    real.UseProgram(r.program);
    real.Uniform1i(r.source, kScratchUnit);
    real.Uniform4f(r.params, float(x), float(y), float(pr.samples), 0);
    real.DepthMask(1);
    real.DepthFunc(0x0207 /* ALWAYS */);
    real.Viewport(0,0,w,h);
    real.DrawArrays(0x0004 /* TRIANGLES */, 0, 3);
    real.Viewport(viewport[0],viewport[1],viewport[2],viewport[3]);
    real.DepthFunc(depthFunc);
    real.DepthMask(depthMask);
    real.UseProgram(program);
    real.BindSampler(kScratchUnit, sampler);
    real.BindTexture(kTextureMS, oldTexture);
    for (size_t i = 0; i < std::size(caps); ++i) setEnabled(caps[i], enabled[i]);
    return real.GetError() == 0;
}
