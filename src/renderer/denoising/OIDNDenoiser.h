#pragma once

#include "DenoiserInterface.h"
#include <vector>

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
    void denoise(unsigned int input_texture, unsigned int output_texture, int quality) override;
    
private:
    void cleanup();
    void download_texture_to_buffer(unsigned int texture, float* buffer);
    void upload_buffer_to_texture(const float* buffer, unsigned int texture);
    
#ifdef USE_OIDN
    oidn::DeviceRef m_device;
    oidn::FilterRef m_filter;
#endif
    
    std::vector<float> m_input_buffer;
    std::vector<float> m_output_buffer;
    
    int m_width = 0;
    int m_height = 0;
};

} // namespace PathTracing