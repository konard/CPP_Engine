#pragma once

#include "DenoiserInterface.h"

#ifdef USE_OIDN
#include <OpenImageDenoise/oidn.h>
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
                int iterations) override;
    
    DenoiserType get_type() const override { return DenoiserType::OIDN; }
    
private:
    void create_buffers();
    void cleanup();
    
#ifdef USE_OIDN
    oidn::DeviceRef m_device;
    oidn::FilterRef m_filter;
    
    std::vector<float> m_input_buffer;
    std::vector<float> m_output_buffer;
#endif
    
    int m_width = 0;
    int m_height = 0;
};

} // namespace PathTracing