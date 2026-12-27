#include "Engine/Core/Engine.h"

namespace aza {
bool Engine::Initialize() noexcept {
    initialized_ = true;
    return initialized_;
}
void Engine::Shutdown() noexcept {
    initialized_ = false;
}
std::string_view Engine::Name() const noexcept {
    return "AZA MOTION ENGINE";
}
bool Engine::IsInitialized() const noexcept {
    return initialized_;
}
}
