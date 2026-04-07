module;

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <cstdio>
#include <cstdlib>

export module opengl;

import std;

namespace opengl {

struct RendererState {
    GLFWwindow* window = nullptr;
    GLuint program = 0;
    GLuint vao = 0;
    GLuint vbo = 0;
    int particle_count = 0;
};

}

namespace {

void die(const char* message)
{
    std::fprintf(stderr, "%s\n", message);
    std::exit(1);
}

const char* glfw_platform_name(int platform)
{
    switch (platform) {
#ifdef GLFW_PLATFORM_X11
        case GLFW_PLATFORM_X11:
            return "X11";
#endif
#ifdef GLFW_PLATFORM_WAYLAND
        case GLFW_PLATFORM_WAYLAND:
            return "Wayland";
#endif
#ifdef GLFW_PLATFORM_NULL
        case GLFW_PLATFORM_NULL:
            return "Null";
#endif
        default:
            return "unknown";
    }
}

void check_gl_shader(GLuint shader, const char* label)
{
    GLint ok = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (ok == GL_TRUE) {
        return;
    }

    char log[2048];
    glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
    std::fprintf(stderr, "%s: %s\n", label, log);
    std::exit(1);
}

GLuint compile_shader(GLenum kind, const char* source)
{
    GLuint shader = glCreateShader(kind);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);
    check_gl_shader(shader, "shader compile failed");
    return shader;
}

GLuint create_program()
{
    const char* vertex_source =
        "#version 330 core\n"
        "layout(location = 0) in vec2 in_position;\n"
        "layout(location = 1) in vec4 in_color;\n"
        "out vec4 color;\n"
        "void main() {\n"
        "  gl_Position = vec4(in_position, 0.0, 1.0);\n"
        "  gl_PointSize = 4.0;\n"
        "  color = in_color;\n"
        "}\n";

    const char* fragment_source =
        "#version 330 core\n"
        "in vec4 color;\n"
        "out vec4 out_color;\n"
        "void main() {\n"
        "  out_color = color;\n"
        "}\n";

    GLuint vertex = compile_shader(GL_VERTEX_SHADER, vertex_source);
    GLuint fragment = compile_shader(GL_FRAGMENT_SHADER, fragment_source);
    GLuint program = glCreateProgram();

    glAttachShader(program, vertex);
    glAttachShader(program, fragment);
    glLinkProgram(program);

    GLint ok = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (ok != GL_TRUE) {
        char log[2048];
        glGetProgramInfoLog(program, sizeof(log), nullptr, log);
        std::fprintf(stderr, "program link failed: %s\n", log);
        std::exit(1);
    }

    glDeleteShader(vertex);
    glDeleteShader(fragment);
    return program;
}

}

export namespace opengl {

class Renderer {
public:
    Renderer(
        int width,
        int height,
        const char* title,
        int particle_count,
        std::size_t particle_size,
        std::size_t position_offset,
        std::size_t color_offset);

    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    ~Renderer();

    bool should_close() const;
    void poll_events() const;
    void draw() const;
    float time() const;
    unsigned int vertex_buffer() const;

private:
    RendererState* state_ = nullptr;
};

}

export opengl::Renderer::Renderer(
    int width,
    int height,
    const char* title,
    int particle_count,
    std::size_t particle_size,
    std::size_t position_offset,
    std::size_t color_offset)
{
    state_ = new RendererState{};
    state_->particle_count = particle_count;

    glfwSetErrorCallback([](int error, const char* description) {
        std::fprintf(stderr, "GLFW error %d: %s\n", error, description ? description : "(null)");
    });

#ifdef GLFW_PLATFORM_X11
    glfwInitHint(GLFW_PLATFORM, GLFW_PLATFORM_X11);
#endif

    if (!glfwInit()) {
        die("glfwInit failed");
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_COMPAT_PROFILE);
    glfwWindowHint(GLFW_CONTEXT_CREATION_API, GLFW_NATIVE_CONTEXT_API);

    state_->window = glfwCreateWindow(width, height, title, nullptr, nullptr);
    if (!state_->window) {
        glfwTerminate();
        die("glfwCreateWindow failed");
    }

    glfwMakeContextCurrent(state_->window);
    glfwSwapInterval(1);

#ifdef GLFW_PLATFORM
    std::fprintf(stderr, "GLFW platform: %s\n", glfw_platform_name(glfwGetPlatform()));
#endif

    const GLubyte* gl_version = glGetString(GL_VERSION);
    const GLubyte* gl_renderer = glGetString(GL_RENDERER);
    std::fprintf(
        stderr,
        "OpenGL context: version=%s renderer=%s\n",
        gl_version ? reinterpret_cast<const char*>(gl_version) : "(null)",
        gl_renderer ? reinterpret_cast<const char*>(gl_renderer) : "(null)");

    glewExperimental = GL_TRUE;
    GLenum glew_status = glewInit();
    glGetError();
    if (glew_status == GLEW_ERROR_NO_GLX_DISPLAY) {
        std::fprintf(stderr, "glewInit warning: no GLX display, continuing with existing OpenGL context\n");
    } else if (glew_status != GLEW_OK) {
        std::fprintf(
            stderr,
            "glewInit failed: code=%u message=%s\n",
            glew_status,
            glewGetErrorString(glew_status));
        std::exit(1);
    }

    state_->program = create_program();

    glGenVertexArrays(1, &state_->vao);
    glGenBuffers(1, &state_->vbo);

    glBindVertexArray(state_->vao);
    glBindBuffer(GL_ARRAY_BUFFER, state_->vbo);
    glBufferData(GL_ARRAY_BUFFER, particle_count * particle_size, nullptr, GL_DYNAMIC_DRAW);

    glVertexAttribPointer(
        0,
        2,
        GL_FLOAT,
        GL_FALSE,
        static_cast<GLsizei>(particle_size),
        reinterpret_cast<void*>(position_offset));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(
        1,
        4,
        GL_FLOAT,
        GL_FALSE,
        static_cast<GLsizei>(particle_size),
        reinterpret_cast<void*>(color_offset));
    glEnableVertexAttribArray(1);
}

export opengl::Renderer::~Renderer()
{
    if (!state_) {
        return;
    }

    if (state_->vbo != 0) {
        glDeleteBuffers(1, &state_->vbo);
    }
    if (state_->vao != 0) {
        glDeleteVertexArrays(1, &state_->vao);
    }
    if (state_->program != 0) {
        glDeleteProgram(state_->program);
    }
    if (state_->window) {
        glfwDestroyWindow(state_->window);
    }
    glfwTerminate();

    delete state_;
    state_ = nullptr;
}

export bool opengl::Renderer::should_close() const
{
    return glfwWindowShouldClose(state_->window);
}

export void opengl::Renderer::poll_events() const
{
    glfwPollEvents();
}

export void opengl::Renderer::draw() const
{
    glClearColor(0.02f, 0.03f, 0.04f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glUseProgram(state_->program);
    glBindVertexArray(state_->vao);
    glDrawArrays(GL_POINTS, 0, state_->particle_count);
    glfwSwapBuffers(state_->window);
}

export float opengl::Renderer::time() const
{
    return static_cast<float>(glfwGetTime());
}

export unsigned int opengl::Renderer::vertex_buffer() const
{
    return state_->vbo;
}
