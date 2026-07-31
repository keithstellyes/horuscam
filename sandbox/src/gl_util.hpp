#pragma once

// Small helpers shared by the sandbox milestones: compile/link a shader
// program, and set up the fullscreen quad every milestone draws its camera
// texture onto.

#include <GL/glew.h>
#include <stdexcept>
#include <string>

namespace glutil {

inline GLuint compileShader(const char *src, GLenum shaderType)
{
    GLuint shader = glCreateShader(shaderType);
    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);

    GLint success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        char log[1024];
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        glDeleteShader(shader);
        throw std::runtime_error(std::string("Shader compile failed: ") + log);
    }
    return shader;
}

inline GLuint linkProgram(const char *vertSrc, const char *fragSrc)
{
    GLuint vert = compileShader(vertSrc, GL_VERTEX_SHADER);
    GLuint frag = compileShader(fragSrc, GL_FRAGMENT_SHADER);

    GLuint program = glCreateProgram();
    glAttachShader(program, vert);
    glAttachShader(program, frag);
    glLinkProgram(program);

    GLint success;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success) {
        char log[1024];
        glGetProgramInfoLog(program, sizeof(log), nullptr, log);
        throw std::runtime_error(std::string("Shader link failed: ") + log);
    }

    glDeleteShader(vert);
    glDeleteShader(frag);
    return program;
}

// A -1..1 quad with texcoords, indexed as two triangles. The camera image is
// stored top-row-first, so texcoord V is flipped here rather than in a shader.
struct FullscreenQuad {
    GLuint vao = 0;
    GLuint vbo = 0;
    GLuint ebo = 0;

    void init()
    {
        const float vertices[] = {
            // positions      // texcoords (v flipped)
             1.0f,  1.0f, 0.0f,  1.0f, 0.0f,
             1.0f, -1.0f, 0.0f,  1.0f, 1.0f,
            -1.0f, -1.0f, 0.0f,  0.0f, 1.0f,
            -1.0f,  1.0f, 0.0f,  0.0f, 0.0f,
        };
        const unsigned int indices[] = { 0, 1, 3, 1, 2, 3 };

        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);
        glGenBuffers(1, &ebo);

        glBindVertexArray(vao);

        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void *)0);
        glEnableVertexAttribArray(0);

        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float),
                              (void *)(3 * sizeof(float)));
        glEnableVertexAttribArray(1);
    }

    void draw() const
    {
        glBindVertexArray(vao);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
    }

    void destroy()
    {
        glDeleteBuffers(1, &ebo);
        glDeleteBuffers(1, &vbo);
        glDeleteVertexArrays(1, &vao);
    }
};

// Texture that reallocates when the frame size changes and otherwise just
// re-uploads into the existing storage.
struct StreamTexture {
    GLuint id = 0;
    int width = 0;
    int height = 0;
    GLenum internalFormat = GL_RGB8;

    void init(GLenum internal)
    {
        internalFormat = internal;
        glGenTextures(1, &id);
        glBindTexture(GL_TEXTURE_2D, id);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }

    void upload(int w, int h, GLenum format, const void *pixels)
    {
        glBindTexture(GL_TEXTURE_2D, id);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

        if (w != width || h != height) {
            width = w;
            height = h;
            glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, w, h, 0, format,
                         GL_UNSIGNED_BYTE, pixels);
        } else {
            glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, w, h, format,
                            GL_UNSIGNED_BYTE, pixels);
        }
    }

    void destroy() { glDeleteTextures(1, &id); }
};

} // namespace glutil
