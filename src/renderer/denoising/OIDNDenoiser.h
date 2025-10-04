#pragma once

#include "renderer/denoising/DenoiserInterface.h"
#include <vector>
#include <string>

#ifdef USE_OIDN
#include <OpenImageDenoise/oidn.hpp>
#endif

namespace PathTracing {

class OIDNDenoiser : public DenoiserInterface {
public:
    OIDNDenoiser();
    ~OIDNDenoiser() override;
    
    void initialize(int width, int height) override;
    void resize(int width, int height) override;
    void denoise(unsigned int input_texture, 
                unsigned int output_texture, 
                int quality = 1) override;
    
    DenoiserType get_type() const override { return DenoiserType::OIDN; }

private:
    void cleanup();
    void download_texture_to_buffer(unsigned int texture, float* buffer);
    void upload_buffer_to_texture(const float* buffer, unsigned int texture);
    
    void create_pbos();
    void destroy_pbos();
    void download_texture_async(unsigned int texture);
    void upload_texture_async(unsigned int texture);

private:
    int m_width = 0;
    int m_height = 0;
    
    std::vector<float> m_input_buffer;
    std::vector<float> m_output_buffer;
    
    // PBO for fast GPU<->CPU transfers
    unsigned int m_pbo_download = 0;
    unsigned int m_pbo_upload = 0;
    
#ifdef USE_OIDN
    oidn::DeviceRef m_device;
    oidn::FilterRef m_filter;
#endif
};

} // namespace PathTracing