#include "core/Application.h"
#include "core/Logger.h"
#include <iostream>
#include <fstream>

int main() {
    std::ofstream debug_log("debug.txt");
    debug_log << "=== MiniGPU Debug Log ===" << std::endl;
    
    try {
        debug_log << "Step 1: Initializing Logger..." << std::endl;
        std::cout << "Step 1: Initializing Logger..." << std::endl;
        Logger::init();
        LOG_INFO("Starting MiniGPU Engine...");
        
        debug_log << "Step 2: Creating Application..." << std::endl;
        std::cout << "Step 2: Creating Application..." << std::endl;
        Application app;
        
        debug_log << "Step 3: Running Application..." << std::endl;
        std::cout << "Step 3: Running Application..." << std::endl;
        app.run();
        
        debug_log << "Step 4: Shutting down normally..." << std::endl;
        std::cout << "Step 4: Shutting down normally..." << std::endl;
        LOG_INFO("Engine shutdown complete.");
    } catch (const std::exception& e) {
        debug_log << "FATAL ERROR: " << e.what() << std::endl;
        std::cerr << "Fatal error: " << e.what() << std::endl;
        LOG_ERROR("Fatal error: {}", e.what());
        
        debug_log.close();
        std::cin.get(); 
        return -1;
    }
    
    debug_log << "Exit normally" << std::endl;
    debug_log.close();
    return 0;
}