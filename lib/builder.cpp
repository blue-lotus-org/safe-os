#include "builder.h"
#include "utils.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <cstdlib>
#include <sys/stat.h>
#include <unistd.h>
#include <pwd.h>
#include <grp.h>
#include <filesystem>

namespace cystem {

// ============================================================================
// BuildContext Implementation
// ============================================================================

BuildContext::BuildContext(const std::string& instance_name, const std::string& base_path)
    : instance_name_(instance_name), base_path_(base_path) {
    
    rootfs_path_ = base_path_ + "/" + instance_name + "/rootfs";
    config_path_ = base_path_ + "/" + instance_name + "/config";
    logs_path_ = base_path_ + "/" + instance_name + "/logs";
    data_path_ = base_path_ + "/" + instance_name + "/data";
}

std::string BuildContext::getInstanceName() const {
    return instance_name_;
}

std::string BuildContext::getBasePath() const {
    return base_path_;
}

std::string BuildContext::getRootfsPath() const {
    return rootfs_path_;
}

std::string BuildContext::getConfigPath() const {
    return config_path_;
}

std::string BuildContext::getLogsPath() const {
    return logs_path_;
}

std::string BuildContext::getDataPath() const {
    return data_path_;
}

void BuildContext::setChrootConfig(const ChrootConfig& config) {
    chroot_config_ = config;
}

ChrootConfig BuildContext::getChrootConfig() const {
    return chroot_config_;
}

void BuildContext::setSecurityConfig(const SecurityConfig& config) {
    security_config_ = config;
}

SecurityConfig BuildContext::getSecurityConfig() const {
    return security_config_;
}

void BuildContext::addMountedFilesystem(const std::string& path) {
    mounted_filesystems_.push_back(path);
}

std::vector<std::string> BuildContext::getMountedFilesystems() const {
    return mounted_filesystems_;
}

void BuildContext::addCreatedUser(const std::string& user) {
    created_users_.push_back(user);
}

std::vector<std::string> BuildContext::getCreatedUsers() const {
    return created_users_;
}

void BuildContext::addInstalledPackage(const std::string& package) {
    installed_packages_.push_back(package);
}

std::vector<std::string> BuildContext::getInstalledPackages() const {
    return installed_packages_;
}

void BuildContext::setStartTime() {
    start_time_ = std::chrono::steady_clock::now();
}

void BuildContext::setEndTime() {
    end_time_ = std::chrono::steady_clock::now();
}

std::chrono::duration<double> BuildContext::getDuration() const {
    return end_time_ - start_time_;
}

void BuildContext::setSuccess(bool success) {
    success_ = success;
}

bool BuildContext::isSuccess() const {
    return success_;
}

void BuildContext::setErrorMessage(const std::string& message) {
    error_message_ = message;
}

std::string BuildContext::getErrorMessage() const {
    return error_message_;
}

void BuildContext::setCustomData(const std::string& key, const std::string& value) {
    custom_data_[key] = value;
}

std::optional<std::string> BuildContext::getCustomData(const std::string& key) const {
    auto it = custom_data_.find(key);
    if (it != custom_data_.end()) {
        return it->second;
    }
    return std::nullopt;
}

bool BuildContext::ensureDirectories() {
    std::vector<std::string> paths = {rootfs_path_, config_path_, logs_path_, data_path_};
    
    for (const auto& path : paths) {
        if (!std::filesystem::create_directories(path)) {
            std::cerr << "Failed to create directory: " << path << std::endl;
            return false;
        }
    }
    
    return true;
}

// ============================================================================
// IBuildStep Implementation
// ============================================================================

IBuildStep::IBuildStep(const std::string& name) : name_(name) {}

std::string IBuildStep::getName() const {
    return name_;
}

std::vector<std::string> IBuildStep::getDependencies() const {
    return {};
}

bool IBuildStep::canExecute(BuildContext& context) {
    return true;
}

bool IBuildStep::validatePreconditions(BuildContext& context) {
    return true;
}

// ============================================================================
// ValidateHostStep Implementation
// ============================================================================

ValidateHostStep::ValidateHostStep() : IBuildStep("validate_host") {}

bool ValidateHostStep::execute(BuildContext& context) {
    std::cout << "[INFO] Validating host environment..." << std::endl;
    
    // Check required tools
    const std::vector<std::string> required_tools = {"debootstrap", "chroot", "mount", "umount"};
    
    for (const auto& tool : required_tools) {
        if (access(tool.c_str(), X_OK) != 0) {
            std::cerr << "[ERROR] Required tool not found: " << tool << std::endl;
            return false;
        }
    }
    
    // Check root privileges
    if (geteuid() != 0) {
        std::cerr << "[ERROR] Root privileges required" << std::endl;
        return false;
    }
    
    // Check disk space
    struct statvfs stat;
    if (statvfs(context.getBasePath().c_str(), &stat) != 0) {
        std::cerr << "[ERROR] Failed to check disk space" << std::endl;
        return false;
    }
    
    uint64_t free_bytes = stat.f_bavail * stat.f_frsize;
    double free_gb = static_cast<double>(free_bytes) / (1024.0 * 1024.0 * 1024.0);
    
    if (free_gb < 2.0) {
        std::cout << "[WARNING] Available disk space is low: " << free_gb << " GB" << std::endl;
    }
    
    std::cout << "[INFO] Host validation passed (available space: " 
              << std::fixed << std::setprecision(2) << free_gb << " GB)" << std::endl;
    
    return true;
}

bool ValidateHostStep::rollback(BuildContext& context) {
    return true;  // Nothing to rollback
}

// ============================================================================
// CreateChrootFilesystemStep Implementation
// ============================================================================

CreateChrootFilesystemStep::CreateChrootFilesystemStep() : IBuildStep("create_filesystem") {}

bool CreateChrootFilesystemStep::execute(BuildContext& context) {
    std::cout << "[INFO] Creating chroot filesystem..." << std::endl;
    
    const ChrootConfig& config = context.getChrootConfig();
    
    // Check if already exists
    if (std::filesystem::exists(context.getRootfsPath())) {
        std::cout << "[WARNING] Target path already exists: " << context.getRootfsPath() << std::endl;
        if (!cleanupExisting(context)) {
            return false;
        }
    }
    
    // Run debootstrap
    std::string command = "debootstrap --variant=" + config.variant +
                          " --arch=" + config.architecture + " " +
                          config.distribution + " " +
                          context.getRootfsPath() + " " +
                          config.mirror;
    
    int result = system(command.c_str());
    
    if (result != 0) {
        std::cerr << "[ERROR] Debootstrap failed with exit code: " << result << std::endl;
        return false;
    }
    
    std::cout << "[INFO] Chroot filesystem created successfully" << std::endl;
    return true;
}

bool CreateChrootFilesystemStep::rollback(BuildContext& context) {
    try {
        if (std::filesystem::exists(context.getRootfsPath())) {
            std::filesystem::remove_all(context.getRootfsPath());
        }
        return true;
    } catch (const std::exception& e) {
        std::cerr << "[ERROR] Rollback failed: " << e.what() << std::endl;
        return false;
    }
}

bool CreateChrootFilesystemStep::cleanupExisting(BuildContext& context) {
    std::cout << "[INFO] Cleaning up existing chroot environment..." << std::endl;
    
    MountManager mount_manager;
    
    // Check for mounted filesystems
    const std::vector<std::string> mount_points = {"/proc", "/sys", "/dev"};
    for (const auto& mount_point : mount_points) {
        std::string full_path = context.getRootfsPath() + mount_point;
        if (mount_manager.isMounted(full_path)) {
            mount_manager.unmount(full_path);
        }
    }
    
    try {
        std::filesystem::remove_all(context.getRootfsPath());
        return true;
    } catch (const std::exception& e) {
        std::cerr << "[ERROR] Cleanup failed: " << e.what() << std::endl;
        return false;
    }
}

// ============================================================================
// ConfigureHostnameStep Implementation
// ============================================================================

ConfigureHostnameStep::ConfigureHostnameStep() : IBuildStep("configure_hostname") {}

bool ConfigureHostnameStep::execute(BuildContext& context) {
    std::cout << "[INFO] Configuring hostname..." << std::endl;
    
    std::string hostname_path = context.getRootfsPath() + "/etc/hostname";
    
    try {
        std::ofstream hostname_file(hostname_path);
        if (!hostname_file.is_open()) {
            std::cerr << "[ERROR] Failed to create hostname file: " << hostname_path << std::endl;
            return false;
        }
        hostname_file << context.getInstanceName();
        hostname_file.close();
        
        // Update /etc/hosts
        std::string hosts_path = context.getRootfsPath() + "/etc/hosts";
        std::ifstream hosts_file(hosts_path);
        std::string hosts_content;
        
        if (hosts_file.is_open()) {
            std::stringstream buffer;
            buffer << hosts_file.rdbuf();
            hosts_content = buffer.str();
            hosts_file.close();
        }
        
        std::string entry = "127.0.1.1    " + context.getInstanceName();
        if (hosts_content.find(entry) == std::string::npos) {
            hosts_content += "\n" + entry + "\n";
            
            std::ofstream hosts_out(hosts_path);
            if (hosts_out.is_open()) {
                hosts_out << hosts_content;
                hosts_out.close();
            }
        }
        
        std::cout << "[INFO] Hostname configured: " << context.getInstanceName() << std::endl;
        return true;
        
    } catch (const std::exception& e) {
        std::cerr << "[ERROR] Failed to configure hostname: " << e.what() << std::endl;
        return false;
    }
}

bool ConfigureHostnameStep::rollback(BuildContext& context) {
    try {
        std::string hostname_path = context.getRootfsPath() + "/etc/hostname";
        if (std::filesystem::exists(hostname_path)) {
            std::filesystem::remove(hostname_path);
        }
        return true;
    } catch (const std::exception& e) {
        std::cerr << "[ERROR] Rollback failed: " << e.what() << std::endl;
        return false;
    }
}

// ============================================================================
// ConfigureNetworkStep Implementation
// ============================================================================

ConfigureNetworkStep::ConfigureNetworkStep() : IBuildStep("configure_network") {}

bool ConfigureNetworkStep::execute(BuildContext& context) {
    std::cout << "[INFO] Configuring network..." << std::endl;
    
    std::string interfaces_path = context.getRootfsPath() + "/etc/network/interfaces";
    
    try {
        // Ensure directory exists
        std::filesystem::create_directories(
            std::filesystem::path(interfaces_path).parent_path()
        );
        
        std::ofstream interfaces_file(interfaces_path);
        if (!interfaces_file.is_open()) {
            std::cerr << "[ERROR] Failed to create network interfaces file" << std::endl;
            return false;
        }
        
        std::string network_config = R"(auto lo
iface lo inet loopback

auto eth0
iface eth0 inet dhcp
)";
        
        interfaces_file << network_config;
        interfaces_file.close();
        
        std::cout << "[INFO] Network configuration complete" << std::endl;
        return true;
        
    } catch (const std::exception& e) {
        std::cerr << "[ERROR] Failed to configure network: " << e.what() << std::endl;
        return false;
    }
}

bool ConfigureNetworkStep::rollback(BuildContext& context) {
    try {
        std::string interfaces_path = context.getRootfsPath() + "/etc/network/interfaces";
        if (std::filesystem::exists(interfaces_path)) {
            std::filesystem::remove(interfaces_path);
        }
        return true;
    } catch (const std::exception& e) {
        std::cerr << "[ERROR] Rollback failed: " << e.what() << std::endl;
        return false;
    }
}

// ============================================================================
// CreateUserStep Implementation
// ============================================================================

CreateUserStep::CreateUserStep() : IBuildStep("create_user") {}

bool CreateUserStep::execute(BuildContext& context) {
    std::cout << "[INFO] Creating non-root user..." << std::endl;
    
    const ChrootConfig& config = context.getChrootConfig();
    std::string rootfs = context.getRootfsPath();
    
    MountManager mount_manager;
    
    try {
        // Mount required filesystems
        mount_manager.mountProc(rootfs);
        mount_manager.mountSys(rootfs);
        mount_manager.mountDev(rootfs);
        
        context.addMountedFilesystem(rootfs + "/proc");
        context.addMountedFilesystem(rootfs + "/sys");
        context.addMountedFilesystem(rootfs + "/dev");
        
        // Update package lists
        std::string update_cmd = "chroot " + rootfs + " apt update -qq";
        int result = system(update_cmd.c_str());
        
        if (result != 0) {
            std::cerr << "[ERROR] Failed to update package lists" << std::endl;
            return false;
        }
        
        // Install sudo
        std::string install_cmd = "chroot " + rootfs + " apt install -y -qq sudo";
        result = system(install_cmd.c_str());
        
        if (result != 0) {
            std::cerr << "[ERROR] Failed to install sudo" << std::endl;
            return false;
        }
        
        context.addInstalledPackage("sudo");
        
        // Create user
        std::string user_create_cmd = "chroot " + rootfs + " useradd -m -s /bin/bash " + config.user_name;
        result = system(user_create_cmd.c_str());
        
        if (result != 0) {
            // Check if user already exists
            if (std::string(std::strerror(errno)).find("already exists") != std::string::npos) {
                std::cout << "[WARNING] User " << config.user_name << " already exists" << std::endl;
                context.addCreatedUser(config.user_name);
                return true;
            } else {
                std::cerr << "[ERROR] Failed to create user: " << strerror(errno) << std::endl;
                return false;
            }
        }
        
        context.addCreatedUser(config.user_name);
        
        // Set password if provided
        if (config.user_password.has_value()) {
            std::string pass_cmd = "echo '" + config.user_name + ":" + 
                                   config.user_password.value() + 
                                   "' | chroot " + rootfs + " chpasswd";
            system(pass_cmd.c_str());
        }
        
        // Add to sudo group
        std::string usermod_cmd = "chroot " + rootfs + " usermod -aG sudo " + config.user_name;
        system(usermod_cmd.c_str());
        
        std::cout << "[INFO] User " << config.user_name << " created successfully" << std::endl;
        return true;
        
    } catch (const std::exception& e) {
        std::cerr << "[ERROR] Failed to create user: " << e.what() << std::endl;
        return false;
    }
}

bool CreateUserStep::rollback(BuildContext& context) {
    try {
        const ChrootConfig& config = context.getChrootConfig();
        std::string rootfs = context.getRootfsPath();
        
        std::string userdel_cmd = "chroot " + rootfs + " userdel -r " + config.user_name;
        system(userdel_cmd.c_str());
        
        return true;
    } catch (const std::exception& e) {
        std::cerr << "[ERROR] Rollback failed: " << e.what() << std::endl;
        return false;
    }
}

// ============================================================================
// ConfigureSSHStep Implementation
// ============================================================================

ConfigureSSHStep::ConfigureSSHStep() : IBuildStep("configure_ssh") {}

bool ConfigureSSHStep::execute(BuildContext& context) {
    std::cout << "[INFO] Configuring SSH..." << std::endl;
    
    const ChrootConfig& chroot_config = context.getChrootConfig();
    const SecurityConfig& security_config = context.getSecurityConfig();
    std::string rootfs = context.getRootfsPath();
    
    try {
        // Install openssh-server
        std::string install_cmd = "chroot " + rootfs + " apt install -y -qq openssh-server";
        int result = system(install_cmd.c_str());
        
        if (result != 0) {
            std::cerr << "[ERROR] Failed to install openssh-server" << std::endl;
            return false;
        }
        
        context.addInstalledPackage("openssh-server");
        
        // Create SSH configuration
        std::string sshd_config_path = rootfs + "/etc/ssh/sshd_config";
        
        std::ofstream sshd_config(sshd_config_path);
        if (!sshd_config.is_open()) {
            std::cerr << "[ERROR] Failed to create SSH config" << std::endl;
            return false;
        }
        
        sshd_config << "# Cystem SSH Configuration\n";
        sshd_config << "Port " << security_config.ssh_port << "\n";
        sshd_config << "AddressFamily any\n";
        sshd_config << "ListenAddress 0.0.0.0\n";
        sshd_config << "ListenAddress ::\n\n";
        
        sshd_config << "# Disable root login\n";
        sshd_config << "PermitRootLogin " << (security_config.enable_root_login ? "yes" : "no") << "\n\n";
        
        sshd_config << "# Password authentication\n";
        sshd_config << "PasswordAuthentication " << (security_config.enable_password_auth ? "yes" : "no") << "\n";
        sshd_config << "ChallengeResponseAuthentication no\n\n";
        
        sshd_config << "# SSH key authentication\n";
        sshd_config << "PubkeyAuthentication yes\n";
        sshd_config << "AuthorizedKeysFile .ssh/authorized_keys\n\n";
        
        sshd_config << "# Security options\n";
        sshd_config << "Protocol 2\n";
        sshd_config << "IgnoreRhosts yes\n";
        sshd_config << "StrictModes " << (security_config.strict_modes ? "yes" : "no") << "\n";
        sshd_config << "MaxAuthTries " << security_config.max_auth_tries << "\n";
        sshd_config << "ClientAliveInterval " << security_config.client_alive_interval << "\n";
        sshd_config << "ClientAliveCountMax 3\n";
        sshd_config << "X11Forwarding no\n";
        sshd_config << "AllowTcpForwarding no\n";
        sshd_config << "PermitEmptyPasswords no\n";
        
        sshd_config.close();
        
        // Create user SSH directory
        std::string user_home = rootfs + "/home/" + chroot_config.user_name;
        std::string ssh_dir = user_home + "/.ssh";
        
        std::filesystem::create_directories(ssh_dir);
        
        // Set permissions
        chmod(ssh_dir.c_str(), 0700);
        chmod(user_home.c_str(), 0755);
        
        // Configure SSH public key
        if (chroot_config.ssh_public_key.has_value()) {
            std::string auth_keys_path = ssh_dir + "/authorized_keys";
            std::ofstream auth_keys(auth_keys_path);
            if (auth_keys.is_open()) {
                auth_keys << chroot_config.ssh_public_key.value();
                auth_keys.close();
                chmod(auth_keys_path.c_str(), 0600);
            }
            
            // Set ownership
            struct passwd* pwd = getpwnam(chroot_config.user_name.c_str());
            if (pwd) {
                chown(ssh_dir.c_str(), pwd->pw_uid, pwd->pw_gid);
                chown(user_home.c_str(), pwd->pw_uid, pwd->pw_gid);
                
                std::string auth_keys_path = ssh_dir + "/authorized_keys";
                chown(auth_keys_path.c_str(), pwd->pw_uid, pwd->pw_gid);
            }
        }
        
        std::cout << "[INFO] SSH configured successfully (port: " 
                  << security_config.ssh_port << ")" << std::endl;
        return true;
        
    } catch (const std::exception& e) {
        std::cerr << "[ERROR] Failed to configure SSH: " << e.what() << std::endl;
        return false;
    }
}

bool ConfigureSSHStep::rollback(BuildContext& context) {
    try {
        std::string sshd_config = context.getRootfsPath() + "/etc/ssh/sshd_config";
        if (std::filesystem::exists(sshd_config)) {
            std::filesystem::remove(sshd_config);
        }
        return true;
    } catch (const std::exception& e) {
        std::cerr << "[ERROR] Rollback failed: " << e.what() << std::endl;
        return false;
    }
}

// ============================================================================
// InstallAdditionalPackagesStep Implementation
// ============================================================================

InstallAdditionalPackagesStep::InstallAdditionalPackagesStep(const std::vector<std::string>& packages)
    : IBuildStep("install_packages"), packages_(packages) {}

bool InstallAdditionalPackagesStep::execute(BuildContext& context) {
    if (packages_.empty()) {
        std::cout << "[INFO] Skipping package installation (no packages specified)" << std::endl;
        return true;
    }
    
    std::cout << "[INFO] Installing additional packages: ";
    for (size_t i = 0; i < packages_.size(); i++) {
        std::cout << packages_[i];
        if (i < packages_.size() - 1) std::cout << ", ";
    }
    std::cout << std::endl;
    
    std::string rootfs = context.getRootfsPath();
    
    try {
        std::string install_cmd = "chroot " + rootfs + " apt install -y " +
                                  join(packages_, " ");
        int result = system(install_cmd.c_str());
        
        if (result != 0) {
            std::cerr << "[ERROR] Failed to install packages" << std::endl;
            return false;
        }
        
        for (const auto& package : packages_) {
            context.addInstalledPackage(package);
        }
        
        std::cout << "[INFO] Package installation complete" << std::endl;
        return true;
        
    } catch (const std::exception& e) {
        std::cerr << "[ERROR] Failed to install packages: " << e.what() << std::endl;
        return false;
    }
}

bool InstallAdditionalPackagesStep::rollback(BuildContext& context) {
    return true;  // Package removal is complex, skip for now
}

void InstallAdditionalPackagesStep::addPackage(const std::string& package) {
    packages_.push_back(package);
}

void InstallAdditionalPackagesStep::addPackages(const std::vector<std::string>& packages) {
    packages_.insert(packages_.end(), packages.begin(), packages.end());
}

// ============================================================================
// ApplySecurityHardeningStep Implementation
// ============================================================================

ApplySecurityHardeningStep::ApplySecurityHardeningStep() : IBuildStep("security_hardening") {}

bool ApplySecurityHardeningStep::execute(BuildContext& context) {
    std::cout << "[INFO] Applying security hardening..." << std::endl;
    
    const ChrootConfig& chroot_config = context.getChrootConfig();
    const SecurityConfig& security_config = context.getSecurityConfig();
    std::string rootfs = context.getRootfsPath();
    
    try {
        // Configure resource limits
        std::string limits_path = rootfs + "/etc/security/limits.conf";
        std::filesystem::create_directories(std::filesystem::path(limits_path).parent_path());
        
        std::ofstream limits_file(limits_path);
        if (!limits_file.is_open()) {
            std::cerr << "[ERROR] Failed to create limits.conf" << std::endl;
            return false;
        }
        
        limits_file << "# Cystem Resource Limits\n";
        limits_file << "*               soft    core            0\n";
        limits_file << "*               hard    core            0\n";
        limits_file << "*               soft    nproc           " << security_config.max_processes << "\n";
        limits_file << "*               hard    nproc           " << security_config.max_processes << "\n";
        limits_file << "*               soft    nofile          1024\n";
        limits_file << "*               hard    nofile          4096\n";
        limits_file << chroot_config.user_name << "    soft    memlock        65536\n";
        limits_file << chroot_config.user_name << "    hard    memlock        65536\n";
        limits_file.close();
        
        // Configure sysctl
        std::string sysctl_path = rootfs + "/etc/sysctl.conf";
        std::ofstream sysctl_file(sysctl_path);
        
        sysctl_file << "# Cystem Sysctl Configuration\n";
        sysctl_file << "# Network security\n";
        sysctl_file << "net.ipv4.ip_forward = 0\n";
        sysctl_file << "net.ipv4.conf.all.accept_source_route = 0\n";
        sysctl_file << "net.ipv4.conf.default.accept_source_route = 0\n";
        sysctl_file << "net.ipv4.conf.all.accept_redirects = 0\n";
        sysctl_file << "net.ipv4.conf.default.accept_redirects = 0\n";
        sysctl_file << "net.ipv4.conf.all.send_redirects = 0\n";
        sysctl_file << "net.ipv4.conf.default.send_redirects = 0\n";
        sysctl_file << "net.ipv4.conf.all.rp_filter = 1\n";
        sysctl_file << "net.ipv4.conf.default.rp_filter = 1\n\n";
        
        sysctl_file << "# Memory protection\n";
        sysctl_file << "kernel.randomize_va_space = 2\n";
        sysctl_file << "kernel.exec-shield = 1\n";
        sysctl_file << "kernel.sysrq = 0\n\n";
        
        sysctl_file << "# Process limits\n";
        sysctl_file << "fs.suid_dumpable = 0\n";
        sysctl_file.close();
        
        // Create warning banner
        std::string banner = R"(*******************************************
*         WARNING: AUTHORIZED ACCESS ONLY      *
*   This system is for authorized users only  *
*   All activities are monitored and logged   *
*******************************************
)";
        
        std::string motd_path = rootfs + "/etc/motd";
        std::ofstream motd_file(motd_path);
        if (motd_file.is_open()) {
            motd_file << banner;
            motd_file.close();
        }
        
        std::string ssh_banner_path = rootfs + "/etc/ssh/sshd_banner";
        std::ofstream ssh_banner(ssh_banner_path);
        if (ssh_banner.is_open()) {
            ssh_banner << banner;
            ssh_banner.close();
        }
        
        std::cout << "[INFO] Security hardening applied successfully" << std::endl;
        return true;
        
    } catch (const std::exception& e) {
        std::cerr << "[ERROR] Failed to apply security hardening: " << e.what() << std::endl;
        return false;
    }
}

bool ApplySecurityHardeningStep::rollback(BuildContext& context) {
    try {
        const std::vector<std::string> config_files = {
            "limits.conf", "sysctl.conf", "motd", "sshd_banner"
        };
        
        for (const auto& file : config_files) {
            std::string path = context.getRootfsPath() + "/etc/" + file;
            if (std::filesystem::exists(path)) {
                std::filesystem::remove(path);
            }
        }
        return true;
    } catch (const std::exception& e) {
        std::cerr << "[ERROR] Rollback failed: " << e.what() << std::endl;
        return false;
    }
}

// ============================================================================
// ConfigureFirewallStep Implementation
// ============================================================================

ConfigureFirewallStep::ConfigureFirewallStep() : IBuildStep("configure_firewall") {}

bool ConfigureFirewallStep::execute(BuildContext& context) {
    const SecurityConfig& security_config = context.getSecurityConfig();
    
    if (!security_config.use_ufw) {
        std::cout << "[INFO] Skipping firewall configuration (disabled)" << std::endl;
        return true;
    }
    
    std::cout << "[INFO] Configuring firewall rules..." << std::endl;
    
    try {
        // Install ufw
        int result = system("apt install -y -qq ufw");
        if (result != 0) {
            std::cout << "[WARNING] Could not install ufw, skipping firewall configuration" << std::endl;
            return true;
        }
        
        // Set default policies
        system("ufw default deny incoming");
        system("ufw default allow outgoing");
        
        // Allow SSH and Web ports
        std::string ssh_rule = "ufw allow " + std::to_string(security_config.ssh_port) + "/tcp";
        system(ssh_rule.c_str());
        
        std::string web_rule = "ufw allow " + std::to_string(security_config.web_port) + "/tcp";
        system(web_rule.c_str());
        
        // Enable firewall
        system("ufw --force enable");
        
        std::cout << "[INFO] Firewall rules configured successfully" << std::endl;
        return true;
        
    } catch (const std::exception& e) {
        std::cerr << "[ERROR] Failed to configure firewall: " << e.what() << std::endl;
        return false;
    }
}

bool ConfigureFirewallStep::rollback(BuildContext& context) {
    system("ufw reset");
    return true;
}

// ============================================================================
// FinalizeBuildStep Implementation
// ============================================================================

FinalizeBuildStep::FinalizeBuildStep() : IBuildStep("finalize_build") {}

bool FinalizeBuildStep::execute(BuildContext& context) {
    std::cout << "[INFO] Finalizing build..." << std::endl;
    
    std::string rootfs = context.getRootfsPath();
    
    try {
        // Clean apt cache
        system(("chroot " + rootfs + " apt clean").c_str());
        system(("chroot " + rootfs + " apt autoclean").c_str());
        system(("chroot " + rootfs + " apt autoremove -y").c_str());
        
        // Create build info file
        std::string build_info_path = context.getConfigPath() + "/build_info.json";
        
        std::ofstream build_info(build_info_path);
        if (!build_info.is_open()) {
            std::cerr << "[WARNING] Could not create build info file" << std::endl;
            return true;
        }
        
        build_info << "{\n";
        build_info << "  \"instance_name\": \"" << context.getInstanceName() << "\",\n";
        build_info << "  \"chroot_config\": {\n";
        build_info << "    \"architecture\": \"" << context.getChrootConfig().architecture << "\",\n";
        build_info << "    \"distribution\": \"" << context.getChrootConfig().distribution << "\",\n";
        build_info << "    \"user_name\": \"" << context.getChrootConfig().user_name << "\",\n";
        build_info << "    \"packages\": [";
        
        const auto& packages = context.getInstalledPackages();
        for (size_t i = 0; i < packages.size(); i++) {
            build_info << "\"" << packages[i] << "\"";
            if (i < packages.size() - 1) build_info << ", ";
        }
        build_info << "]\n";
        build_info << "  },\n";
        build_info << "  \"security_config\": {\n";
        build_info << "    \"ssh_port\": " << context.getSecurityConfig().ssh_port << ",\n";
        build_info << "    \"web_port\": " << context.getSecurityConfig().web_port << "\n";
        build_info << "  },\n";
        build_info << "  \"success\": true\n";
        build_info << "}\n";
        build_info.close();
        
        std::cout << "[INFO] Build complete" << std::endl;
        return true;
        
    } catch (const std::exception& e) {
        std::cerr << "[ERROR] Failed to finalize build: " << e.what() << std::endl;
        return false;
    }
}

bool FinalizeBuildStep::rollback(BuildContext& context) {
    return true;
}

// ============================================================================
// EnvironmentBuilder Implementation
// ============================================================================

EnvironmentBuilder::EnvironmentBuilder(const std::string& instance_name)
    : instance_name_(instance_name) {
    
    auto& config_manager = ConfigManager::getInstance();
    context_ = std::make_shared<BuildContext>(instance_name, config_manager.getInstancesPath());
}

EnvironmentBuilder::~EnvironmentBuilder() {
    cleanup();
}

EnvironmentBuilder& EnvironmentBuilder::withChrootConfig(const ChrootConfig& config) {
    context_->setChrootConfig(config);
    return *this;
}

EnvironmentBuilder& EnvironmentBuilder::withSecurityConfig(const SecurityConfig& config) {
    context_->setSecurityConfig(config);
    return *this;
}

EnvironmentBuilder& EnvironmentBuilder::addStep(std::unique_ptr<IBuildStep> step) {
    steps_.push_back(std::move(step));
    return *this;
}

EnvironmentBuilder& EnvironmentBuilder::removeStep(const std::string& step_name) {
    steps_.erase(
        std::remove_if(steps_.begin(), steps_.end(),
            [&step_name](const std::unique_ptr<IBuildStep>& step) {
                return step->getName() == step_name;
            }),
        steps_.end()
    );
    return *this;
}

EnvironmentBuilder& EnvironmentBuilder::clearSteps() {
    steps_.clear();
    step_results_.clear();
    return *this;
}

bool EnvironmentBuilder::build() {
    std::cout << "[INFO] Starting build for instance: " << instance_name_ << std::endl;
    
    // Ensure directories exist
    if (!context_->ensureDirectories()) {
        last_error_ = "Failed to create directories";
        return false;
    }
    
    // Set default configurations if not set
    if (context_->getChrootConfig().user_name.empty()) {
        ChrootConfig default_config;
        context_->setChrootConfig(default_config);
    }
    
    if (context_->getSecurityConfig().ssh_port == 0) {
        SecurityConfig default_config;
        context_->setSecurityConfig(default_config);
    }
    
    context_->setStartTime();
    
    // Execute all build steps
    for (const auto& step : steps_) {
        std::cout << "[INFO] Executing step: " << step->getName() << std::endl;
        
        // Check dependencies
        if (!checkDependencies(*step)) {
            last_error_ = "Step " + step->getName() + " has unmet dependencies";
            context_->setErrorMessage(last_error_);
            rollback();
            return false;
        }
        
        // Execute step
        if (!step->execute(*context_)) {
            last_error_ = "Step " + step->getName() + " failed";
            context_->setErrorMessage(last_error_);
            rollback();
            return false;
        }
        
        step_results_[step->getName()] = true;
        std::cout << "[INFO] Step " << step->getName() << " completed" << std::endl;
    }
    
    context_->setEndTime();
    context_->setSuccess(true);
    
    auto duration = context_->getDuration();
    std::cout << "[INFO] Build completed successfully in " 
              << duration.count() << " seconds" << std::endl;
    
    built_ = true;
    return true;
}

bool EnvironmentBuilder::rollback() {
    std::cout << "[WARNING] Starting rollback..." << std::endl;
    
    // Rollback in reverse order
    for (auto it = steps_.rbegin(); it != steps_.rend(); ++it) {
        const std::string& step_name = (*it)->getName();
        
        if (step_results_.count(step_name) && step_results_[step_name]) {
            std::cout << "[INFO] Rolling back step: " << step_name << std::endl;
            
            if (!(*it)->rollback(*context_)) {
                std::cerr << "[ERROR] Failed to rollback step: " << step_name << std::endl;
            }
        }
    }
    
    step_results_.clear();
    built_ = false;
    
    return true;
}

std::shared_ptr<BuildContext> EnvironmentBuilder::getContext() const {
    return context_;
}

bool EnvironmentBuilder::isBuilt() const {
    return built_;
}

std::string EnvironmentBuilder::getLastError() const {
    return last_error_;
}

bool EnvironmentBuilder::checkDependencies(const IBuildStep& step) {
    const auto& dependencies = step.getDependencies();
    
    for (const auto& dep : dependencies) {
        if (!step_results_.count(dep) || !step_results_.at(dep)) {
            std::cout << "[WARNING] Missing dependency: " << dep << std::endl;
            return false;
        }
    }
    
    return true;
}

void EnvironmentBuilder::cleanup() {
    if (context_) {
        MountManager mount_manager;
        
        for (const auto& mount_point : context_->getMountedFilesystems()) {
            if (mount_manager.isMounted(mount_point)) {
                mount_manager.unmount(mount_point);
            }
        }
    }
}

// ============================================================================
// Builder Factory Functions
// ============================================================================

std::unique_ptr<EnvironmentBuilder> createDefaultBuilder(const std::string& instance_name) {
    auto builder = std::make_unique<EnvironmentBuilder>(instance_name);
    
    builder->addStep(std::make_unique<ValidateHostStep>());
    builder->addStep(std::make_unique<CreateChrootFilesystemStep>());
    builder->addStep(std::make_unique<ConfigureHostnameStep>());
    builder->addStep(std::make_unique<ConfigureNetworkStep>());
    builder->addStep(std::make_unique<CreateUserStep>());
    builder->addStep(std::make_unique<ConfigureSSHStep>());
    builder->addStep(std::make_unique<InstallAdditionalPackagesStep>());
    builder->addStep(std::make_unique<ApplySecurityHardeningStep>());
    builder->addStep(std::make_unique<ConfigureFirewallStep>());
    builder->addStep(std::make_unique<FinalizeBuildStep>());
    
    return builder;
}

std::unique_ptr<EnvironmentBuilder> createMinimalBuilder(const std::string& instance_name) {
    auto builder = std::make_unique<EnvironmentBuilder>(instance_name);
    
    builder->addStep(std::make_unique<ValidateHostStep>());
    builder->addStep(std::make_unique<CreateChrootFilesystemStep>());
    builder->addStep(std::make_unique<ConfigureHostnameStep>());
    builder->addStep(std::make_unique<CreateUserStep>());
    builder->addStep(std::make_unique<ConfigureSSHStep>());
    builder->addStep(std::make_unique<FinalizeBuildStep>());
    
    return builder;
}

std::unique_ptr<EnvironmentBuilder> createSecureBuilder(const std::string& instance_name) {
    auto builder = std::make_unique<EnvironmentBuilder>(instance_name);
    
    builder->addStep(std::make_unique<ValidateHostStep>());
    builder->addStep(std::make_unique<CreateChrootFilesystemStep>());
    builder->addStep(std::make_unique<ConfigureHostnameStep>());
    builder->addStep(std::make_unique<ConfigureNetworkStep>());
    builder->addStep(std::make_unique<CreateUserStep>());
    builder->addStep(std::make_unique<ConfigureSSHStep>());
    builder->addStep(std::make_unique<InstallAdditionalPackagesStep>());
    builder->addStep(std::make_unique<ApplySecurityHardeningStep>());
    builder->addStep(std::make_unique<ConfigureFirewallStep>());
    builder->addStep(std::make_unique<FinalizeBuildStep>());
    
    // Override security configuration for maximum security
    SecurityConfig secure_config;
    secure_config.enable_password_auth = false;
    secure_config.enable_root_login = false;
    secure_config.max_auth_tries = 3;
    secure_config.strict_modes = true;
    secure_config.use_ufw = true;
    secure_config.max_processes = 50;
    
    builder->withSecurityConfig(secure_config);
    
    return builder;
}

} // namespace cystem
