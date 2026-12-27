#include "Engine/Core/Engine.h"
#include <iostream>

int main() {
    aza::Engine engine;
    if (!engine.Initialize()) {
        std::cerr << "AZA MOTION initialization failed\n";
        return 1;
    }

    std::cout << engine.Name() << " v0.1.0\n";
    std::cout << "C++20 core initialized successfully.\n";
    engine.Shutdown();
    return 0;
}
