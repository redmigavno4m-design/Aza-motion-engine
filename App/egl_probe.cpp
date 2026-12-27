#include <EGL/egl.h>
#include <GLES3/gl3.h>

#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <cmath>

static GLuint compileShader(GLenum type, const char* path) {
    std::ifstream file(path);
    if (!file) {
        std::cerr << "Cannot open shader: " << path << '\n';
        return 0;
    }

    std::string source(
        (std::istreambuf_iterator<char>(file)),
        std::istreambuf_iterator<char>()
    );

    GLuint shader = glCreateShader(type);
    const char* ptr = source.c_str();
    glShaderSource(shader, 1, &ptr, nullptr);
    glCompileShader(shader);

    GLint ok = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);

    GLint length = 0;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);

    if (length > 1) {
        std::vector<char> log(length);
        glGetShaderInfoLog(shader, length, nullptr, log.data());
        std::cout << log.data() << '\n';
    }

    if (!ok) {
        glDeleteShader(shader);
        return 0;
    }

    return shader;
}

static GLuint createProgram() {
    GLuint vs = compileShader(
        GL_VERTEX_SHADER,
        "Engine/Renderer/Shaders/sky.vert"
    );

    GLuint fs = compileShader(
        GL_FRAGMENT_SHADER,
        "Engine/Renderer/Shaders/sky.frag"
    );

    if (!vs || !fs) return 0;

    GLuint program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);

    GLint ok = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);

    GLint length = 0;
    glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length);

    if (length > 1) {
        std::vector<char> log(length);
        glGetProgramInfoLog(program, length, nullptr, log.data());
        std::cout << log.data() << '\n';
    }

    glDeleteShader(vs);
    glDeleteShader(fs);

    return ok ? program : 0;
}

static bool savePPM(
    const char* path,
    const std::vector<unsigned char>& pixels,
    int width,
    int height
) {
    std::ofstream out(path, std::ios::binary);
    if (!out) return false;

    out << "P6\n" << width << " " << height << "\n255\n";

    // OpenGL reads pixels from bottom to top.
    for (int y = height - 1; y >= 0; --y) {
        for (int x = 0; x < width; ++x) {
            size_t i = (static_cast<size_t>(y) * width + x) * 4;
            out.write(
                reinterpret_cast<const char*>(&pixels[i]),
                3
            );
        }
    }

    return out.good();
}

int main() {
    constexpr int WIDTH = 720;
    constexpr int HEIGHT = 1280;

    std::cout << "=== AZA MOTION FIRST FRAME ===\n";

    EGLDisplay display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (display == EGL_NO_DISPLAY) {
        std::cerr << "EGL display failed: " << eglGetError() << '\n';
        return 1;
    }

    EGLint major = 0, minor = 0;
    if (!eglInitialize(display, &major, &minor)) {
        std::cerr << "EGL initialize failed\n";
        return 2;
    }

    if (!eglBindAPI(EGL_OPENGL_ES_API)) {
        std::cerr << "EGL API binding failed\n";
        return 3;
    }

    const EGLint configAttrs[] = {
        EGL_SURFACE_TYPE, EGL_PBUFFER_BIT,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
        EGL_RED_SIZE, 8,
        EGL_GREEN_SIZE, 8,
        EGL_BLUE_SIZE, 8,
        EGL_ALPHA_SIZE, 8,
        EGL_NONE
    };

    EGLConfig config = nullptr;
    EGLint count = 0;

    if (!eglChooseConfig(
        display, configAttrs, &config, 1, &count
    ) || count == 0) {
        std::cerr << "No EGL ES3 config\n";
        return 4;
    }

    const EGLint surfaceAttrs[] = {
        EGL_WIDTH, WIDTH,
        EGL_HEIGHT, HEIGHT,
        EGL_NONE
    };

    EGLSurface surface =
        eglCreatePbufferSurface(display, config, surfaceAttrs);

    if (surface == EGL_NO_SURFACE) {
        std::cerr << "Pbuffer creation failed: "
                  << eglGetError() << '\n';
        return 5;
    }

    const EGLint contextAttrs[] = {
        EGL_CONTEXT_CLIENT_VERSION, 3,
        EGL_NONE
    };

    EGLContext context =
        eglCreateContext(display, config, EGL_NO_CONTEXT, contextAttrs);

    if (context == EGL_NO_CONTEXT) {
        std::cerr << "Context creation failed\n";
        return 6;
    }

    if (!eglMakeCurrent(display, surface, surface, context)) {
        std::cerr << "MakeCurrent failed\n";
        return 7;
    }

    std::cout << "GPU: "
        << glGetString(GL_RENDERER) << '\n';

    std::cout << "OpenGL: "
        << glGetString(GL_VERSION) << '\n';

    GLuint program = createProgram();
    if (!program) {
        std::cerr << "Shader program creation failed\n";
        return 8;
    }

    GLuint vao = 0;
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);

    glViewport(0, 0, WIDTH, HEIGHT);
    glUseProgram(program);

    GLint sunLoc = glGetUniformLocation(
        program, "uSunDirection"
    );
    GLint timeLoc = glGetUniformLocation(
        program, "uTime"
    );
    GLint exposureLoc = glGetUniformLocation(
        program, "uExposure"
    );

    if (sunLoc >= 0)
        glUniform3f(sunLoc, 0.35f, 0.16f, 0.92f);

    if (timeLoc >= 0)
        glUniform1f(timeLoc, 0.0f);

    if (exposureLoc >= 0)
        glUniform1f(exposureLoc, 1.0f);

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);

    glDrawArrays(GL_TRIANGLES, 0, 3);
    glFinish();

    GLenum error = glGetError();
    if (error != GL_NO_ERROR) {
        std::cerr << "OpenGL error: 0x"
                  << std::hex << error << '\n';
        return 9;
    }

    std::vector<unsigned char> pixels(
        static_cast<size_t>(WIDTH) * HEIGHT * 4
    );

    glPixelStorei(GL_PACK_ALIGNMENT, 1);

    glReadPixels(
        0, 0, WIDTH, HEIGHT,
        GL_RGBA, GL_UNSIGNED_BYTE,
        pixels.data()
    );

    error = glGetError();
    if (error != GL_NO_ERROR) {
        std::cerr << "ReadPixels error: 0x"
                  << std::hex << error << '\n';
        return 10;
    }

    if (!savePPM("aza_first_frame.ppm",
                 pixels, WIDTH, HEIGHT)) {
        std::cerr << "Cannot save output image\n";
        return 11;
    }

    std::cout << "Resolution: "
              << WIDTH << "x" << HEIGHT << '\n';
    std::cout << "Rendered pixels: "
              << pixels.size() / 4 << '\n';
    std::cout << "Saved: aza_first_frame.ppm\n";
    std::cout << "AZA MOTION FIRST FRAME PASSED\n";

    glDeleteVertexArrays(1, &vao);
    glDeleteProgram(program);

    eglMakeCurrent(
        display, EGL_NO_SURFACE,
        EGL_NO_SURFACE, EGL_NO_CONTEXT
    );

    eglDestroyContext(display, context);
    eglDestroySurface(display, surface);
    eglTerminate(display);

    return 0;
}
