#pragma once

#include "DenoiserInterface.h"
#include <OpenImageDenoise/oidn.hpp>
#include <vector>

namespace PathTracing {

class OIDNDenoiser : public DenoiserInterface {
public:
    OIDNDenoiser();
    ~OIDNDenoiser() override;
    
    void initialize(int width, int height) override;
    void resize(int width, int height) override;
    
    void denoise(unsigned int input_texture, 
                unsigned int output_texture,
                int sample_count) override;
    
    DenoiserType get_type() const override { return DenoiserType::OIDN; }
    
    void set_aux_buffers(unsigned int albedo, 
                        unsigned int normals,
                        unsigned int depth) override;
    
private:
    void download_texture_to_buffer(unsigned int texture, float* buffer);
    void upload_buffer_to_texture(const float* buffer, unsigned int texture);
    
    oidn::DeviceRef m_device;
    oidn::FilterRef m_filter;
    
    std::vector<float> m_input_buffer;
    std::vector<float> m_output_buffer;
    std::vector<float> m_albedo_buffer;
    std::vector<float> m_normal_buffer;
    
    bool m_has_aux_buffers = false;
    
    int m_width = 0;
    int m_height = 0;
};

} // namespace PathTracing