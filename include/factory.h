#ifndef CYSTEM_FACTORY_H
#define CYSTEM_FACTORY_H

#include "config.h"
#include "builder.h"
#include <string>
#include <memory>
#include <vector>
#include <functional>
#include <unordered_map>

namespace cystem {

/**
 * Configuration Profile Interface
 * Defines the interface for all configuration profiles
 */
class IConfigurationProfile {
public:
    virtual ~IConfigurationProfile() = default;
    
    virtual std::string getName() const = 0;
    virtual std::string getDescription() const = 0;
    
    virtual ChrootConfig getChrootConfig() const = 0;
    virtual SecurityConfig getSecurityConfig() const = 0;
    
    virtual std::vector<std::string> getRequiredPackages() const = 0;
    virtual std::vector<std::string> getOptionalPackages() const = 0;
    
    virtual void apply(EnvironmentBuilder& builder) const = 0;
    
    // Profile validation
    virtual bool isValid() const = 0;
    virtual std::string getValidationError() const = 0;
};

/**
 * Minimal Profile - Basic chroot with SSH
 */
class MinimalProfile : public IConfigurationProfile {
public:
    std::string getName() const override;
    std::string getDescription() const override;
    
    ChrootConfig getChrootConfig() const override;
    SecurityConfig getSecurityConfig() const override;
    
    std::vector<std::string> getRequiredPackages() const override;
    std::vector<std::string> getOptionalPackages() const override;
    
    void apply(EnvironmentBuilder& builder) const override;
    
    bool isValid() const override;
    std::string getValidationError() const override;
};

/**
 * Standard Profile - Full-featured chroot with web access
 */
class StandardProfile : public IConfigurationProfile {
public:
    std::string getName() const override;
    std::string getDescription() const override;
    
    ChrootConfig getChrootConfig() const override;
    SecurityConfig getSecurityConfig() const override;
    
    std::vector<std::string> getRequiredPackages() const override;
    std::vector<std::string> getOptionalPackages() const override;
    
    void apply(EnvironmentBuilder& builder) const override;
    
    bool isValid() const override;
    std::string getValidationError() const override;
};

/**
 * Secure Profile - Hardened security configuration
 */
class SecureProfile : public IConfigurationProfile {
public:
    std::string getName() const override;
    std::string getDescription() const override;
    
    ChrootConfig getChrootConfig() const override;
    SecurityConfig getSecurityConfig() const override;
    
    std::vector<std::string> getRequiredPackages() const override;
    std::vector<std::string> getOptionalPackages() const override;
    
    void apply(EnvironmentBuilder& builder) const override;
    
    bool isValid() const override;
    std::string getValidationError() const override;
};

/**
 * Development Profile - Development tools included
 */
class DevelopmentProfile : public IConfigurationProfile {
public:
    std::string getName() const override;
    std::string getDescription() const override;
    
    ChrootConfig getChrootConfig() const override;
    SecurityConfig getSecurityConfig() const override;
    
    std::vector<std::string> getRequiredPackages() const override;
    std::vector<std::string> getOptionalPackages() const override;
    
    void apply(EnvironmentBuilder& builder) const override;
    
    bool isValid() const override;
    std::string getValidationError() const override;
};

/**
 * Profile Factory - Factory Pattern Implementation
 * Creates and manages configuration profiles
 */
class ProfileFactory {
public:
    // Delete copy constructor and assignment operator
    ProfileFactory(const ProfileFactory&) = delete;
    ProfileFactory& operator=(const ProfileFactory&) = delete;
    
    // Get singleton instance
    static ProfileFactory& getInstance();
    
    // Register a profile
    void registerProfile(const std::string& name, 
                         std::function<std::unique_ptr<IConfigurationProfile>()> creator);
    
    // Unregister a profile
    void unregisterProfile(const std::string& name);
    
    // Create a profile by name
    std::unique_ptr<IConfigurationProfile> create(const std::string& name) const;
    
    // Create a profile with custom configuration
    std::unique_ptr<IConfigurationProfile> create(const std::string& name,
                                                   std::function<void(ChrootConfig&)> chroot_config,
                                                   std::function<void(SecurityConfig&)> security_config);
    
    // Check if profile exists
    bool hasProfile(const std::string& name) const;
    
    // Get all available profiles
    std::vector<std::string> getAvailableProfiles() const;
    
    // Get profile description
    std::string getProfileDescription(const std::string& name) const;
    
private:
    ProfileFactory();
    ~ProfileFactory() = default;
    
    void registerDefaultProfiles();
    
    std::unordered_map<std::string, std::function<std::unique_ptr<IConfigurationProfile>()>> creators_;
};

// ============================================================================
// Profile Builder Helper
// ============================================================================

/**
 * Helper class to build custom profiles
 */
class ProfileBuilder {
public:
    ProfileBuilder& withName(const std::string& name);
    ProfileBuilder& withDescription(const std::string& description);
    
    ProfileBuilder& withDistribution(const std::string& distribution);
    ProfileBuilder& withArchitecture(const std::string& architecture);
    ProfileBuilder& withMirror(const std::string& mirror);
    ProfileBuilder& withUserName(const std::string& username);
    ProfileBuilder& withSSHPublicKey(const std::string& key);
    
    ProfileBuilder& withSSHPort(int port);
    ProfileBuilder& withWebPort(int port);
    ProfileBuilder& enablePasswordAuth(bool enable);
    ProfileBuilder& enableRootLogin(bool enable);
    ProfileBuilder& enableFirewall(bool enable);
    ProfileBuilder& withMemoryLimit(int mb);
    ProfileBuilder& withProcessLimit(int limit);
    
    ProfileBuilder& addRequiredPackage(const std::string& package);
    ProfileBuilder& addRequiredPackages(const std::vector<std::string>& packages);
    ProfileBuilder& addOptionalPackage(const std::string& package);
    ProfileBuilder& addOptionalPackages(const std::vector<std::string>& packages);
    
    std::unique_ptr<IConfigurationProfile> build();
    
private:
    std::string name_;
    std::string description_;
    
    ChrootConfig chroot_config_;
    SecurityConfig security_config_;
    
    std::vector<std::string> required_packages_;
    std::vector<std::string> optional_packages_;
};

} // namespace cystem

#endif // CYSTEM_FACTORY_H
