#pragma once

#include <string>

namespace aza {

struct GraphicsCapabilities {
    bool eglAvailable = false;
    bool gles3Available = false;
    std::string vendor;
    std::string renderer;
    std::string version;
};

}
