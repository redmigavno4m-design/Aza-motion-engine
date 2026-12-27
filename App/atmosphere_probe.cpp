#include <EGL/egl.h>
#include <GLES3/gl3.h>

#include <algorithm>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

static std::string readText(const char* path) {
    std::ifstream file(path);
    if (!file) {
        std::cerr << "Cannot open: " << path << '\n';
        return {};
    }
    return {std::istreambuf_iterator<char>(file),
            std::istreambuf_iterator<char>()};
}

static GLuint compileShader(GLenum type, const std::string& source) {
    GLuint shader = glCreateShader(type);
    const char* ptr = source.c_str();

    glShaderSource(shader, 1, &ptr, nullptr);
    glCompileShader(shader);

    GLint ok = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);

    if (!ok) {
        GLint length = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);

        std::vector<char> log(std::max(length, 1));
        glGetShaderInfoLog(shader, length, nullptr, log.data());

        std::cerr << "SHADER ERROR:\n" << log.data() << '\n';
        glDeleteShader(shader);
        return 0;
    }

    return shader;
}

static GLuint createProgram(
    const std::string& vertex,
    const std::string& fragment
) {
    GLuint vs = compileShader(GL_VERTEX_SHADER, vertex);
    GLuint fs = compileShader(GL_FRAGMENT_SHADER, fragment);

    if (!vs || !fs) return 0;

    GLuint program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);

    GLint ok = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);

    if (!ok) {
        GLint length = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length);

        std::vector<char> log(std::max(length, 1));
        glGetProgramInfoLog(program, length, nullptr, log.data());

        std::cerr << "LINK ERROR:\n" << log.data() << '\n';
        glDeleteProgram(program);
        program = 0;
    }

    glDeleteShader(vs);
    glDeleteShader(fs);
    return program;
}

int main() {
    constexpr int WIDTH = 720;
    constexpr int HEIGHT = 1280;

    std::cout << "=== AZA MOTION ATMOSPHERE v0.6.0 ===\n";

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
                         &config, 1, &configCount) ||
        configCount == 0) {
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

    if (surface == EGL_NO_SURFACE ||
        context == EGL_NO_CONTEXT ||
        !eglMakeCurrent(display, surface, surface, context)) {
        std::cerr << "EGL context/surface creation failed\n";
        return 1;
    }

    std::cout << "GPU: " << glGetString(GL_RENDERER) << '\n';
    std::cout << "OpenGL: " << glGetString(GL_VERSION) << '\n';

    const std::string vertex = readText(
        "Engine/Renderer/Atmosphere/atmosphere.vert"
    );

    const std::string fragment = readText(
        "Engine/Renderer/Atmosphere/atmosphere.frag"
    );

    if (vertex.empty() || fragment.empty()) return 1;

    GLuint program = createProgram(vertex, fragment);
    if (!program) return 1;

    GLuint vao = 0;
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);

    glViewport(0, 0, WIDTH, HEIGHT);
    glUseProgram(program);

    glUniform2f(
        glGetUniformLocation(program, "uResolution"),
        float(WIDTH), float(HEIGHT)
    );

    glUniform3f(
        glGetUniformLocation(program, "uSunDirection"),
        0.25f, 0.30f, -0.92f
    );

    glDrawArrays(GL_TRIANGLES, 0, 3);
    glFinish();

    GLenum error = glGetError();
    std::cout << "OpenGL error: " << error << '\n';

    std::vector<unsigned char> pixels(
        WIDTH * HEIGHT * 4
    );

    glReadPixels(
        0, 0, WIDTH, HEIGHT,
        GL_RGBA, GL_UNSIGNED_BYTE,
        pixels.data()
    );

    std::ofstream output("aza_atmosphere.ppm", std::ios::binary);

    if (!output) {
        std::cerr << "Cannot save output image\n";
        return 1;
    }

    output << "P6\n" << WIDTH << " " << HEIGHT << "\n255\n";

    // OpenGL starts at the bottom row; PPM starts at the top.
    for (int y = HEIGHT - 1; y >= 0; --y) {
        for (int x = 0; x < WIDTH; ++x) {
            const size_t index =
                (size_t(y) * WIDTH + x) * 4;

            output.write(
                reinterpret_cast<const char*>(&pixels[index]),
                3
            );
        }
    }

    output.close();

    std::cout << "Resolution: " << WIDTH << "x" << HEIGHT << '\n';
    std::cout << "Saved: aza_atmosphere.ppm\n";

    glDeleteVertexArrays(1, &vao);
    glDeleteProgram(program);

    eglMakeCurrent(
        display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT
    );
    eglDestroyContext(display, context);
    eglDestroySurface(display, surface);
    eglTerminate(display);

    if (error != GL_NO_ERROR) return 1;

    std::cout << "AZA MOTION ATMOSPHERE PASSED\n";
    return 0;
}
