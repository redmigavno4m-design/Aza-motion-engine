#include "../../Engine/Renderer/WorldRenderer/RenderGraph.h"

#include <iostream>

int main() {
    aza::RenderGraph graph;

    using aza::RenderPass;

    graph.addPass({
        RenderPass::Sky,
        "Sky",
        {},
        [] { std::cout << "Sky OK\n"; }
    });

    graph.addPass({
        RenderPass::OceanGeometry,
        "Ocean",
        {RenderPass::Sky},
        [] { std::cout << "Ocean OK\n"; }
    });

    graph.addPass({
        RenderPass::FinalOutput,
        "Final Output",
        {RenderPass::OceanGeometry},
        [] { std::cout << "Final Output OK\n"; }
    });

    if (!graph.compile()) {
        std::cerr << graph.error() << '\n';
        return 1;
    }

    if (!graph.execute()) {
        std::cerr << graph.error() << '\n';
        return 2;
    }

    if (graph.executedPasses() != 3)
        return 3;

    std::cout << "AZA RENDER GRAPH PASSED\n";
    return 0;
}
