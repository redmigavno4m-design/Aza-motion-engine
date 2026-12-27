#include <EGL/egl.h>
#include <GLES3/gl3.h>

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>

static std::string readFile(const char* path) {
    std::ifstream file(path);
    if (!file) return {};
    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

static GLuint compileShader(GLenum type, const std::string& source) {
    GLuint shader = glCreateShader(type);
    const char* data = source.c_str();
    glShaderSource(shader, 1, &data, nullptr);
    glCompileShader(shader);

    GLint success = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);

    GLint length = 0;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);

    if (length > 1) {
        std::string log(length, '\0');
        glGetShaderInfoLog(shader, length, nullptr, log.data());
        std::cout << "Shader log: " << log << '\n';
    }

    if (!success) {
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

int main() {
    std::cout << "=== AZA MOTION GPU PROBE ===\n";

    EGLDisplay display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (display == EGL_NO_DISPLAY) {
        std::cerr << "FAIL: eglGetDisplay: " << eglGetError() << '\n';
        return 1;
    }

    EGLint major = 0, minor = 0;
    if (!eglInitialize(display, &major, &minor)) {
        std::cerr << "FAIL: eglInitialize: " << eglGetError() << '\n';
        return 2;
    }

    std::cout << "EGL: " << major << "." << minor << '\n';

    if (!eglBindAPI(EGL_OPENGL_ES_API)) {
        std::cerr << "FAIL: eglBindAPI\n";
        eglTerminate(display);
        return 3;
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

    EGLConfig config = nullptr;
    EGLint count = 0;

    if (!eglChooseConfig(display, configAttributes,
                         &config, 1, &count) || count == 0) {
        std::cerr << "FAIL: no ES3 Pbuffer config: "
                  << eglGetError() << '\n';
        eglTerminate(display);
        return 4;
    }

    const EGLint surfaceAttributes[] = {
        EGL_WIDTH, 64,
        EGL_HEIGHT, 64,
        EGL_NONE
    };

    EGLSurface surface =
        eglCreatePbufferSurface(display, config, surfaceAttributes);

    if (surface == EGL_NO_SURFACE) {
        std::cerr << "FAIL: eglCreatePbufferSurface: "
                  << eglGetError() << '\n';
        eglTerminate(display);
        return 5;
    }

    const EGLint contextAttributes[] = {
        EGL_CONTEXT_CLIENT_VERSION, 3,
        EGL_NONE
    };

    EGLContext context =
        eglCreateContext(display, config, EGL_NO_CONTEXT,
                         contextAttributes);

    if (context == EGL_NO_CONTEXT) {
        std::cerr << "FAIL: eglCreateContext: "
                  << eglGetError() << '\n';
        eglDestroySurface(display, surface);
        eglTerminate(display);
        return 6;
    }

    if (!eglMakeCurrent(display, surface, surface, context)) {
        std::cerr << "FAIL: eglMakeCurrent: "
                  << eglGetError() << '\n';
        eglDestroyContext(display, context);
        eglDestroySurface(display, surface);
        eglTerminate(display);
        return 7;
    }

    auto printGL = [](const char* label, GLenum name) {
        const GLubyte* value = glGetString(name);
        std::cout << label << ": "
                  << (value ? reinterpret_cast<const char*>(value)
                            : "unavailable") << '\n';
    };

    printGL("GPU vendor", GL_VENDOR);
    printGL("GPU renderer", GL_RENDERER);
    printGL("OpenGL ES", GL_VERSION);
    printGL("GLSL", GL_SHADING_LANGUAGE_VERSION);

    std::string vertex = readFile(
        "Engine/Renderer/Shaders/sky.vert");
    std::string fragment = readFile(
        "Engine/Renderer/Shaders/sky.frag");

    if (vertex.empty() || fragment.empty()) {
        std::cerr << "FAIL: shader files not found. Run from project root.\n";
        return 8;
    }

    GLuint vs = compileShader(GL_VERTEX_SHADER, vertex);
    GLuint fs = compileShader(GL_FRAGMENT_SHADER, fragment);

    if (!vs || !fs) {
        std::cerr << "FAIL: shader compilation\n";
        return 9;
    }

    std::cout << "SUCCESS: both GLSL shaders compiled.\n";

    glDeleteShader(vs);
    glDeleteShader(fs);

    eglMakeCurrent(display, EGL_NO_SURFACE,
                   EGL_NO_SURFACE, EGL_NO_CONTEXT);
    eglDestroyContext(display, context);
    eglDestroySurface(display, surface);
    eglTerminate(display);

    std::cout << "AZA MOTION GPU PROBE PASSED\n";
    return 0;
}
