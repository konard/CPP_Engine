#pragma once

#include <memory>

namespace PathTracing {

enum class DenoiserType {
    None,
    Spatial,
    OIDN
};

class DenoiserInterface {
public:
    virtual ~DenoiserInterface() = default;
    
    virtual void initialize(int width, int height) = 0;
    virtual void resize(int width, int height) = 0;
    virtual void denoise(unsigned int input_texture, 
                        unsigned int output_texture, 
                        int iterations = 1) = 0;
    
    virtual DenoiserType get_type() const = 0;
};

std::unique_ptr<DenoiserInterface> create_denoiser(DenoiserType type);

} // namespace PathTracing