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
    virtual ~DenoiserInterface();
    
    virtual void initialize(int width, int height) = 0;
    virtual void resize(int width, int height) = 0;
    
    virtual void denoise(unsigned int input_texture, 
                        unsigned int output_texture,
                        int sample_count) = 0;
    
    virtual void set_aux_buffers(unsigned int albedo, 
                                 unsigned int normals,
                                 unsigned int depth) {}
};

std::unique_ptr<DenoiserInterface> create_denoiser(DenoiserType type);

} // namespace PathTracing