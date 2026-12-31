#include <rd/ui/gl_api.hpp>

#include <cstring>

namespace rd::ui {
namespace {

template <typename Fn>
bool load_sym(Fn& fn, const char* name, std::string* error) {
    SDL_FunctionPointer ptr = SDL_GL_GetProcAddress(name);
    if (!ptr) {
        if (error) *error = std::string("Missing OpenGL function: ") + name;
        return false;
    }
    static_assert(sizeof(fn) == sizeof(ptr));
    std::memcpy(&fn, &ptr, sizeof(fn));
    return true;
}

bool has_gl_extension(const GlApi& api, const char* ext) {
    GLint count = 0;
    api.GetIntegerv(GL_NUM_EXTENSIONS, &count);
    for (GLint i = 0; i < count; ++i) {
        const char* name =
            reinterpret_cast<const char*>(api.GetStringi(GL_EXTENSIONS, static_cast<GLuint>(i)));
        if (name && std::strcmp(name, ext) == 0) return true;
    }
    return false;
}

} // namespace

bool load_gl_api(GlApi& api, std::string* error) {
    api = GlApi{};

#define RD_LOAD_GL(name)                                                                           \
    if (!load_sym(api.name, "gl" #name, error)) return false

    RD_LOAD_GL(Viewport);
    RD_LOAD_GL(Scissor);
    RD_LOAD_GL(ClearColor);
    RD_LOAD_GL(Clear);
    RD_LOAD_GL(ClearBufferfv);
    RD_LOAD_GL(ClearBufferuiv);
    RD_LOAD_GL(DrawBuffers);
    RD_LOAD_GL(ReadBuffer);
    RD_LOAD_GL(ColorMask);
    RD_LOAD_GL(Enable);
    RD_LOAD_GL(Disable);
    RD_LOAD_GL(BlendFunc);
    RD_LOAD_GL(PixelStorei);
    RD_LOAD_GL(DrawArrays);
    RD_LOAD_GL(DrawElements);
    RD_LOAD_GL(GetError);
    RD_LOAD_GL(GetString);
    RD_LOAD_GL(GetStringi);
    RD_LOAD_GL(GetIntegerv);
    RD_LOAD_GL(GetFloatv);
    RD_LOAD_GL(ReadPixels);

    RD_LOAD_GL(GenTextures);
    RD_LOAD_GL(DeleteTextures);
    RD_LOAD_GL(BindTexture);
    RD_LOAD_GL(ActiveTexture);
    RD_LOAD_GL(TexImage2D);
    RD_LOAD_GL(TexSubImage2D);
    RD_LOAD_GL(TexParameteri);
    RD_LOAD_GL(TexParameterf);
    RD_LOAD_GL(GenerateMipmap);
    RD_LOAD_GL(TexImage3D);
    RD_LOAD_GL(TexSubImage3D);

    RD_LOAD_GL(CreateShader);
    RD_LOAD_GL(DeleteShader);
    RD_LOAD_GL(ShaderSource);
    RD_LOAD_GL(CompileShader);
    RD_LOAD_GL(GetShaderiv);
    RD_LOAD_GL(GetShaderInfoLog);
    RD_LOAD_GL(CreateProgram);
    RD_LOAD_GL(DeleteProgram);
    RD_LOAD_GL(AttachShader);
    RD_LOAD_GL(LinkProgram);
    RD_LOAD_GL(GetProgramiv);
    RD_LOAD_GL(GetProgramInfoLog);
    RD_LOAD_GL(UseProgram);
    RD_LOAD_GL(GetUniformLocation);
    RD_LOAD_GL(Uniform1i);
    RD_LOAD_GL(Uniform2i);
    RD_LOAD_GL(Uniform4i);
    RD_LOAD_GL(Uniform1f);
    RD_LOAD_GL(Uniform2f);
    RD_LOAD_GL(Uniform3f);
    RD_LOAD_GL(Uniform4f);
    RD_LOAD_GL(Uniform4fv);

    RD_LOAD_GL(GenVertexArrays);
    RD_LOAD_GL(DeleteVertexArrays);
    RD_LOAD_GL(BindVertexArray);
    RD_LOAD_GL(GenBuffers);
    RD_LOAD_GL(DeleteBuffers);
    RD_LOAD_GL(BindBuffer);
    RD_LOAD_GL(BufferData);
    RD_LOAD_GL(BufferSubData);
    RD_LOAD_GL(EnableVertexAttribArray);
    RD_LOAD_GL(VertexAttribPointer);
    RD_LOAD_GL(VertexAttribIPointer);

    RD_LOAD_GL(GenFramebuffers);
    RD_LOAD_GL(DeleteFramebuffers);
    RD_LOAD_GL(BindFramebuffer);
    RD_LOAD_GL(FramebufferTexture2D);
    RD_LOAD_GL(BlitFramebuffer);
    RD_LOAD_GL(CheckFramebufferStatus);

#undef RD_LOAD_GL

    api.GetIntegerv(GL_MAJOR_VERSION, &api.major_version);
    api.GetIntegerv(GL_MINOR_VERSION, &api.minor_version);
    if (api.major_version < 3 || (api.major_version == 3 && api.minor_version < 3)) {
        if (error) {
            *error = "OpenGL 3.3 Core required, got " + std::to_string(api.major_version) + "." +
                     std::to_string(api.minor_version);
        }
        return false;
    }

    if (api.major_version > 4 || (api.major_version == 4 && api.minor_version >= 5) ||
        has_gl_extension(api, "GL_ARB_texture_barrier")) {
        load_sym(api.TextureBarrier, "glTextureBarrier", nullptr);
    }
    if (!api.TextureBarrier && has_gl_extension(api, "GL_NV_texture_barrier")) {
        load_sym(api.TextureBarrier, "glTextureBarrierNV", nullptr);
    }
    api.has_texture_barrier = (api.TextureBarrier != nullptr);

    api.max_anisotropy = 1.0f;
    if (api.major_version > 4 || (api.major_version == 4 && api.minor_version >= 6) ||
        has_gl_extension(api, "GL_EXT_texture_filter_anisotropic")) {
        GLfloat max_aniso = 1.0f;
        api.GetFloatv(0x84FFu /* GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT */, &max_aniso);
        if (max_aniso > 1.0f) {
            api.max_anisotropy = max_aniso > 16.0f ? 16.0f : max_aniso;
        }
    }

    return true;
}

GLuint compile_gl_shader(const GlApi& gl, GLenum type, const char* src, std::string* error) {
    const GLuint sh = gl.CreateShader(type);
    gl.ShaderSource(sh, 1, &src, nullptr);
    gl.CompileShader(sh);
    GLint ok = 0;
    gl.GetShaderiv(sh, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        if (error) {
            char log[1024]{};
            gl.GetShaderInfoLog(sh, sizeof(log), nullptr, log);
            *error = std::string("GLSL compile error: ") + log;
        }
        gl.DeleteShader(sh);
        return 0;
    }
    return sh;
}

GLuint link_gl_program(const GlApi& gl, const char* vs_src, const char* fs_src,
                       std::string* error) {
    const GLuint vs = compile_gl_shader(gl, GL_VERTEX_SHADER, vs_src, error);
    if (!vs) return 0;
    const GLuint fs = compile_gl_shader(gl, GL_FRAGMENT_SHADER, fs_src, error);
    if (!fs) {
        gl.DeleteShader(vs);
        return 0;
    }
    const GLuint prog = gl.CreateProgram();
    gl.AttachShader(prog, vs);
    gl.AttachShader(prog, fs);
    gl.LinkProgram(prog);
    gl.DeleteShader(vs);
    gl.DeleteShader(fs);
    GLint ok = 0;
    gl.GetProgramiv(prog, GL_LINK_STATUS, &ok);
    if (!ok) {
        if (error) {
            char log[1024]{};
            gl.GetProgramInfoLog(prog, sizeof(log), nullptr, log);
            *error = std::string("GLSL link error: ") + log;
        }
        gl.DeleteProgram(prog);
        return 0;
    }
    return prog;
}

} // namespace rd::ui
