/**
 * Cystem - Secure Chroot Management System
 * 
 * Main entry point for the CLI application.
 * Implements a secure, reusable way to create and manage persistent
 * Debian chroot environments with SSH and web terminal access.
 * 
 * Features:
 * - Design Patterns: Builder, Factory, Strategy, Singleton, Observer
 * - Security: SSH key authentication, firewall rules, resource limits
 * - Profiles: minimal, standard, secure, development configurations
 * - Event Logging: Comprehensive audit trail
 * 
 * Author: lotuschain
 * Version: 2.0.0
 */

#include <iostream>
#include <string>
#include <cstdlib>
#include <unistd.h>
#include <sys/types.h>

#include "cli/cli.h"
#include "lib/config.h"
#include "lib/observer.h"
#include "lib/builder.h"
#include "lib/factory.h"

using namespace cystem;

// ============================================================================
// Application Information
// ============================================================================

const std::string APP_NAME = "cystem";
const std::string APP_VERSION = "2.0.0";
const std::string APP_DESCRIPTION = "Secure Chroot Management System";

// ============================================================================
// Utility Functions
// ============================================================================

/**
 * Print welcome message
 */
void printWelcome() {
    std::cout << R"(
    ____      _       _   _             
   / ___|___ | | ___ | |_| |__   ___    
  | |  / _ \| |/ _ \| __| '_ \ / _ \   
  | |_| (_) | | (_) | |_| | | | (_) |  
   \____\___/|_|\___/ \__|_| |_|\___/   
                                        
   Secure Chroot Management System
   Version: )" << APP_VERSION << R"(
   
)" << std::endl;
}

/**
 * Print goodbye message
 */
void printGoodbye() {
    std::cout << R"(
   Thank you for using Cystem!
   
)" << std::endl;
}

/**
 * Check if running as root
 */
bool isRoot() {
    return geteuid() == 0;
}

/**
 * Print root warning
 */
void printRootWarning() {
    std::cerr << R"(
   [WARNING] Cystem requires root privileges to:
   - Create chroot environments
   - Mount filesystems
   - Configure system services
   
   Please run with sudo or as root.
   
)" << std::endl;
}

/**
 * Initialize system directories
 */
bool initializeSystem() {
    auto& config_manager = ConfigManager::getInstance();
    
    std::string directories[] = {
        config_manager.getInstancesPath(),
        config_manager.getLogsPath(),
        config_manager.getConfigPath()
    };
    
    for (const auto& dir : directories) {
        try {
            if (!std::filesystem::exists(dir)) {
                std::filesystem::create_directories(dir);
            }
        } catch (const std::exception& e) {
            std::cerr << "Failed to create directory " << dir << ": " << e.what() << std::endl;
            return false;
        }
    }
    
    return true;
}

/**
 * Initialize logging
 */
void initializeLogging() {
    EventLogger::getInstance().initialize();
    EventLogger::getInstance().info("System", "Cystem " APP_VERSION " started");
}

/**
 * Print help hint
 */
void printHelpHint(int exit_code) {
    std::cout << "Run '" << APP_NAME << " help' for usage information." << std::endl;
    std::exit(exit_code);
}

// ============================================================================
// Main Entry Point
// ============================================================================

int main(int argc, char* argv[]) {
    // Print welcome message for help/version commands
    bool show_info = false;
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "-h" || arg == "--help" || arg == "help") {
            show_info = true;
            break;
        }
        if (arg == "-v" || arg == "--version" || arg == "version") {
            show_info = true;
            break;
        }
    }
    
    if (show_info) {
        printWelcome();
    }
    
    // Check for root privileges
    if (!isRoot()) {
        if (argc > 1) {
            std::string command = argv[1];
            if (command != "help" && command != "version" && command != "-h" && 
                command != "--help" && command != "-v" && command != "--version") {
                printRootWarning();
                return 1;
            }
        }
    }
    
    // Initialize system
    if (!initializeSystem()) {
        std::cerr << "Failed to initialize system directories" << std::endl;
        return 1;
    }
    
    // Initialize logging
    initializeLogging();
    
    // Create CLI application
    CLIApplication app(APP_NAME, APP_VERSION);
    
    // Set error callback
    app.setErrorCallback([](const std::string& message) {
        EventLogger::getInstance().error("CLI", message);
    });
    
    // Parse and execute
    CommandResult result = app.parse(argc, argv);
    
    // Print result
    if (result.success) {
        if (!result.message.empty()) {
            std::cout << result.message << std::endl;
        }
    } else {
        std::cerr << "Error: " << result.message << std::endl;
        std::cout << "Run '" << APP_NAME << " help' for usage information." << std::endl;
    }
    
    // Print goodbye
    if (show_info) {
        printGoodbye();
    }
    
    return result.exit_code;
}
