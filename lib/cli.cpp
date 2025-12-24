#include "cli.h"
#include "../lib/config.h"
#include "../lib/builder.h"
#include "../lib/factory.h"
#include "../lib/observer.h"
#include <iostream>
#include <algorithm>
#include <filesystem>

namespace cystem {

// ============================================================================
// ICommand Implementation
// ============================================================================

std::vector<Argument> ICommand::getArguments() const {
    return {};
}

std::vector<Option> ICommand::getOptions() const {
    return {};
}

bool ICommand::validate(const std::vector<std::string>& args) {
    auto arguments = getArguments();
    
    if (args.size() < arguments.size()) {
        std::cerr << "Missing required arguments" << std::endl;
        return false;
    }
    
    for (size_t i = 0; i < arguments.size() && i < args.size(); i++) {
        const auto& arg = arguments[i];
        if (arg.validator && !arg.validator(args[i])) {
            std::cerr << "Invalid value for argument: " << arg.name << std::endl;
            return false;
        }
    }
    
    return true;
}

void ICommand::printHelp() const {
    std::cout << "\nUsage: " << getUsage() << "\n" << std::endl;
    std::cout << getDescription() << "\n" << std::endl;
    
    auto arguments = getArguments();
    if (!arguments.empty()) {
        std::cout << "Arguments:" << std::endl;
        for (const auto& arg : arguments) {
            std::cout << "  " << arg.name << "\t\t" << arg.description;
            if (!arg.default_value.empty()) {
                std::cout << " (default: " << arg.default_value << ")";
            }
            if (arg.required) {
                std::cout << " [required]";
            }
            std::cout << std::endl;
        }
        std::cout << std::endl;
    }
    
    auto options = getOptions();
    if (!options.empty()) {
        std::cout << "Options:" << std::endl;
        for (const auto& opt : options) {
            std::cout << "  " << opt.short_name << ", " << opt.name;
            if (opt.has_value) {
                std::cout << " <value>";
            }
            std::cout << "\t\t" << opt.description << std::endl;
        }
        std::cout << std::endl;
    }
}

void ICommand::printUsage() const {
    std::cout << "Usage: " << getUsage() << std::endl;
}

// ============================================================================
// BuildCommand Implementation
// ============================================================================

std::string BuildCommand::getName() const {
    return "build";
}

std::string BuildCommand::getDescription() const {
    return "Create a new chroot environment with specified profile.";
}

std::string BuildCommand::getUsage() const {
    return "cystem build <instance_name> [--profile <name>] [--ssh-key <key>]";
}

std::vector<Argument> BuildCommand::getArguments() const {
    return {
        Argument("instance_name", "instance", "Name of the chroot instance", true)
    };
}

std::vector<Option> BuildCommand::getOptions() const {
    return {
        Option("profile", "p", "Configuration profile to use", true),
        Option("ssh-key", "k", "SSH public key for authentication", true),
        Option("packages", "m", "Additional packages to install", true),
        Option("force", "f", "Force rebuild if instance exists", false)
    };
}

CommandResult BuildCommand::execute(const std::vector<std::string>& args,
                                    const std::map<std::string, std::string>& options) {
    
    if (args.empty()) {
        return CommandResult::failure("Instance name is required", 1);
    }
    
    std::string instance_name = args[0];
    
    // Get profile
    std::string profile_name = "standard";
    auto profile_option = options.find("profile");
    if (profile_option != options.end()) {
        profile_name = profile_option->second;
    }
    
    // Create builder
    auto builder = createDefaultBuilder(instance_name);
    
    // Apply profile
    auto& factory = ProfileFactory::getInstance();
    auto profile = factory.create(profile_name);
    
    if (!profile) {
        return CommandResult::failure("Unknown profile: " + profile_name, 2);
    }
    
    profile->apply(*builder);
    
    // Check for SSH key
    auto ssh_key_option = options.find("ssh-key");
    if (ssh_key_option != options.end()) {
        auto config = builder->getContext()->getChrootConfig();
        config.ssh_public_key = ssh_key_option->second;
        builder->withChrootConfig(config);
    }
    
    // Log build start
    EventLogger::getInstance().buildStarted(instance_name);
    
    // Build
    if (!builder->build()) {
        EventLogger::getInstance().buildFailed(instance_name, builder->getLastError());
        return CommandResult::failure("Build failed: " + builder->getLastError(), 3);
    }
    
    EventLogger::getInstance().buildCompleted(instance_name);
    
    return CommandResult::success("Instance '" + instance_name + "' created successfully");
}

// ============================================================================
// StartCommand Implementation
// ============================================================================

std::string StartCommand::getName() const {
    return "start";
}

std::string StartCommand::getDescription() const {
    return "Start services (SSH, web terminal) in the chroot environment.";
}

std::string StartCommand::getUsage() const {
    return "cystem start <instance_name> [--ssh] [--web]";
}

std::vector<Argument> StartCommand::getArguments() const {
    return {
        Argument("instance_name", "instance", "Name of the chroot instance", true)
    };
}

std::vector<Option> StartCommand::getOptions() const {
    return {
        Option("ssh", "s", "Start SSH server", false),
        Option("web", "w", "Start web terminal", false),
        Option("port", "p", "Custom SSH port", true)
    };
}

CommandResult StartCommand::execute(const std::vector<std::string>& args,
                                    const std::map<std::string, std::string>& options) {
    
    if (args.empty()) {
        return CommandResult::failure("Instance name is required", 1);
    }
    
    std::string instance_name = args[0];
    
    // Check if instance exists
    auto& config_manager = ConfigManager::getInstance();
    std::string instance_path = config_manager.getInstancesPath() + "/" + instance_name;
    
    if (!std::filesystem::exists(instance_path)) {
        return CommandResult::failure("Instance not found: " + instance_name, 2);
    }
    
    bool start_ssh = true;
    bool start_web = false;
    
    auto ssh_option = options.find("ssh");
    if (ssh_option != options.end() && ssh_option->second == "false") {
        start_ssh = false;
    }
    
    auto web_option = options.find("web");
    if (web_option != options.end() && web_option->second == "true") {
        start_web = true;
    }
    
    // Mount filesystems
    MountManager mount_manager;
    std::string rootfs_path = instance_path + "/rootfs";
    
    if (start_ssh || start_web) {
        mount_manager.mountProc(rootfs_path);
        mount_manager.mountSys(rootfs_path);
        mount_manager.mountDev(rootfs_path);
    }
    
    // Start SSH
    if (start_ssh) {
        std::cout << "Starting SSH server..." << std::endl;
        std::string sshd_path = rootfs_path + "/usr/sbin/sshd";
        
        if (!std::filesystem::exists(sshd_path)) {
            return CommandResult::failure("SSH server not installed", 3);
        }
        
        // Read config for port
        std::string port = "2222";
        auto port_option = options.find("port");
        if (port_option != options.end()) {
            port = port_option->second;
        }
        
        std::string command = "chroot " + rootfs_path + " /usr/sbin/sshd -p " + port;
        int result = system(command.c_str());
        
        if (result != 0) {
            EventLogger::getInstance().serviceFailed("sshd", "Failed to start");
            return CommandResult::failure("Failed to start SSH server", 4);
        }
        
        EventLogger::getInstance().serviceStarted("sshd");
        std::cout << "SSH server started on port " << port << std::endl;
    }
    
    // Start web terminal
    if (start_web) {
        std::cout << "Starting web terminal..." << std::endl;
        
        // Check if ttyd is installed
        std::string ttyd_path = rootfs_path + "/usr/bin/ttyd";
        if (!std::filesystem::exists(ttyd_path)) {
            std::cout << "Warning: ttyd not installed, web terminal unavailable" << std::endl;
        } else {
            // In production, this would start ttyd as a background process
            std::cout << "Web terminal can be started with: ttyd -p 8080 /bin/bash" << std::endl;
        }
    }
    
    return CommandResult::success("Services started for instance: " + instance_name);
}

// ============================================================================
// StopCommand Implementation
// ============================================================================

std::string StopCommand::getName() const {
    return "stop";
}

std::string StopCommand::getDescription() const {
    return "Stop all services and unmount filesystems.";
}

std::string StopCommand::getUsage() const {
    return "cystem stop <instance_name>";
}

std::vector<Argument> StopCommand::getArguments() const {
    return {
        Argument("instance_name", "instance", "Name of the chroot instance", true)
    };
}

CommandResult StopCommand::execute(const std::vector<std::string>& args,
                                   const std::map<std::string, std::string>& options) {
    
    if (args.empty()) {
        return CommandResult::failure("Instance name is required", 1);
    }
    
    std::string instance_name = args[0];
    
    auto& config_manager = ConfigManager::getInstance();
    std::string instance_path = config_manager.getInstancesPath() + "/" + instance_name;
    std::string rootfs_path = instance_path + "/rootfs";
    
    if (!std::filesystem::exists(instance_path)) {
        return CommandResult::failure("Instance not found: " + instance_name, 2);
    }
    
    // Stop SSH
    std::cout << "Stopping SSH server..." << std::endl;
    std::string kill_cmd = "pkill -f 'sshd.*" + rootfs_path + "' 2>/dev/null";
    system(kill_cmd.c_str());
    
    // Unmount filesystems
    MountManager mount_manager;
    
    const std::vector<std::string> mount_points = {
        rootfs_path + "/proc",
        rootfs_path + "/sys",
        rootfs_path + "/dev"
    };
    
    for (const auto& mount_point : mount_points) {
        if (mount_manager.isMounted(mount_point)) {
            mount_manager.unmount(mount_point);
        }
    }
    
    EventLogger::getInstance().serviceStopped(instance_name);
    
    return CommandResult::success("Instance " + instance_name + " stopped");
}

// ============================================================================
// StatusCommand Implementation
// ============================================================================

std::string StatusCommand::getName() const {
    return "status";
}

std::string StatusCommand::getDescription() const {
    return "Show status of the chroot environment.";
}

std::string StatusCommand::getUsage() const {
    return "cystem status [instance_name]";
}

CommandResult StatusCommand::execute(const std::vector<std::string>& args,
                                     const std::map<std::string, std::string>& options) {
    
    std::string instance_name;
    if (!args.empty()) {
        instance_name = args[0];
    }
    
    auto& config_manager = ConfigManager::getInstance();
    std::string instances_path = config_manager.getInstancesPath();
    
    if (!instance_name.empty()) {
        // Show status for specific instance
        std::string instance_path = instances_path + "/" + instance_name;
        
        if (!std::filesystem::exists(instance_path)) {
            return CommandResult::failure("Instance not found: " + instance_name, 1);
        }
        
        std::cout << "\nInstance: " << instance_name << std::endl;
        std::cout << "  Path: " << instance_path << std::endl;
        
        std::string build_info_path = instance_path + "/config/build_info.json";
        if (std::filesystem::exists(build_info_path)) {
            std::cout << "  Build info: available" << std::endl;
        }
        
        // Check mounts
        MountManager mount_manager;
        std::string rootfs_path = instance_path + "/rootfs";
        
        std::cout << "  Mounts:" << std::endl;
        bool any_mounted = false;
        for (const auto& mp : {"/proc", "/sys", "/dev"}) {
            std::string path = rootfs_path + mp;
            if (mount_manager.isMounted(path)) {
                std::cout << "    " << mp << " [mounted]" << std::endl;
                any_mounted = true;
            }
        }
        if (!any_mounted) {
            std::cout << "    (none)" << std::endl;
        }
        
    } else {
        // Show all instances
        std::cout << "\nInstances:" << std::endl;
        
        if (!std::filesystem::exists(instances_path)) {
            std::cout << "  (no instances directory)" << std::endl;
            return CommandResult::success();
        }
        
        bool found_any = false;
        for (const auto& entry : std::filesystem::directory_iterator(instances_path)) {
            if (entry.is_directory()) {
                found_any = true;
                std::cout << "  - " << entry.path().filename().string() << std::endl;
            }
        }
        
        if (!found_any) {
            std::cout << "  (no instances)" << std::endl;
        }
    }
    
    std::cout << std::endl;
    
    return CommandResult::success();
}

// ============================================================================
// ListCommand Implementation
// ============================================================================

std::string ListCommand::getName() const {
    return "list";
}

std::string ListCommand::getDescription() const {
    return "List all available instances and profiles.";
}

std::string ListCommand::getUsage() const {
    return "cystem list [--instances] [--profiles]";
}

CommandResult ListCommand::execute(const std::vector<std::string>& args,
                                   const std::map<std::string, std::string>& options) {
    
    bool show_instances = true;
    bool show_profiles = true;
    
    auto inst_option = options.find("instances");
    if (inst_option != options.end() && inst_option->second == "false") {
        show_instances = false;
    }
    
    auto prof_option = options.find("profiles");
    if (prof_option != options.end() && prof_option->second == "false") {
        show_profiles = false;
    }
    
    if (show_profiles) {
        std::cout << "\nAvailable Profiles:" << std::endl;
        
        auto& factory = ProfileFactory::getInstance();
        auto profiles = factory.getAvailableProfiles();
        
        for (const auto& profile_name : profiles) {
            auto profile = factory.create(profile_name);
            if (profile) {
                std::cout << "  " << profile_name << "\t\t" << profile->getDescription() << std::endl;
            }
        }
        std::cout << std::endl;
    }
    
    if (show_instances) {
        std::cout << "Instances:" << std::endl;
        
        auto& config_manager = ConfigManager::getInstance();
        std::string instances_path = config_manager.getInstancesPath();
        
        if (!std::filesystem::exists(instances_path)) {
            std::cout << "  (no instances directory)" << std::endl;
        } else {
            bool found_any = false;
            for (const auto& entry : std::filesystem::directory_iterator(instances_path)) {
                if (entry.is_directory()) {
                    found_any = true;
                    std::cout << "  - " << entry.path().filename().string() << std::endl;
                }
            }
            
            if (!found_any) {
                std::cout << "  (no instances)" << std::endl;
            }
        }
        std::cout << std::endl;
    }
    
    return CommandResult::success();
}

// ============================================================================
// DeleteCommand Implementation
// ============================================================================

std::string DeleteCommand::getName() const {
    return "delete";
}

std::string DeleteCommand::getDescription() const {
    return "Delete a chroot environment.";
}

std::string DeleteCommand::getUsage() const {
    return "cystem delete <instance_name> [--force]";
}

std::vector<Argument> DeleteCommand::getArguments() const {
    return {
        Argument("instance_name", "instance", "Name of the chroot instance", true)
    };
}

std::vector<Option> DeleteCommand::getOptions() const {
    return {
        Option("force", "f", "Force deletion without confirmation", false)
    };
}

CommandResult DeleteCommand::execute(const std::vector<std::string>& args,
                                     const std::map<std::string, std::string>& options) {
    
    if (args.empty()) {
        return CommandResult::failure("Instance name is required", 1);
    }
    
    std::string instance_name = args[0];
    
    auto& config_manager = ConfigManager::getInstance();
    std::string instance_path = config_manager.getInstancesPath() + "/" + instance_name;
    
    if (!std::filesystem::exists(instance_path)) {
        return CommandResult::failure("Instance not found: " + instance_name, 2);
    }
    
    // Check for force flag
    bool force = false;
    auto force_option = options.find("force");
    if (force_option != options.end() && force_option->second == "true") {
        force = true;
    }
    
    // Confirmation
    if (!force) {
        std::cout << "Are you sure you want to delete instance '" << instance_name << "'? [y/N] ";
        std::string response;
        std::getline(std::cin, response);
        
        if (response != "y" && response != "Y") {
            return CommandResult::failure("Deletion cancelled", 3);
        }
    }
    
    // Stop services first
    std::cout << "Stopping services..." << std::endl;
    StopCommand stop_cmd;
    stop_cmd.execute({instance_name}, {});
    
    // Unmount filesystems
    MountManager mount_manager;
    std::string rootfs_path = instance_path + "/rootfs";
    
    for (const auto& mp : {"/proc", "/sys", "/dev"}) {
        std::string path = rootfs_path + mp;
        if (mount_manager.isMounted(path)) {
            mount_manager.lazyUnmount(path);
        }
    }
    
    // Delete directory
    try {
        std::filesystem::remove_all(instance_path);
        std::cout << "Instance '" << instance_name << "' deleted successfully" << std::endl;
        return CommandResult::success();
    } catch (const std::exception& e) {
        return CommandResult::failure("Failed to delete instance: " + std::string(e.what()), 4);
    }
}

// ============================================================================
// ProfileCommand Implementation
// ============================================================================

std::string ProfileCommand::getName() const {
    return "profile";
}

std::string ProfileCommand::getDescription() const {
    return "Show available configuration profiles.";
}

std::string ProfileCommand::getUsage() const {
    return "cystem profile [list|show <name>]";
}

CommandResult ProfileCommand::execute(const std::vector<std::string>& args,
                                      const std::map<std::string, std::string>& options) {
    
    auto& factory = ProfileFactory::getInstance();
    
    if (args.empty() || args[0] == "list") {
        std::cout << "\nAvailable Profiles:" << std::endl;
        
        auto profiles = factory.getAvailableProfiles();
        
        for (const auto& profile_name : profiles) {
            auto profile = factory.create(profile_name);
            if (profile) {
                std::cout << "  " << profile_name << "\t\t" << profile->getDescription() << std::endl;
            }
        }
        
        std::cout << std::endl;
        return CommandResult::success();
    }
    
    if (args[0] == "show" && args.size() > 1) {
        std::string profile_name = args[1];
        auto profile = factory.create(profile_name);
        
        if (!profile) {
            return CommandResult::failure("Unknown profile: " + profile_name, 1);
        }
        
        std::cout << "\nProfile: " << profile_name << std::endl;
        std::cout << "  Description: " << profile->getDescription() << std::endl;
        std::cout << "  Required packages: ";
        
        auto pkgs = profile->getRequiredPackages();
        if (pkgs.empty()) {
            std::cout << "(none)" << std::endl;
        } else {
            for (size_t i = 0; i < pkgs.size(); i++) {
                std::cout << pkgs[i];
                if (i < pkgs.size() - 1) std::cout << ", ";
            }
            std::cout << std::endl;
        }
        
        auto chroot_config = profile->getChrootConfig();
        std::cout << "  Distribution: " << chroot_config.distribution << std::endl;
        std::cout << "  Architecture: " << chroot_config.architecture << std::endl;
        
        auto security_config = profile->getSecurityConfig();
        std::cout << "  SSH Port: " << security_config.ssh_port << std::endl;
        std::cout << "  Web Port: " << security_config.web_port << std::endl;
        std::cout << "  Firewall: " << (security_config.use_ufw ? "enabled" : "disabled") << std::endl;
        
        std::cout << std::endl;
        return CommandResult::success();
    }
    
    return CommandResult::failure("Invalid profile command. Use 'list' or 'show <name>'", 2);
}

// ============================================================================
// VersionCommand Implementation
// ============================================================================

std::string VersionCommand::getName() const {
    return "version";
}

std::string VersionCommand::getDescription() const {
    return "Show version information.";
}

std::string VersionCommand::getUsage() const {
    return "cystem version";
}

CommandResult VersionCommand::execute(const std::vector<std::string>& args,
                                      const std::map<std::string, std::string>& options) {
    
    std::cout << "\nCystem - Secure Chroot Management System" << std::endl;
    std::cout << "Version: 2.0.0" << std::endl;
    std::cout << "Author: lotuschain" << std::endl;
    std::cout << std::endl;
    
    return CommandResult::success();
}

// ============================================================================
// HelpCommand Implementation
// ============================================================================

std::string HelpCommand::getName() const {
    return "help";
}

std::string HelpCommand::getDescription() const {
    return "Show help information.";
}

std::string HelpCommand::getUsage() const {
    return "cystem help [command]";
}

CommandResult HelpCommand::execute(const std::vector<std::string>& args,
                                   const std::map<std::string, std::string>& options) {
    
    if (args.empty()) {
        // Show global help
        std::cout << R"(
Cystem - Secure Chroot Management System

Usage: cystem <command> [options] [arguments]

Commands:
  build       Create a new chroot environment
  start       Start services in chroot
  stop        Stop services and unmount
  status      Show instance status
  list        List instances and profiles
  delete      Delete an instance
  profile     Manage configuration profiles
  version     Show version information
  help        Show this help message

Options:
  -h, --help  Show help for specific command

Examples:
  cystem build myinstance --profile standard
  cystem start myinstance --ssh --web
  cystem stop myinstance
  cystem status myinstance
  cystem delete myinstance

For more information on a specific command, use:
  cystem help <command>

)" << std::endl;
        
        return CommandResult::success();
    }
    
    // Show help for specific command
    std::string command_name = args[0];
    auto& app = CLIApplication::getInstance();
    auto* command = app.getCommand(command_name);
    
    if (command) {
        command->printHelp();
    } else {
        std::cerr << "Unknown command: " << command_name << std::endl;
        return CommandResult::failure("Unknown command", 1);
    }
    
    return CommandResult::success();
}

// ============================================================================
// CLIApplication Implementation
// ============================================================================

CLIApplication::CLIApplication(const std::string& name, const std::string& version)
    : name_(name), version_(version) {
    
    registerDefaultCommands();
}

CLIApplication::~CLIApplication() {
    commands_.clear();
}

void CLIApplication::registerDefaultCommands() {
    registerCommand(std::make_unique<BuildCommand>());
    registerCommand(std::make_unique<StartCommand>());
    registerCommand(std::make_unique<StopCommand>());
    registerCommand(std::make_unique<StatusCommand>());
    registerCommand(std::make_unique<ListCommand>());
    registerCommand(std::make_unique<DeleteCommand>());
    registerCommand(std::make_unique<ProfileCommand>());
    registerCommand(std::make_unique<VersionCommand>());
    registerCommand(std::make_unique<HelpCommand>());
}

void CLIApplication::registerCommand(std::unique_ptr<ICommand> command) {
    commands_[command->getName()] = std::move(command);
}

CommandResult CLIApplication::parse(int argc, char* argv[]) {
    std::string command_name;
    std::vector<std::string> args;
    std::map<std::string, std::string> options;
    
    parseArgs(argc, argv, command_name, args, options);
    
    if (command_name.empty()) {
        printGlobalHelp();
        return CommandResult::failure("No command specified", 1);
    }
    
    return execute(command_name, args, options);
}

CommandResult CLIApplication::execute(const std::string& command_name,
                                      const std::vector<std::string>& args,
                                      const std::map<std::string, std::string>& options) {
    
    auto it = commands_.find(command_name);
    if (it == commands_.end()) {
        printError("Unknown command: " + command_name);
        std::cout << "Run '" << name_ << " help' for available commands." << std::endl;
        return CommandResult::failure("Unknown command", 1);
    }
    
    auto& command = *it->second;
    
    // Validate arguments
    if (!command.validate(args)) {
        command.printUsage();
        return CommandResult::failure("Invalid arguments", 2);
    }
    
    // Execute
    return command.execute(args, options);
}

ICommand* CLIApplication::getCommand(const std::string& name) const {
    auto it = commands_.find(name);
    if (it != commands_.end()) {
        return it->second.get();
    }
    return nullptr;
}

std::vector<std::string> CLIApplication::getCommandNames() const {
    std::vector<std::string> names;
    for (const auto& pair : commands_) {
        names.push_back(pair.first);
    }
    return names;
}

void CLIApplication::printGlobalHelp() const {
    std::cout << "\n" << name_ << " v" << version_ << std::endl;
    std::cout << "Secure Chroot Management System" << std::endl;
    std::cout << "\nUsage: " << name_ << " <command> [options] [arguments]" << std::endl;
    std::cout << "\nCommands:" << std::endl;
    
    for (const auto& pair : commands_) {
        std::cout << "  " << pair.first << "\t\t" << pair.second->getDescription() << std::endl;
    }
    
    std::cout << "\nOptions:" << std::endl;
    std::cout << "  -h, --help\tShow help" << std::endl;
    std::cout << "  -v, --version\tShow version" << std::endl;
    
    std::cout << "\nUse '" << name_ << " help <command>' for specific command help." << std::endl;
}

void CLIApplication::setErrorCallback(std::function<void(const std::string&)> callback) {
    error_callback_ = std::move(callback);
}

std::string CLIApplication::getName() const {
    return name_;
}

std::string CLIApplication::getVersion() const {
    return version_;
}

void CLIApplication::parseArgs(int argc, char* argv[],
                               std::string& command_name,
                               std::vector<std::string>& args,
                               std::map<std::string, std::string>& options) {
    
    command_name.clear();
    args.clear();
    options.clear();
    
    bool parsing_options = true;
    
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        
        // Check for options
        if (parsing_options && (arg == "-h" || arg == "--help")) {
            command_name = "help";
            continue;
        }
        
        if (parsing_options && (arg == "-v" || arg == "--version")) {
            command_name = "version";
            continue;
        }
        
        // Check for end of options
        if (arg == "--") {
            parsing_options = false;
            continue;
        }
        
        // Check for flags
        if (parsing_options && arg.length() > 2 && arg[0] == '-' && arg[1] == '-') {
            // Long option
            std::string opt_name = arg.substr(2);
            size_t eq_pos = opt_name.find('=');
            
            if (eq_pos != std::string::npos) {
                // --option=value
                options[opt_name.substr(0, eq_pos)] = opt_name.substr(eq_pos + 1);
            } else {
                // --option
                options[opt_name] = "true";
            }
            continue;
        }
        
        if (parsing_options && arg.length() > 1 && arg[0] == '-' && arg[1] != '-') {
            // Short options (possibly combined)
            for (size_t j = 1; j < arg.length(); j++) {
                std::string opt_name(1, arg[j]);
                
                // Check if next arg is a value
                if (j + 1 < arg.length()) {
                    options[opt_name] = "true";
                } else if (i + 1 < argc && argv[i + 1][0] != '-') {
                    options[opt_name] = argv[++i];
                } else {
                    options[opt_name] = "true";
                }
            }
            continue;
        }
        
        // Must be command or argument
        if (command_name.empty()) {
            command_name = arg;
        } else {
            args.push_back(arg);
        }
    }
}

void CLIApplication::printError(const std::string& message) {
    std::cerr << "Error: " << message << std::endl;
    
    if (error_callback_) {
        error_callback_(message);
    }
}

// ============================================================================
// CommandFactory Implementation
// ============================================================================

std::unique_ptr<ICommand> CommandFactory::create(const std::string& command_name) {
    if (command_name == "build") {
        return std::make_unique<BuildCommand>();
    } else if (command_name == "start") {
        return std::make_unique<StartCommand>();
    } else if (command_name == "stop") {
        return std::make_unique<StopCommand>();
    } else if (command_name == "status") {
        return std::make_unique<StatusCommand>();
    } else if (command_name == "list") {
        return std::make_unique<ListCommand>();
    } else if (command_name == "delete") {
        return std::make_unique<DeleteCommand>();
    } else if (command_name == "profile") {
        return std::make_unique<ProfileCommand>();
    } else if (command_name == "version") {
        return std::make_unique<VersionCommand>();
    } else if (command_name == "help") {
        return std::make_unique<HelpCommand>();
    }
    
    return nullptr;
}

} // namespace cystem
