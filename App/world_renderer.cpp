#include <EGL/egl.h>
#include <GLES3/gl3.h>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include <chrono>

static constexpr int WIDTH = 720;
static constexpr int HEIGHT = 1280;

static std::string readFile(const char* path) {
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error(std::string("Cannot open: ") + path);
    }
    return std::string(
        std::istreambuf_iterator<char>(file),
        std::istreambuf_iterator<char>()
    );
}

static GLuint compileShader(GLenum type, const std::string& source) {
    GLuint shader = glCreateShader(type);
    const char* ptr = source.c_str();

    glShaderSource(shader, 1, &ptr, nullptr);
    glCompileShader(shader);

    GLint success = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);

    if (!success) {
        GLint length = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);

        std::vector<char> log(std::max(length, 1));
        glGetShaderInfoLog(shader, length, nullptr, log.data());

        std::cerr << "Shader error:\n" << log.data() << "\n";
        glDeleteShader(shader);
        return 0;
    }

    return shader;
}

static GLuint createProgram() {
    auto vertexSource = readFile("Engine/Renderer/World/world.vert");
    auto fragmentSource = readFile("Engine/Renderer/World/world.frag");

    GLuint vs = compileShader(GL_VERTEX_SHADER, vertexSource);
    GLuint fs = compileShader(GL_FRAGMENT_SHADER, fragmentSource);

    if (!vs || !fs) return 0;

    GLuint program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);

    glDeleteShader(vs);
    glDeleteShader(fs);

    GLint success = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &success);

    if (!success) {
        GLint length = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length);

        std::vector<char> log(std::max(length, 1));
        glGetProgramInfoLog(program, length, nullptr, log.data());

        std::cerr << "Program link error:\n" << log.data() << "\n";
        glDeleteProgram(program);
        return 0;
    }

    return program;
}

int main() {
    std::cout << "=== AZA MOTION ENGINE v0.7 ===\n";

    EGLDisplay display = eglGetDisplay(EGL_DEFAULT_DISPLAY);

    if (display == EGL_NO_DISPLAY ||
        !eglInitialize(display, nullptr, nullptr)) {
        std::cerr << "EGL initialization failed\n";
        return 1;
    }

    const EGLint configAttributes[] = {
        EGL_SURFACE_TYPE, EGL_PBUFFER_BIT,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
        EGL_RED_SIZE, 8,
        EGL_GREEN_SIZE, 8,
        EGL_BLUE_SIZE, 8,
        EGL_ALPHA_SIZE, 8,
        EGL_NONE
    };

    EGLConfig config;
    EGLint configCount = 0;

    if (!eglChooseConfig(display, configAttributes,
                         &config, 1, &configCount) || configCount == 0) {
        std::cerr << "EGL config selection failed\n";
        return 1;
    }

    const EGLint surfaceAttributes[] = {
        EGL_WIDTH, WIDTH,
        EGL_HEIGHT, HEIGHT,
        EGL_NONE
    };

    EGLSurface surface = eglCreatePbufferSurface(
        display, config, surfaceAttributes
    );

    const EGLint contextAttributes[] = {
        EGL_CONTEXT_CLIENT_VERSION, 3,
        EGL_NONE
    };

    EGLContext context = eglCreateContext(
        display, config, EGL_NO_CONTEXT, contextAttributes
    );

    if (surface == EGL_NO_SURFACE || context == EGL_NO_CONTEXT ||
        !eglMakeCurrent(display, surface, surface, context)) {
        std::cerr << "EGL context creation failed\n";
        return 1;
    }

    std::cout << "GPU: " << glGetString(GL_RENDERER) << "\n";
    std::cout << "OpenGL: " << glGetString(GL_VERSION) << "\n";

    GLuint program = 0;

    try {
        program = createProgram();
    } catch (const std::exception& e) {
        std::cerr << e.what() << "\n";
        return 1;
    }

    if (!program) return 1;

    GLuint vao = 0;
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);

    glViewport(0, 0, WIDTH, HEIGHT);
    glUseProgram(program);

    GLint resolutionLoc = glGetUniformLocation(program, "uResolution");
    GLint timeLoc = glGetUniformLocation(program, "uTime");
    GLint sunLoc = glGetUniformLocation(program, "uSunDirection");

    glUniform2f(resolutionLoc, WIDTH, HEIGHT);

    std::vector<unsigned char> pixels(WIDTH * HEIGHT * 4);

    auto start = std::chrono::steady_clock::now();

    const int frames = 60;

    for (int frame = 0; frame < frames; ++frame) {
        float time = frame / 30.0f;

        float sunAngle = 0.35f + std::sin(time * 0.08f) * 0.12f;

        glUniform1f(timeLoc, time);
        glUniform3f(
            sunLoc,
            std::cos(sunAngle),
            std::sin(sunAngle),
            0.25f
        );

        glDrawArrays(GL_TRIANGLES, 0, 3);
        glFinish();
    }

    glReadPixels(
        0, 0, WIDTH, HEIGHT,
        GL_RGBA, GL_UNSIGNED_BYTE, pixels.data()
    );

    GLenum error = glGetError();

    std::ofstream image("aza_world_v07.ppm", std::ios::binary);

    image << "P6\n" << WIDTH << " " << HEIGHT << "\n255\n";

    for (int y = HEIGHT - 1; y >= 0; --y) {
        for (int x = 0; x < WIDTH; ++x) {
            size_t i = (size_t(y) * WIDTH + x) * 4;
            image.write(
                reinterpret_cast<const char*>(&pixels[i]),
                3
            );
        }
    }

    image.close();

    auto end = std::chrono::steady_clock::now();

    double seconds = std::chrono::duration<double>(end - start).count();
    double fps = frames / seconds;

    std::cout << "Resolution: " << WIDTH << "x" << HEIGHT << "\n";
    std::cout << "Frames rendered: " << frames << "\n";
    std::cout << "Benchmark FPS: " << fps << "\n";
    std::cout << "OpenGL error: " << error << "\n";
    std::cout << "Saved: aza_world_v07.ppm\n";

    glDeleteVertexArrays(1, &vao);
    glDeleteProgram(program);

    eglMakeCurrent(
        display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT
    );
    eglDestroyContext(display, context);
    eglDestroySurface(display, surface);
    eglTerminate(display);

    if (error != GL_NO_ERROR) return 1;

    std::cout << "AZA WORLD RENDERER v0.7 PASSED\n";
    return 0;
}
