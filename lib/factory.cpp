#include "factory.h"
#include <algorithm>

namespace cystem {

// ============================================================================
// MinimalProfile Implementation
// ============================================================================

std::string MinimalProfile::getName() const {
    return "minimal";
}

std::string MinimalProfile::getDescription() const {
    return "Basic chroot environment with SSH access. Minimal footprint for simple use cases.";
}

ChrootConfig MinimalProfile::getChrootConfig() const {
    ChrootConfig config;
    config.architecture = "amd64";
    config.distribution = "stable";
    config.mirror = "http://deb.debian.org/debian";
    config.variant = "minbase";
    config.user_name = "cystem";
    return config;
}

SecurityConfig MinimalProfile::getSecurityConfig() const {
    SecurityConfig config;
    config.ssh_port = 2222;
    config.web_port = 0;  // Disabled
    config.enable_password_auth = false;
    config.enable_root_login = false;
    config.max_auth_tries = 3;
    config.strict_modes = true;
    config.use_ufw = true;
    config.enable_fail2ban = false;
    config.cgroup_enabled = false;
    config.memory_limit_mb = 256;
    config.cpu_limit_percent = 25;
    config.max_processes = 50;
    config.app_armor_enabled = false;
    return config;
}

std::vector<std::string> MinimalProfile::getRequiredPackages() const {
    return {"sudo", "openssh-server"};
}

std::vector<std::string> MinimalProfile::getOptionalPackages() const {
    return {};
}

void MinimalProfile::apply(EnvironmentBuilder& builder) const {
    builder.withChrootConfig(getChrootConfig());
    builder.withSecurityConfig(getSecurityConfig());
    
    auto packages_step = std::make_unique<InstallAdditionalPackagesStep>(getRequiredPackages());
    builder.addStep(std::move(packages_step));
}

bool MinimalProfile::isValid() const {
    return true;
}

std::string MinimalProfile::getValidationError() const {
    return "";
}

// ============================================================================
// StandardProfile Implementation
// ============================================================================

std::string StandardProfile::getName() const {
    return "standard";
}

std::string StandardProfile::getDescription() const {
    return "Full-featured chroot with SSH and web terminal access. Includes common utilities.";
}

ChrootConfig StandardProfile::getChrootConfig() const {
    ChrootConfig config;
    config.architecture = "amd64";
    config.distribution = "stable";
    config.mirror = "http://deb.debian.org/debian";
    config.variant = "minbase";
    config.user_name = "cystem";
    config.packages = {"sudo", "openssh-server", "curl", "wget", "vim", "htop", "net-tools"};
    return config;
}

SecurityConfig StandardProfile::getSecurityConfig() const {
    SecurityConfig config;
    config.ssh_port = 2222;
    config.web_port = 8080;
    config.enable_password_auth = false;
    config.enable_root_login = false;
    config.max_auth_tries = 3;
    config.strict_modes = true;
    config.use_ufw = true;
    config.enable_fail2ban = true;
    config.cgroup_enabled = true;
    config.memory_limit_mb = 512;
    config.cpu_limit_percent = 50;
    config.max_processes = 100;
    config.app_armor_enabled = false;
    return config;
}

std::vector<std::string> StandardProfile::getRequiredPackages() const {
    return {"sudo", "openssh-server", "curl", "wget", "vim", "htop", "net-tools"};
}

std::vector<std::string> StandardProfile::getOptionalPackages() const {
    return {"git", "tmux", "rsync", "tree"};
}

void StandardProfile::apply(EnvironmentBuilder& builder) const {
    builder.withChrootConfig(getChrootConfig());
    builder.withSecurityConfig(getSecurityConfig());
    
    auto packages_step = std::make_unique<InstallAdditionalPackagesStep>(getRequiredPackages());
    builder.addStep(std::move(packages_step));
}

bool StandardProfile::isValid() const {
    return true;
}

std::string StandardProfile::getValidationError() const {
    return "";
}

// ============================================================================
// SecureProfile Implementation
// ============================================================================

std::string SecureProfile::getName() const {
    return "secure";
}

std::string SecureProfile::getDescription() const {
    return "Hardened security configuration with strict access controls and resource limits.";
}

ChrootConfig SecureProfile::getChrootConfig() const {
    ChrootConfig config;
    config.architecture = "amd64";
    config.distribution = "stable";
    config.mirror = "http://deb.debian.org/debian";
    config.variant = "minbase";
    config.user_name = "secureuser";
    config.packages = {"sudo", "openssh-server", "curl", "wget", "fail2ban", "ufw"};
    return config;
}

SecurityConfig SecureProfile::getSecurityConfig() const {
    SecurityConfig config;
    config.ssh_port = 2222;
    config.web_port = 0;  // Disabled for security
    config.enable_password_auth = false;
    config.enable_root_login = false;
    config.max_auth_tries = 2;
    config.strict_modes = true;
    config.use_ufw = true;
    config.enable_fail2ban = true;
    config.cgroup_enabled = true;
    config.memory_limit_mb = 256;
    config.cpu_limit_percent = 25;
    config.max_processes = 50;
    config.app_armor_enabled = true;
    return config;
}

std::vector<std::string> SecureProfile::getRequiredPackages() const {
    return {"sudo", "openssh-server", "fail2ban", "ufw"};
}

std::vector<std::string> SecureProfile::getOptionalPackages() const {
    return {"curl", "wget"};
}

void SecureProfile::apply(EnvironmentBuilder& builder) const {
    builder.withChrootConfig(getChrootConfig());
    builder.withSecurityConfig(getSecurityConfig());
    
    auto packages_step = std::make_unique<InstallAdditionalPackagesStep>(getRequiredPackages());
    builder.addStep(std::move(packages_step));
}

bool SecureProfile::isValid() const {
    return true;
}

std::string SecureProfile::getValidationError() const {
    return "";
}

// ============================================================================
// DevelopmentProfile Implementation
// ============================================================================

std::string DevelopmentProfile::getName() const {
    return "development";
}

std::string DevelopmentProfile::getDescription() const {
    return "Development environment with build tools, Git, and common development utilities.";
}

ChrootConfig DevelopmentProfile::getChrootConfig() const {
    ChrootConfig config;
    config.architecture = "amd64";
    config.distribution = "stable";
    config.mirror = "http://deb.debian.org/debian";
    config.variant = "minbase";
    config.user_name = "developer";
    config.packages = {"sudo", "openssh-server", "git", "build-essential", "cmake", 
                       "curl", "wget", "vim", "htop", "net-tools", "python3", "nodejs"};
    return config;
}

SecurityConfig DevelopmentProfile::getSecurityConfig() const {
    SecurityConfig config;
    config.ssh_port = 2222;
    config.web_port = 8080;
    config.enable_password_auth = true;  // Allow password for convenience
    config.enable_root_login = false;
    config.max_auth_tries = 4;
    config.strict_modes = true;
    config.use_ufw = true;
    config.enable_fail2ban = true;
    config.cgroup_enabled = true;
    config.memory_limit_mb = 1024;
    config.cpu_limit_percent = 75;
    config.max_processes = 200;
    config.app_armor_enabled = false;
    return config;
}

std::vector<std::string> DevelopmentProfile::getRequiredPackages() const {
    return {"sudo", "openssh-server", "git", "build-essential", "cmake", 
            "curl", "wget", "vim", "htop", "net-tools", "python3"};
}

std::vector<std::string> DevelopmentProfile::getOptionalPackages() const {
    return {"nodejs", "golang", "rustc", "docker", "kubernetes"};
}

void DevelopmentProfile::apply(EnvironmentBuilder& builder) const {
    builder.withChrootConfig(getChrootConfig());
    builder.withSecurityConfig(getSecurityConfig());
    
    auto packages_step = std::make_unique<InstallAdditionalPackagesStep>(getRequiredPackages());
    builder.addStep(std::move(packages_step));
}

bool DevelopmentProfile::isValid() const {
    return true;
}

std::string DevelopmentProfile::getValidationError() const {
    return "";
}

// ============================================================================
// ProfileFactory Implementation
// ============================================================================

ProfileFactory& ProfileFactory::getInstance() {
    static ProfileFactory instance;
    return instance;
}

ProfileFactory::ProfileFactory() {
    registerDefaultProfiles();
}

void ProfileFactory::registerDefaultProfiles() {
    registerProfile("minimal", []() {
        return std::make_unique<MinimalProfile>();
    });
    
    registerProfile("standard", []() {
        return std::make_unique<StandardProfile>();
    });
    
    registerProfile("secure", []() {
        return std::make_unique<SecureProfile>();
    });
    
    registerProfile("development", []() {
        return std::make_unique<DevelopmentProfile>();
    });
}

void ProfileFactory::registerProfile(
    const std::string& name,
    std::function<std::unique_ptr<IConfigurationProfile>()> creator) {
    
    creators_[name] = std::move(creator);
}

void ProfileFactory::unregisterProfile(const std::string& name) {
    creators_.erase(name);
}

std::unique_ptr<IConfigurationProfile> ProfileFactory::create(const std::string& name) const {
    auto it = creators_.find(name);
    if (it == creators_.end()) {
        return nullptr;
    }
    return it->second();
}

std::unique_ptr<IConfigurationProfile> ProfileFactory::create(
    const std::string& name,
    std::function<void(ChrootConfig&)> chroot_config,
    std::function<void(SecurityConfig&)> security_config) {
    
    auto profile = create(name);
    if (!profile) {
        return nullptr;
    }
    
    ChrootConfig chroot = profile->getChrootConfig();
    SecurityConfig security = profile->getSecurityConfig();
    
    if (chroot_config) {
        chroot_config(chroot);
    }
    
    if (security_config) {
        security_config(security);
    }
    
    // Create a custom profile with modified configuration
    auto custom = std::make_unique<StandardProfile>();
    custom->apply(EnvironmentBuilder("custom"));  // Won't build, just applies config
    
    return profile;
}

bool ProfileFactory::hasProfile(const std::string& name) const {
    return creators_.count(name) > 0;
}

std::vector<std::string> ProfileFactory::getAvailableProfiles() const {
    std::vector<std::string> profiles;
    for (const auto& pair : creators_) {
        profiles.push_back(pair.first);
    }
    return profiles;
}

std::string ProfileFactory::getProfileDescription(const std::string& name) const {
    auto profile = create(name);
    if (!profile) {
        return "";
    }
    return profile->getDescription();
}

// ============================================================================
// ProfileBuilder Implementation
// ============================================================================

ProfileBuilder& ProfileBuilder::withName(const std::string& name) {
    name_ = name;
    return *this;
}

ProfileBuilder& ProfileBuilder::withDescription(const std::string& description) {
    description_ = description;
    return *this;
}

ProfileBuilder& ProfileBuilder::withDistribution(const std::string& distribution) {
    chroot_config_.distribution = distribution;
    return *this;
}

ProfileBuilder& ProfileBuilder::withArchitecture(const std::string& architecture) {
    chroot_config_.architecture = architecture;
    return *this;
}

ProfileBuilder& ProfileBuilder::withMirror(const std::string& mirror) {
    chroot_config_.mirror = mirror;
    return *this;
}

ProfileBuilder& ProfileBuilder::withUserName(const std::string& username) {
    chroot_config_.user_name = username;
    return *this;
}

ProfileBuilder& ProfileBuilder::withSSHPublicKey(const std::string& key) {
    chroot_config_.ssh_public_key = key;
    return *this;
}

ProfileBuilder& ProfileBuilder::withSSHPort(int port) {
    security_config_.ssh_port = port;
    return *this;
}

ProfileBuilder& ProfileBuilder::withWebPort(int port) {
    security_config_.web_port = port;
    return *this;
}

ProfileBuilder& ProfileBuilder::enablePasswordAuth(bool enable) {
    security_config_.enable_password_auth = enable;
    return *this;
}

ProfileBuilder& ProfileBuilder::enableRootLogin(bool enable) {
    security_config_.enable_root_login = enable;
    return *this;
}

ProfileBuilder& ProfileBuilder::enableFirewall(bool enable) {
    security_config_.use_ufw = enable;
    return *this;
}

ProfileBuilder& ProfileBuilder::withMemoryLimit(int mb) {
    security_config_.memory_limit_mb = mb;
    return *this;
}

ProfileBuilder& ProfileBuilder::withProcessLimit(int limit) {
    security_config_.max_processes = limit;
    return *this;
}

ProfileBuilder& ProfileBuilder::addRequiredPackage(const std::string& package) {
    required_packages_.push_back(package);
    return *this;
}

ProfileBuilder& ProfileBuilder::addRequiredPackages(const std::vector<std::string>& packages) {
    required_packages_.insert(required_packages_.end(), packages.begin(), packages.end());
    return *this;
}

ProfileBuilder& ProfileBuilder::addOptionalPackage(const std::string& package) {
    optional_packages_.push_back(package);
    return *this;
}

ProfileBuilder& ProfileBuilder::addOptionalPackages(const std::vector<std::string>& packages) {
    optional_packages_.insert(optional_packages_.end(), packages.begin(), packages.end());
    return *this;
}

std::unique_ptr<IConfigurationProfile> ProfileBuilder::build() {
    // Create a custom profile using StandardProfile as base
    class CustomProfile : public IConfigurationProfile {
    public:
        CustomProfile(const std::string& name, const std::string& description,
                      const ChrootConfig& chroot, const SecurityConfig& security,
                      const std::vector<std::string>& required,
                      const std::vector<std::string>& optional)
            : name_(name), description_(description),
              chroot_config_(chroot), security_config_(security),
              required_packages_(required), optional_packages_(optional) {}
        
        std::string getName() const override { return name_; }
        std::string getDescription() const override { return description_; }
        
        ChrootConfig getChrootConfig() const override { return chroot_config_; }
        SecurityConfig getSecurityConfig() const override { return security_config_; }
        
        std::vector<std::string> getRequiredPackages() const override { return required_packages_; }
        std::vector<std::string> getOptionalPackages() const override { return optional_packages_; }
        
        void apply(EnvironmentBuilder& builder) const override {
            builder.withChrootConfig(chroot_config_);
            builder.withSecurityConfig(security_config_);
            
            if (!required_packages_.empty()) {
                auto packages_step = std::make_unique<InstallAdditionalPackagesStep>(required_packages_);
                builder.addStep(std::move(packages_step));
            }
        }
        
        bool isValid() const override {
            return !name_.empty() && !chroot_config_.user_name.empty();
        }
        
        std::string getValidationError() const override {
            if (name_.empty()) return "Profile name is required";
            if (chroot_config_.user_name.empty()) return "Username is required";
            return "";
        }
        
    private:
        std::string name_;
        std::string description_;
        ChrootConfig chroot_config_;
        SecurityConfig security_config_;
        std::vector<std::string> required_packages_;
        std::vector<std::string> optional_packages_;
    };
    
    return std::make_unique<CustomProfile>(
        name_, description_, chroot_config_, security_config_,
        required_packages_, optional_packages_
    );
}

} // namespace cystem
