#pragma once

#include <memory>

namespace PathTracing {

enum class DenoiserType {
    None,
    Spatial,      // Fast spatial filter (real-time)
    OIDN,         // Intel Open Image Denoise (offline quality)
    OptiX         // NVIDIA OptiX (future GPU denoiser)
};


class DenoiserInterface {
public:
    virtual ~DenoiserInterface() = default;
    
    virtual void initialize(int width, int height) = 0;
    virtual void resize(int width, int height) = 0;
    
    // Denoise: input HDR radiance → output denoised
    virtual void denoise(unsigned int input_texture, 
                        unsigned int output_texture,
                        int sample_count) = 0;
    
    virtual DenoiserType get_type() const = 0;
    
    // Some denoisers need auxiliary buffers (albedo, normals, depth)
    virtual void set_aux_buffers(unsigned int albedo, 
                                unsigned int normals,
                                unsigned int depth) {}
};

// Factory
std::unique_ptr<DenoiserInterface> create_denoiser(DenoiserType type);

} // namespace PathTracing