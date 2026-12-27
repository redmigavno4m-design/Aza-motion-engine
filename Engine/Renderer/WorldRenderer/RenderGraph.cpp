#include "RenderGraph.h"

#include <algorithm>
#include <unordered_map>

namespace aza {

bool RenderGraph::addPass(RenderPassNode node) {
    if (m_compiled) {
        m_error = "Cannot add pass after compilation";
        return false;
    }

    for (const auto& existing : m_passes) {
        if (existing.pass == node.pass) {
            m_error = "Duplicate render pass: " + node.name;
            return false;
        }
    }

    m_passes.push_back(std::move(node));
    return true;
}

bool RenderGraph::compile() {
    m_order.clear();
    m_error.clear();
    m_compiled = false;

    std::unordered_map<uint8_t, size_t> indices;

    for (size_t i = 0; i < m_passes.size(); ++i) {
        indices[static_cast<uint8_t>(m_passes[i].pass)] = i;
    }

    std::vector<uint8_t> state(m_passes.size(), 0);

    std::function<bool(size_t)> visit =
        [&](size_t index) -> bool {

        if (state[index] == 2)
            return true;

        if (state[index] == 1) {
            m_error = "Circular render dependency";
            return false;
        }

        state[index] = 1;

        for (RenderPass dependency :
             m_passes[index].dependencies) {

            auto it = indices.find(
                static_cast<uint8_t>(dependency)
            );

            if (it == indices.end()) {
                m_error =
                    "Missing dependency for " +
                    m_passes[index].name;
                return false;
            }

            if (!visit(it->second))
                return false;
        }

        state[index] = 2;
        m_order.push_back(index);
        return true;
    };

    for (size_t i = 0; i < m_passes.size(); ++i) {
        if (!visit(i))
            return false;
    }

    m_compiled = true;
    return true;
}

bool RenderGraph::execute() {
    if (!m_compiled && !compile())
        return false;

    m_executed = 0;

    try {
        for (size_t index : m_order) {
            auto& node = m_passes[index];

            if (!node.enabled)
                continue;

            if (node.execute)
                node.execute();

            ++m_executed;
        }
    }
    catch (...) {
        m_error = "Render pass execution failed";
        return false;
    }

    return true;
}

void RenderGraph::clear() {
    m_passes.clear();
    m_order.clear();
    m_error.clear();
    m_executed = 0;
    m_compiled = false;
}

}
