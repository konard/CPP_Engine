#include "core/Application.h"
#include "core/Logger.h"
#include <iostream>

int main() {
    try {
        Logger::init();
        Logger::setLevel(LogLevel::INFO);
        
        LOG_INFO("Starting MiniGPU Engine");
        
        Application app;
        app.run();
        
        LOG_INFO("Engine shutdown complete");
        
        return 0;
    } 
    catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << std::endl;
        LOG_ERROR("Fatal error: {}", e.what());
        return -1;
    }
}