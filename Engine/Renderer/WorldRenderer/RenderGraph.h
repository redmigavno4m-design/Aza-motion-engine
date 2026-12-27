#pragma once

#include "RenderPipeline.h"

#include <functional>
#include <string>
#include <vector>
#include <cstdint>

namespace aza {

struct RenderPassNode {
    RenderPass pass;
    std::string name;
    std::vector<RenderPass> dependencies;
    std::function<void()> execute;
    bool enabled = true;
};

class RenderGraph {
public:
    bool addPass(RenderPassNode node);
    bool compile();
    bool execute();

    void clear();

    const std::vector<RenderPassNode>& passes() const {
        return m_passes;
    }

    const std::string& error() const {
        return m_error;
    }

    uint32_t executedPasses() const {
        return m_executed;
    }

private:
    std::vector<RenderPassNode> m_passes;
    std::vector<size_t> m_order;
    std::string m_error;
    uint32_t m_executed = 0;
    bool m_compiled = false;
};

}
