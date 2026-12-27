#include <EGL/egl.h>
#include <GLES3/gl3.h>

#include <array>
#include <vector>
#include <fstream>
#include <iostream>
#include <string>
#include <cmath>
#include <chrono>
#include <algorithm>

constexpr int W = 720;
constexpr int H = 1280;
constexpr float PI = 3.14159265359f;

using Mat = std::array<float, 16>;

Mat identity() {
    Mat m{};
    m[0] = m[5] = m[10] = m[15] = 1.0f;
    return m;
}

Mat multiply(const Mat& a, const Mat& b) {
    Mat r{};
    for (int c = 0; c < 4; ++c)
        for (int row = 0; row < 4; ++row)
            for (int k = 0; k < 4; ++k)
                r[c*4+row] += a[k*4+row] * b[c*4+k];
    return r;
}

Mat perspective(float fov, float aspect, float nearZ, float farZ) {
    Mat m{};
    float f = 1.0f / std::tan(fov * 0.5f);
    m[0] = f / aspect;
    m[5] = f;
    m[10] = (farZ + nearZ) / (nearZ - farZ);
    m[11] = -1.0f;
    m[14] = (2.0f * farZ * nearZ) / (nearZ - farZ);
    return m;
}

Mat translation(float x, float y, float z) {
    Mat m = identity();
    m[12] = x;
    m[13] = y;
    m[14] = z;
    return m;
}

Mat rotationY(float a) {
    Mat m = identity();
    m[0] = std::cos(a);
    m[2] = -std::sin(a);
    m[8] = std::sin(a);
    m[10] = std::cos(a);
    return m;
}

Mat rotationX(float a) {
    Mat m = identity();
    m[5] = std::cos(a);
    m[6] = std::sin(a);
    m[9] = -std::sin(a);
    m[10] = std::cos(a);
    return m;
}

std::string readText(const char* path) {
    std::ifstream f(path);
    return {std::istreambuf_iterator<char>(f),
            std::istreambuf_iterator<char>()};
}

GLuint shader(GLenum type, const char* path) {
    std::string source = readText(path);
    if (source.empty()) return 0;

    GLuint s = glCreateShader(type);
    const char* p = source.c_str();
    glShaderSource(s, 1, &p, nullptr);
    glCompileShader(s);

    GLint ok = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);

    if (!ok) {
        GLint n = 0;
        glGetShaderiv(s, GL_INFO_LOG_LENGTH, &n);
        std::vector<char> log(std::max(n, 1));
        glGetShaderInfoLog(s, n, nullptr, log.data());
        std::cerr << "Shader error: " << log.data() << '\n';
        glDeleteShader(s);
        return 0;
    }
    return s;
}

GLuint createProgram() {
    GLuint vs = shader(GL_VERTEX_SHADER,
                       "Engine/Renderer/3D/cube.vert");
    GLuint fs = shader(GL_FRAGMENT_SHADER,
                       "Engine/Renderer/3D/cube.frag");
    if (!vs || !fs) return 0;

    GLuint p = glCreateProgram();
    glAttachShader(p, vs);
    glAttachShader(p, fs);
    glLinkProgram(p);

    GLint ok = 0;
    glGetProgramiv(p, GL_LINK_STATUS, &ok);

    if (!ok) {
        GLint n = 0;
        glGetProgramiv(p, GL_INFO_LOG_LENGTH, &n);
        std::vector<char> log(std::max(n, 1));
        glGetProgramInfoLog(p, n, nullptr, log.data());
        std::cerr << "Link error: " << log.data() << '\n';
    }

    glDeleteShader(vs);
    glDeleteShader(fs);
    return ok ? p : 0;
}

bool savePPM(const char* path,
             const std::vector<unsigned char>& pixels) {
    std::ofstream f(path, std::ios::binary);
    if (!f) return false;
    f << "P6\n" << W << " " << H << "\n255\n";

    for (int y = H-1; y >= 0; --y)
        for (int x = 0; x < W; ++x) {
            size_t i = (static_cast<size_t>(y)*W+x)*4;
            f.write(reinterpret_cast<const char*>(&pixels[i]), 3);
        }
    return f.good();
}

int main() {
    std::cout << "=== AZA MOTION 3D SCENE ===\n";

    EGLDisplay d = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    EGLint major = 0, minor = 0;

    if (d == EGL_NO_DISPLAY || !eglInitialize(d, &major, &minor)) {
        std::cerr << "EGL initialization failed\n";
        return 1;
    }

    eglBindAPI(EGL_OPENGL_ES_API);

    const EGLint ca[] = {
        EGL_SURFACE_TYPE, EGL_PBUFFER_BIT,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8,
        EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
        EGL_DEPTH_SIZE, 24, EGL_NONE
    };

    EGLConfig config{};
    EGLint count = 0;
    if (!eglChooseConfig(d, ca, &config, 1, &count) || !count) {
        std::cerr << "EGL config unavailable\n";
        return 2;
    }

    const EGLint pa[] = {
        EGL_WIDTH, W, EGL_HEIGHT, H, EGL_NONE
    };
    EGLSurface surface = eglCreatePbufferSurface(d, config, pa);
    if (surface == EGL_NO_SURFACE) {
        std::cerr << "Pbuffer failed: " << eglGetError() << '\n';
        return 3;
    }

    const EGLint xa[] = {
        EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE
    };
    EGLContext context =
        eglCreateContext(d, config, EGL_NO_CONTEXT, xa);

    if (context == EGL_NO_CONTEXT ||
        !eglMakeCurrent(d, surface, surface, context)) {
        std::cerr << "EGL context failed\n";
        return 4;
    }

    std::cout << "GPU: " << glGetString(GL_RENDERER) << '\n';
    std::cout << "GL: " << glGetString(GL_VERSION) << '\n';

    GLuint program = createProgram();
    if (!program) return 5;

    // Cube: position + normal, 36 vertices.
    const float vertices[] = {
        // Front
        -1,-1, 1,  0,0,1,  1,-1,1,  0,0,1,  1,1,1,  0,0,1,
        -1,-1, 1,  0,0,1,  1,1,1,  0,0,1, -1,1,1,  0,0,1,
        // Back
        1,-1,-1,  0,0,-1, -1,-1,-1, 0,0,-1, -1,1,-1, 0,0,-1,
        1,-1,-1,  0,0,-1, -1,1,-1, 0,0,-1, 1,1,-1,  0,0,-1,
        // Right
        1,-1,1,   1,0,0,  1,-1,-1,  1,0,0,  1,1,-1,  1,0,0,
        1,-1,1,   1,0,0,  1,1,-1,   1,0,0,  1,1,1,   1,0,0,
        // Left
        -1,-1,-1, -1,0,0, -1,-1,1, -1,0,0, -1,1,1, -1,0,0,
        -1,-1,-1, -1,0,0, -1,1,1, -1,0,0, -1,1,-1,-1,0,0,
        // Top
        -1,1,1,   0,1,0,  1,1,1,   0,1,0,  1,1,-1,  0,1,0,
        -1,1,1,   0,1,0,  1,1,-1,  0,1,0, -1,1,-1, 0,1,0,
        // Bottom
        -1,-1,-1, 0,-1,0, 1,-1,-1, 0,-1,0, 1,-1,1, 0,-1,0,
        -1,-1,-1, 0,-1,0, 1,-1,1,  0,-1,0, -1,-1,1,0,-1,0
    };

    GLuint vao, vbo;
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices),
                 vertices, GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE,
                          6*sizeof(float), nullptr);

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE,
                          6*sizeof(float),
                          reinterpret_cast<void*>(3*sizeof(float)));

    glUseProgram(program);

    GLint mvpLoc = glGetUniformLocation(program, "uMVP");
    GLint modelLoc = glGetUniformLocation(program, "uModel");
    GLint cameraLoc = glGetUniformLocation(program, "uCamera");
    GLint timeLoc = glGetUniformLocation(program, "uTime");

    Mat projection = perspective(
        60.0f * PI / 180.0f,
        static_cast<float>(W)/H, 0.1f, 100.0f
    );

    Mat view = translation(0, 0, -4.5f);

    glViewport(0, 0, W, H);
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);

    std::vector<unsigned char> pixels(
        static_cast<size_t>(W)*H*4
    );

    constexpr int FRAMES = 120;
    auto start = std::chrono::steady_clock::now();

    for (int frame = 0; frame < FRAMES; ++frame) {
        float t = frame / 60.0f;

        Mat model = multiply(
            rotationY(t),
            rotationX(t * 0.65f)
        );

        Mat mvp = multiply(projection, multiply(view, model));

        glClearColor(0.025f, 0.045f, 0.085f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUseProgram(program);
        glUniformMatrix4fv(mvpLoc, 1, GL_FALSE, mvp.data());
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, model.data());
        glUniform3f(cameraLoc, 0, 0, 4.5f);
        glUniform1f(timeLoc, t);

        glBindVertexArray(vao);
        glDrawArrays(GL_TRIANGLES, 0, 36);
    }

    glFinish();

    auto finish = std::chrono::steady_clock::now();
    double seconds =
        std::chrono::duration<double>(finish-start).count();

    glReadPixels(0, 0, W, H, GL_RGBA,
                 GL_UNSIGNED_BYTE, pixels.data());

    GLenum error = glGetError();

    bool saved = error == GL_NO_ERROR &&
                 savePPM("aza_3d_scene.ppm", pixels);

    std::cout << "Resolution: " << W << "x" << H << '\n';
    std::cout << "Frames: " << FRAMES << '\n';
    std::cout << "Render benchmark FPS: "
              << (seconds > 0 ? FRAMES/seconds : 0) << '\n';
    std::cout << "OpenGL error: " << error << '\n';

    glDeleteBuffers(1, &vbo);
    glDeleteVertexArrays(1, &vao);
    glDeleteProgram(program);

    eglMakeCurrent(d, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
    eglDestroyContext(d, context);
    eglDestroySurface(d, surface);
    eglTerminate(d);

    if (!saved) {
        std::cerr << "3D scene failed\n";
        return 6;
    }

    std::cout << "Saved: aza_3d_scene.ppm\n";
    std::cout << "AZA MOTION 3D SCENE PASSED\n";
    return 0;
}
