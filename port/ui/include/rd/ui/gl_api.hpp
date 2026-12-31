#ifndef RD_UI_GL_API_HPP
#define RD_UI_GL_API_HPP

#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>

#include <string>

namespace rd::ui {

struct GlApi {
    // Core state / draw
    void(APIENTRY* Viewport)(GLint x, GLint y, GLsizei width, GLsizei height) = nullptr;
    void(APIENTRY* Scissor)(GLint x, GLint y, GLsizei width, GLsizei height) = nullptr;
    void(APIENTRY* ClearColor)(GLfloat r, GLfloat g, GLfloat b, GLfloat a) = nullptr;
    void(APIENTRY* Clear)(GLbitfield mask) = nullptr;
    void(APIENTRY* ClearBufferfv)(GLenum buffer, GLint drawbuffer, const GLfloat* value) = nullptr;
    void(APIENTRY* ClearBufferuiv)(GLenum buffer, GLint drawbuffer, const GLuint* value) = nullptr;
    void(APIENTRY* DrawBuffers)(GLsizei n, const GLenum* bufs) = nullptr;
    void(APIENTRY* ReadBuffer)(GLenum src) = nullptr;
    void(APIENTRY* ColorMask)(GLboolean red, GLboolean green, GLboolean blue, GLboolean alpha) = nullptr;
    void(APIENTRY* Enable)(GLenum cap) = nullptr;
    void(APIENTRY* Disable)(GLenum cap) = nullptr;
    void(APIENTRY* BlendFunc)(GLenum sfactor, GLenum dfactor) = nullptr;
    void(APIENTRY* PixelStorei)(GLenum pname, GLint param) = nullptr;
    void(APIENTRY* DrawArrays)(GLenum mode, GLint first, GLsizei count) = nullptr;
    void(APIENTRY* DrawElements)(GLenum mode, GLsizei count, GLenum type, const void* indices) = nullptr;
    GLenum(APIENTRY* GetError)(void) = nullptr;
    const GLubyte*(APIENTRY* GetString)(GLenum name) = nullptr;
    const GLubyte*(APIENTRY* GetStringi)(GLenum name, GLuint index) = nullptr;
    void(APIENTRY* GetIntegerv)(GLenum pname, GLint* data) = nullptr;
    void(APIENTRY* GetFloatv)(GLenum pname, GLfloat* data) = nullptr;
    void(APIENTRY* TextureBarrier)(void) = nullptr;
    void(APIENTRY* ReadPixels)(GLint x, GLint y, GLsizei width, GLsizei height, GLenum format,
                               GLenum type, void* pixels) = nullptr;

    // Textures
    void(APIENTRY* GenTextures)(GLsizei n, GLuint* textures) = nullptr;
    void(APIENTRY* DeleteTextures)(GLsizei n, const GLuint* textures) = nullptr;
    void(APIENTRY* BindTexture)(GLenum target, GLuint texture) = nullptr;
    void(APIENTRY* ActiveTexture)(GLenum texture) = nullptr;
    void(APIENTRY* TexImage2D)(GLenum target, GLint level, GLint internalformat, GLsizei width,
                               GLsizei height, GLint border, GLenum format, GLenum type,
                               const void* pixels) = nullptr;
    void(APIENTRY* TexSubImage2D)(GLenum target, GLint level, GLint xoffset, GLint yoffset,
                                  GLsizei width, GLsizei height, GLenum format, GLenum type,
                                  const void* pixels) = nullptr;
    void(APIENTRY* TexParameteri)(GLenum target, GLenum pname, GLint param) = nullptr;
    void(APIENTRY* TexParameterf)(GLenum target, GLenum pname, GLfloat param) = nullptr;
    void(APIENTRY* GenerateMipmap)(GLenum target) = nullptr;
    void(APIENTRY* TexImage3D)(GLenum target, GLint level, GLint internalformat, GLsizei width,
                               GLsizei height, GLsizei depth, GLint border, GLenum format,
                               GLenum type, const void* pixels) = nullptr;
    void(APIENTRY* TexSubImage3D)(GLenum target, GLint level, GLint xoffset, GLint yoffset,
                                  GLint zoffset, GLsizei width, GLsizei height, GLsizei depth,
                                  GLenum format, GLenum type, const void* pixels) = nullptr;

    // Shaders & programs
    GLuint(APIENTRY* CreateShader)(GLenum type) = nullptr;
    void(APIENTRY* DeleteShader)(GLuint shader) = nullptr;
    void(APIENTRY* ShaderSource)(GLuint shader, GLsizei count, const GLchar* const* string,
                                 const GLint* length) = nullptr;
    void(APIENTRY* CompileShader)(GLuint shader) = nullptr;
    void(APIENTRY* GetShaderiv)(GLuint shader, GLenum pname, GLint* params) = nullptr;
    void(APIENTRY* GetShaderInfoLog)(GLuint shader, GLsizei bufSize, GLsizei* length,
                                     GLchar* infoLog) = nullptr;
    GLuint(APIENTRY* CreateProgram)(void) = nullptr;
    void(APIENTRY* DeleteProgram)(GLuint program) = nullptr;
    void(APIENTRY* AttachShader)(GLuint program, GLuint shader) = nullptr;
    void(APIENTRY* LinkProgram)(GLuint program) = nullptr;
    void(APIENTRY* GetProgramiv)(GLuint program, GLenum pname, GLint* params) = nullptr;
    void(APIENTRY* GetProgramInfoLog)(GLuint program, GLsizei bufSize, GLsizei* length,
                                      GLchar* infoLog) = nullptr;
    void(APIENTRY* UseProgram)(GLuint program) = nullptr;
    GLint(APIENTRY* GetUniformLocation)(GLuint program, const GLchar* name) = nullptr;
    void(APIENTRY* Uniform1i)(GLint location, GLint v0) = nullptr;
    void(APIENTRY* Uniform2i)(GLint location, GLint v0, GLint v1) = nullptr;
    void(APIENTRY* Uniform4i)(GLint location, GLint v0, GLint v1, GLint v2, GLint v3) = nullptr;
    void(APIENTRY* Uniform1f)(GLint location, GLfloat v0) = nullptr;
    void(APIENTRY* Uniform2f)(GLint location, GLfloat v0, GLfloat v1) = nullptr;
    void(APIENTRY* Uniform3f)(GLint location, GLfloat v0, GLfloat v1, GLfloat v2) = nullptr;
    void(APIENTRY* Uniform4f)(GLint location, GLfloat v0, GLfloat v1, GLfloat v2, GLfloat v3) = nullptr;
    void(APIENTRY* Uniform4fv)(GLint location, GLsizei count, const GLfloat* value) = nullptr;

    // Buffers & VAOs
    void(APIENTRY* GenVertexArrays)(GLsizei n, GLuint* arrays) = nullptr;
    void(APIENTRY* DeleteVertexArrays)(GLsizei n, const GLuint* arrays) = nullptr;
    void(APIENTRY* BindVertexArray)(GLuint array) = nullptr;
    void(APIENTRY* GenBuffers)(GLsizei n, GLuint* buffers) = nullptr;
    void(APIENTRY* DeleteBuffers)(GLsizei n, const GLuint* buffers) = nullptr;
    void(APIENTRY* BindBuffer)(GLenum target, GLuint buffer) = nullptr;
    void(APIENTRY* BufferData)(GLenum target, GLsizeiptr size, const void* data, GLenum usage) = nullptr;
    void(APIENTRY* BufferSubData)(GLenum target, GLintptr offset, GLsizeiptr size,
                                  const void* data) = nullptr;
    void(APIENTRY* EnableVertexAttribArray)(GLuint index) = nullptr;
    void(APIENTRY* VertexAttribPointer)(GLuint index, GLint size, GLenum type, GLboolean normalized,
                                        GLsizei stride, const void* pointer) = nullptr;
    void(APIENTRY* VertexAttribIPointer)(GLuint index, GLint size, GLenum type, GLsizei stride,
                                         const void* pointer) = nullptr;

    // Framebuffers
    void(APIENTRY* GenFramebuffers)(GLsizei n, GLuint* framebuffers) = nullptr;
    void(APIENTRY* DeleteFramebuffers)(GLsizei n, const GLuint* framebuffers) = nullptr;
    void(APIENTRY* BindFramebuffer)(GLenum target, GLuint framebuffer) = nullptr;
    void(APIENTRY* FramebufferTexture2D)(GLenum target, GLenum attachment, GLenum textarget,
                                         GLuint texture, GLint level) = nullptr;
    void(APIENTRY* BlitFramebuffer)(GLint srcX0, GLint srcY0, GLint srcX1, GLint srcY1,
                                    GLint dstX0, GLint dstY0, GLint dstX1, GLint dstY1,
                                    GLbitfield mask, GLenum filter) = nullptr;
    GLenum(APIENTRY* CheckFramebufferStatus)(GLenum target) = nullptr;

    int major_version = 0;
    int minor_version = 0;
    bool has_texture_barrier = false;
    float max_anisotropy = 1.0f;
};

bool load_gl_api(GlApi& api, std::string* error = nullptr);

GLuint compile_gl_shader(const GlApi& gl, GLenum type, const char* src,
                         std::string* error = nullptr);
GLuint link_gl_program(const GlApi& gl, const char* vs_src, const char* fs_src,
                       std::string* error = nullptr);

} // namespace rd::ui

#endif // RD_UI_GL_API_HPP
