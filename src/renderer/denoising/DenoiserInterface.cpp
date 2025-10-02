#include "DenoiserInterface.h"
#include "SpatialDenoiser.h"
#ifdef ENABLE_OIDN
#include "OIDNDenoiser.h"
#endif
#include "core/Logger.h"

namespace PathTracing {

std::unique_ptr<DenoiserInterface> create_denoiser(DenoiserType type) {
    switch (type) {
        case DenoiserType::Spatial:
            return std::make_unique<SpatialDenoiser>();
            
#ifdef ENABLE_OIDN
        case DenoiserType::OIDN:
            return std::make_unique<OIDNDenoiser>();
#endif
            
        case DenoiserType::None:
        default:
            LOG_WARN("No denoiser selected");
            return nullptr;
    }
}

} // namespace PathTracing