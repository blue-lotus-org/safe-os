#ifndef CYSTEM_BUILDER_H
#define CYSTEM_BUILDER_H

#include "config.h"
#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <chrono>
#include <optional>

namespace cystem {

/**
 * Forward declarations
 */
class BuildContext;
class IBuildStep;

/**
 * Build Context - Stores state during the build process
 * Maintains data transfer between build steps
 */
class BuildContext {
public:
    BuildContext(const std::string& instance_name, const std::string& base_path);
    
    // Path getters
    std::string getInstanceName() const;
    std::string getBasePath() const;
    std::string getRootfsPath() const;
    std::string getConfigPath() const;
    std::string getLogsPath() const;
    std::string getDataPath() const;
    
    // Configuration accessors
    void setChrootConfig(const ChrootConfig& config);
    ChrootConfig getChrootConfig() const;
    
    void setSecurityConfig(const SecurityConfig& config);
    SecurityConfig getSecurityConfig() const;
    
    // State tracking
    void addMountedFilesystem(const std::string& path);
    std::vector<std::string> getMountedFilesystems() const;
    
    void addCreatedUser(const std::string& user);
    std::vector<std::string> getCreatedUsers() const;
    
    void addInstalledPackage(const std::string& package);
    std::vector<std::string> getInstalledPackages() const;
    
    // Timing
    void setStartTime();
    void setEndTime();
    std::chrono::duration<double> getDuration() const;
    
    // Status
    void setSuccess(bool success);
    bool isSuccess() const;
    void setErrorMessage(const std::string& message);
    std::string getErrorMessage() const;
    
    // Custom data storage
    void setCustomData(const std::string& key, const std::string& value);
    std::optional<std::string> getCustomData(const std::string& key) const;
    
    // Directory management
    bool ensureDirectories();
    
private:
    std::string instance_name_;
    std::string base_path_;
    
    std::string rootfs_path_;
    std::string config_path_;
    std::string logs_path_;
    std::string data_path_;
    
    ChrootConfig chroot_config_;
    SecurityConfig security_config_;
    
    std::vector<std::string> mounted_filesystems_;
    std::vector<std::string> created_users_;
    std::vector<std::string> installed_packages_;
    
    std::chrono::time_point<std::chrono::steady_clock> start_time_;
    std::chrono::time_point<std::chrono::steady_clock> end_time_;
    bool success_ = false;
    std::string error_message_;
    
    std::unordered_map<std::string, std::string> custom_data_;
};

/**
 * Build Step Interface - Abstract base class for all build steps
 */
class IBuildStep {
public:
    explicit IBuildStep(const std::string& name);
    virtual ~IBuildStep() = default;
    
    std::string getName() const;
    
    // Execute the build step
    virtual bool execute(BuildContext& context) = 0;
    
    // Rollback the build step
    virtual bool rollback(BuildContext& context) = 0;
    
    // Get dependency step names
    virtual std::vector<std::string> getDependencies() const;
    
    // Check if step can be executed
    virtual bool canExecute(BuildContext& context);
    
    // Validate preconditions
    virtual bool validatePreconditions(BuildContext& context);
    
protected:
    std::string name_;
};

/**
 * Environment Builder - Builder Pattern Main Class
 * Coordinates the execution of build steps
 */
class EnvironmentBuilder {
public:
    explicit EnvironmentBuilder(const std::string& instance_name);
    ~EnvironmentBuilder();
    
    // Prevent copying
    EnvironmentBuilder(const EnvironmentBuilder&) = delete;
    EnvironmentBuilder& operator=(const EnvironmentBuilder&) = delete;
    
    // Configuration setters
    EnvironmentBuilder& withChrootConfig(const ChrootConfig& config);
    EnvironmentBuilder& withSecurityConfig(const SecurityConfig& config);
    
    // Step management
    EnvironmentBuilder& addStep(std::unique_ptr<IBuildStep> step);
    EnvironmentBuilder& removeStep(const std::string& step_name);
    EnvironmentBuilder& clearSteps();
    
    // Build execution
    bool build();
    
    // Rollback
    bool rollback();
    
    // Context access
    std::shared_ptr<BuildContext> getContext() const;
    
    // Status
    bool isBuilt() const;
    std::string getLastError() const;
    
private:
    std::string instance_name_;
    std::shared_ptr<BuildContext> context_;
    
    std::vector<std::unique_ptr<IBuildStep>> steps_;
    std::unordered_map<std::string, bool> step_results_;
    
    bool built_ = false;
    std::string last_error_;
    
    bool checkDependencies(const IBuildStep& step);
    void cleanup();
};

// ============================================================================
// Concrete Build Steps
// ============================================================================

class ValidateHostStep : public IBuildStep {
public:
    ValidateHostStep();
    
    bool execute(BuildContext& context) override;
    bool rollback(BuildContext& context) override;
};

class CreateChrootFilesystemStep : public IBuildStep {
public:
    CreateChrootFilesystemStep();
    
    bool execute(BuildContext& context) override;
    bool rollback(BuildContext& context) override;
    
private:
    bool cleanupExisting(BuildContext& context);
};

class ConfigureHostnameStep : public IBuildStep {
public:
    ConfigureHostnameStep();
    
    bool execute(BuildContext& context) override;
    bool rollback(BuildContext& context) override;
};

class ConfigureNetworkStep : public IBuildStep {
public:
    ConfigureNetworkStep();
    
    bool execute(BuildContext& context) override;
    bool rollback(BuildContext& context) override;
};

class CreateUserStep : public IBuildStep {
public:
    CreateUserStep();
    
    bool execute(BuildContext& context) override;
    bool rollback(BuildContext& context) override;
};

class ConfigureSSHStep : public IBuildStep {
public:
    ConfigureSSHStep();
    
    bool execute(BuildContext& context) override;
    bool rollback(BuildContext& context) override;
};

class InstallAdditionalPackagesStep : public IBuildStep {
public:
    explicit InstallAdditionalPackagesStep(const std::vector<std::string>& packages = {});
    
    bool execute(BuildContext& context) override;
    bool rollback(BuildContext& context) override;
    
    void addPackage(const std::string& package);
    void addPackages(const std::vector<std::string>& packages);
    
private:
    std::vector<std::string> packages_;
};

class ApplySecurityHardeningStep : public IBuildStep {
public:
    ApplySecurityHardeningStep();
    
    bool execute(BuildContext& context) override;
    bool rollback(BuildContext& context) override;
};

class ConfigureFirewallStep : public IBuildStep {
public:
    ConfigureFirewallStep();
    
    bool execute(BuildContext& context) override;
    bool rollback(BuildContext& context) override;
};

class FinalizeBuildStep : public IBuildStep {
public:
    FinalizeBuildStep();
    
    bool execute(BuildContext& context) override;
    bool rollback(BuildContext& context) override;
};

// ============================================================================
// Builder Factory
// ============================================================================

/**
 * Create a default configured environment builder
 */
std::unique_ptr<EnvironmentBuilder> createDefaultBuilder(const std::string& instance_name);

/**
 * Create a minimal environment builder
 */
std::unique_ptr<EnvironmentBuilder> createMinimalBuilder(const std::string& instance_name);

/**
 * Create a security-focused environment builder
 */
std::unique_ptr<EnvironmentBuilder> createSecureBuilder(const std::string& instance_name);

} // namespace cystem

#endif // CYSTEM_BUILDER_H
