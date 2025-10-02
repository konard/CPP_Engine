#include "DOFPass.h"
#include "core/Logger.h"

namespace PathTracing {

DOFPass::DOFPass() {
    // TODO: Create quad, load shader
    LOG_INFO("DOFPass created (stub)");
}

DOFPass::~DOFPass() = default;

void DOFPass::initialize(int width, int height) {
    m_width = width;
    m_height = height;
}

void DOFPass::resize(int width, int height) {
    m_width = width;
    m_height = height;
}

void DOFPass::apply(unsigned int input, unsigned int output) {
    // TODO: Implement circle-of-confusion based DOF
    // For now: passthrough
}

} // namespace PathTracing