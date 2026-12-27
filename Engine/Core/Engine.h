#pragma once
#include <string_view>

namespace aza {
class Engine {
public:
    bool Initialize() noexcept;
    void Shutdown() noexcept;
    std::string_view Name() const noexcept;
    bool IsInitialized() const noexcept;
private:
    bool initialized_ = false;
};
}
