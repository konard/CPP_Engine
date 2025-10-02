#include "renderer/denoising/DenoiserInterface.h"
#include "renderer/denoising/OIDNDenoiser.h"
#include "renderer/denoising/SpatialDenoiser.h"
#include "core/Logger.h"

namespace PathTracing {

DenoiserInterface::~DenoiserInterface() = default;

std::unique_ptr<DenoiserInterface> create_denoiser(DenoiserType type) {
    switch (type) {
        case DenoiserType::OIDN:
            LOG_INFO("Creating OIDN denoiser");
            return std::make_unique<OIDNDenoiser>();
        
        case DenoiserType::Spatial:
            LOG_INFO("Creating spatial denoiser");
            return std::make_unique<SpatialDenoiser>();
        
        case DenoiserType::None:
        default:
            LOG_INFO("No denoiser");
            return nullptr;
    }
}

} // namespace PathTracing

