#ifndef CYSTEM_CONFIG_H
#define CYSTEM_CONFIG_H

#include <string>
#include <vector>
#include <memory>
#include <mutex>
#include <optional>
#include <functional>

namespace cystem {

/**
 * Security Configuration Data Class
 * Stores all security-related settings for the chroot environment
 */
struct SecurityConfig {
    int ssh_port = 2222;
    int web_port = 8080;
    bool enable_password_auth = false;
    bool enable_root_login = false;
    int max_auth_tries = 3;
    int client_alive_interval = 300;
    bool strict_modes = true;
    bool use_ufw = true;
    bool enable_fail2ban = true;
    bool cgroup_enabled = true;
    int memory_limit_mb = 512;
    int cpu_limit_percent = 50;
    int max_processes = 100;
    bool app_armor_enabled = false;

    // Serialize to JSON
    std::string toJson() const;
    
    // Deserialize from JSON
    static SecurityConfig fromJson(const std::string& json);
};

/**
 * Chroot Configuration Data Class
 * Stores all chroot environment settings
 */
struct ChrootConfig {
    std::string architecture = "amd64";
    std::string distribution = "stable";
    std::string mirror = "http://deb.debian.org/debian";
    std::string variant = "minbase";
    std::string user_name = "cystem";
    std::optional<std::string> user_password;
    std::optional<std::string> ssh_public_key;
    std::vector<std::string> packages;

    // Serialize to JSON
    std::string toJson() const;
    
    // Deserialize from JSON
    static ChrootConfig fromJson(const std::string& json);
};

/**
 * Main Configuration Class
 * Combines all configuration components
 */
struct CystemConfig {
    std::string root_path = "/opt/cystem";
    std::string instances_path = "/opt/cystem/instances";
    std::string logs_path = "/opt/cystem/logs";
    std::string config_path = "/opt/cystem/config";
    std::string data_path = "/opt/cystem/data";

    SecurityConfig security;
    ChrootConfig chroot;

    // Serialize to JSON
    std::string toJson() const;
    
    // Deserialize from JSON
    static CystemConfig fromJson(const std::string& json);
};

/**
 * Configuration Observer Interface
 * Used for observer pattern implementation
 */
class IConfigObserver {
public:
    virtual ~IConfigObserver() = default;
    virtual void onConfigLoaded(const CystemConfig& config) = 0;
    virtual void onSecurityConfigUpdated(const SecurityConfig& config) = 0;
    virtual void onChrootConfigUpdated(const ChrootConfig& config) = 0;
};

/**
 * Configuration Manager - Singleton Pattern
 * Provides global configuration state management
 */
class ConfigManager {
public:
    // Delete copy constructor and assignment operator
    ConfigManager(const ConfigManager&) = delete;
    ConfigManager& operator=(const ConfigManager&) = delete;

    // Get singleton instance
    static ConfigManager& getInstance();

    // Load configuration from file
    bool loadConfig(const std::string& config_file = "");

    // Save configuration to file
    bool saveConfig(const std::string& config_file = "");

    // Get current configuration
    CystemConfig getConfig() const;

    // Update security configuration
    void updateSecurityConfig(const std::function<void(SecurityConfig&)>& updater);

    // Update chroot configuration
    void updateChrootConfig(const std::function<void(ChrootConfig&)>& updater);

    // Observer management
    void addObserver(std::shared_ptr<IConfigObserver> observer);
    void removeObserver(std::shared_ptr<IConfigObserver> observer);

    // Path getters
    std::string getInstancesPath() const;
    std::string getLogsPath() const;
    std::string getConfigPath() const;

private:
    ConfigManager();
    ~ConfigManager() = default;

    void notifyConfigLoaded();
    void notifySecurityUpdated();
    void notifyChrootUpdated();

    CystemConfig config_;
    std::vector<std::weak_ptr<IConfigObserver>> observers_;
    mutable std::mutex mutex_;
    bool initialized_ = false;
};

} // namespace cystem

#endif // CYSTEM_CONFIG_H
