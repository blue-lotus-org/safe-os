#include "config.h"
#include <fstream>
#include <sstream>
#include <filesystem>
#include <algorithm>
#include <stdexcept>

namespace cystem {

// ============================================================================
// SecurityConfig Implementation
// ============================================================================

std::string SecurityConfig::toJson() const {
    std::ostringstream oss;
    oss << "{";
    oss << "\"ssh_port\":" << ssh_port << ",";
    oss << "\"web_port\":" << web_port << ",";
    oss << "\"enable_password_auth\":" << (enable_password_auth ? "true" : "false") << ",";
    oss << "\"enable_root_login\":" << (enable_root_login ? "true" : "false") << ",";
    oss << "\"max_auth_tries\":" << max_auth_tries << ",";
    oss << "\"client_alive_interval\":" << client_alive_interval << ",";
    oss << "\"strict_modes\":" << (strict_modes ? "true" : "false") << ",";
    oss << "\"use_ufw\":" << (use_ufw ? "true" : "false") << ",";
    oss << "\"enable_fail2ban\":" << (enable_fail2ban ? "true" : "false") << ",";
    oss << "\"cgroup_enabled\":" << (cgroup_enabled ? "true" : "false") << ",";
    oss << "\"memory_limit_mb\":" << memory_limit_mb << ",";
    oss << "\"cpu_limit_percent\":" << cpu_limit_percent << ",";
    oss << "\"max_processes\":" << max_processes << ",";
    oss << "\"app_armor_enabled\":" << (app_armor_enabled ? "true" : "false");
    oss << "}";
    return oss.str();
}

SecurityConfig SecurityConfig::fromJson(const std::string& json) {
    SecurityConfig config;
    // Simple JSON parsing for configuration
    // In production, use a proper JSON library
    
    auto findValue = [&json](const std::string& key) -> std::string {
        std::string search = "\"" + key + "\":";
        size_t pos = json.find(search);
        if (pos == std::string::npos) return "";
        
        size_t valueStart = pos + search.length();
        // Skip whitespace
        while (valueStart < json.length() && json[valueStart] == ' ') valueStart++;
        
        // Determine value type
        if (valueStart >= json.length()) return "";
        
        std::string value;
        if (json[valueStart] == '"') {
            // String value
            valueStart++;
            size_t valueEnd = json.find("\"", valueStart);
            if (valueEnd != std::string::npos) {
                value = json.substr(valueStart, valueEnd - valueStart);
            }
        } else if (json[valueStart] == 't' || json[valueStart] == 'f') {
            // Boolean value
            size_t valueEnd = json.find(",", valueStart);
            if (valueEnd == std::string::npos) valueEnd = json.find("}", valueStart);
            value = json.substr(valueStart, valueEnd - valueStart);
        } else {
            // Numeric value
            size_t valueEnd = valueStart;
            while (valueEnd < json.length() && 
                   (isdigit(json[valueEnd]) || json[valueEnd] == '.')) {
                valueEnd++;
            }
            value = json.substr(valueStart, valueEnd - valueStart);
        }
        
        return value;
    };
    
    std::string val;
    
    val = findValue("ssh_port");
    if (!val.empty()) config.ssh_port = std::stoi(val);
    
    val = findValue("web_port");
    if (!val.empty()) config.web_port = std::stoi(val);
    
    val = findValue("enable_password_auth");
    if (!val.empty()) config.enable_password_auth = (val == "true");
    
    val = findValue("enable_root_login");
    if (!val.empty()) config.enable_root_login = (val == "true");
    
    val = findValue("max_auth_tries");
    if (!val.empty()) config.max_auth_tries = std::stoi(val);
    
    val = findValue("client_alive_interval");
    if (!val.empty()) config.client_alive_interval = std::stoi(val);
    
    val = findValue("strict_modes");
    if (!val.empty()) config.strict_modes = (val == "true");
    
    val = findValue("use_ufw");
    if (!val.empty()) config.use_ufw = (val == "true");
    
    val = findValue("enable_fail2ban");
    if (!val.empty()) config.enable_fail2ban = (val == "true");
    
    val = findValue("cgroup_enabled");
    if (!val.empty()) config.cgroup_enabled = (val == "true");
    
    val = findValue("memory_limit_mb");
    if (!val.empty()) config.memory_limit_mb = std::stoi(val);
    
    val = findValue("cpu_limit_percent");
    if (!val.empty()) config.cpu_limit_percent = std::stoi(val);
    
    val = findValue("max_processes");
    if (!val.empty()) config.max_processes = std::stoi(val);
    
    val = findValue("app_armor_enabled");
    if (!val.empty()) config.app_armor_enabled = (val == "true");
    
    return config;
}

// ============================================================================
// ChrootConfig Implementation
// ============================================================================

std::string ChrootConfig::toJson() const {
    std::ostringstream oss;
    oss << "{";
    oss << "\"architecture\":\"" << architecture << "\",";
    oss << "\"distribution\":\"" << distribution << "\",";
    oss << "\"mirror\":\"" << mirror << "\",";
    oss << "\"variant\":\"" << variant << "\",";
    oss << "\"user_name\":\"" << user_name << "\",";
    
    oss << "\"packages\":[";
    for (size_t i = 0; i < packages.size(); i++) {
        oss << "\"" << packages[i] << "\"";
        if (i < packages.size() - 1) oss << ",";
    }
    oss << "]";
    
    oss << "}";
    return oss.str();
}

ChrootConfig ChrootConfig::fromJson(const std::string& json) {
    ChrootConfig config;
    
    auto findValue = [&json](const std::string& key) -> std::string {
        std::string search = "\"" + key + "\":";
        size_t pos = json.find(search);
        if (pos == std::string::npos) return "";
        
        size_t valueStart = pos + search.length();
        while (valueStart < json.length() && json[valueStart] == ' ') valueStart++;
        
        if (valueStart >= json.length()) return "";
        
        std::string value;
        if (json[valueStart] == '"') {
            valueStart++;
            size_t valueEnd = json.find("\"", valueStart);
            if (valueEnd != std::string::npos) {
                value = json.substr(valueStart, valueEnd - valueStart);
            }
        }
        return value;
    };
    
    std::string val;
    
    val = findValue("architecture");
    if (!val.empty()) config.architecture = val;
    
    val = findValue("distribution");
    if (!val.empty()) config.distribution = val;
    
    val = findValue("mirror");
    if (!val.empty()) config.mirror = val;
    
    val = findValue("variant");
    if (!val.empty()) config.variant = val;
    
    val = findValue("user_name");
    if (!val.empty()) config.user_name = val;
    
    return config;
}

// ============================================================================
// CystemConfig Implementation
// ============================================================================

std::string CystemConfig::toJson() const {
    std::ostringstream oss;
    oss << "{";
    oss << "\"root_path\":\"" << root_path << "\",";
    oss << "\"instances_path\":\"" << instances_path << "\",";
    oss << "\"logs_path\":\"" << logs_path << "\",";
    oss << "\"config_path\":\"" << config_path << "\",";
    oss << "\"data_path\":\"" << data_path << "\",";
    oss << "\"security\":" << security.toJson() << ",";
    oss << "\"chroot\":" << chroot.toJson();
    oss << "}";
    return oss.str();
}

CystemConfig CystemConfig::fromJson(const std::string& json) {
    CystemConfig config;
    
    auto findSection = [&json](const std::string& key) -> std::string {
        std::string search = "\"" + key + "\":";
        size_t pos = json.find(search);
        if (pos == std::string::npos) return "";
        
        size_t braceStart = json.find("{", pos);
        if (braceStart == std::string::npos) return "";
        
        int braceCount = 0;
        size_t braceEnd = braceStart;
        for (size_t i = braceStart; i < json.length(); i++) {
            if (json[i] == '{') braceCount++;
            else if (json[i] == '}') {
                braceCount--;
                if (braceCount == 0) {
                    braceEnd = i;
                    break;
                }
            }
        }
        
        return json.substr(braceStart, braceEnd - braceStart + 1);
    };
    
    config.security = SecurityConfig::fromJson(findSection("security"));
    config.chroot = ChrootConfig::fromJson(findSection("chroot"));
    
    return config;
}

// ============================================================================
// ConfigManager Implementation
// ============================================================================

ConfigManager& ConfigManager::getInstance() {
    static ConfigManager instance;
    return instance;
}

ConfigManager::ConfigManager() {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (initialized_) return;
    
    // Set up default paths
    std::filesystem::path basePath = "/opt/cystem";
    
    if (std::filesystem::exists(basePath)) {
        config_.root_path = basePath.string();
    } else {
        // Use current executable directory
        std::filesystem::path execPath = std::filesystem::canonical("/proc/self/exe");
        basePath = execPath.parent_path().parent_path();
        config_.root_path = basePath.string();
    }
    
    config_.instances_path = (basePath / "instances").string();
    config_.logs_path = (basePath / "logs").string();
    config_.config_path = (basePath / "config").string();
    config_.data_path = (basePath / "data").string();
    
    // Create necessary directories
    for (const auto& path : {config_.instances_path, config_.logs_path, 
                             config_.config_path, config_.data_path}) {
        std::filesystem::create_directories(path);
    }
    
    initialized_ = true;
}

bool ConfigManager::loadConfig(const std::string& config_file) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (config_file.empty()) {
        // Use default config path
        std::string defaultConfig = config_.config_path + "/main.conf";
        if (!std::filesystem::exists(defaultConfig)) {
            return false;  // No config file to load
        }
        
        std::ifstream file(defaultConfig);
        if (!file.is_open()) {
            return false;
        }
        
        std::stringstream buffer;
        buffer << file.rdbuf();
        config_ = CystemConfig::fromJson(buffer.str());
    } else {
        if (!std::filesystem::exists(config_file)) {
            return false;
        }
        
        std::ifstream file(config_file);
        if (!file.is_open()) {
            return false;
        }
        
        std::stringstream buffer;
        buffer << file.rdbuf();
        config_ = CystemConfig::fromJson(buffer.str());
    }
    
    notifyConfigLoaded();
    return true;
}

bool ConfigManager::saveConfig(const std::string& config_file) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    std::string targetFile = config_file.empty() ? 
        (config_.config_path + "/main.conf") : config_file;
    
    std::ofstream file(targetFile);
    if (!file.is_open()) {
        return false;
    }
    
    file << config_.toJson();
    return true;
}

CystemConfig ConfigManager::getConfig() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return config_;
}

void ConfigManager::updateSecurityConfig(const std::function<void(SecurityConfig&)>& updater) {
    std::lock_guard<std::mutex> lock(mutex_);
    updater(config_.security);
    notifySecurityUpdated();
}

void ConfigManager::updateChrootConfig(const std::function<void(ChrootConfig&)>& updater) {
    std::lock_guard<std::mutex> lock(mutex_);
    updater(config_.chroot);
    notifyChrootUpdated();
}

void ConfigManager::addObserver(std::shared_ptr<IConfigObserver> observer) {
    std::lock_guard<std::mutex> lock(mutex_);
    observers_.push_back(observer);
}

void ConfigManager::removeObserver(std::shared_ptr<IConfigObserver> observer) {
    std::lock_guard<std::mutex> lock(mutex_);
    observers_.erase(
        std::remove_if(observers_.begin(), observers_.end(),
            [&observer](const std::weak_ptr<IConfigObserver>& weak) {
                if (weak.expired()) return true;
                return weak.lock() == observer;
            }),
        observers_.end()
    );
}

void ConfigManager::notifyConfigLoaded() {
    for (auto& weak : observers_) {
        if (auto obs = weak.lock()) {
            obs->onConfigLoaded(config_);
        }
    }
}

void ConfigManager::notifySecurityUpdated() {
    for (auto& weak : observers_) {
        if (auto obs = weak.lock()) {
            obs->onSecurityConfigUpdated(config_.security);
        }
    }
}

void ConfigManager::notifyChrootUpdated() {
    for (auto& weak : observers_) {
        if (auto obs = weak.lock()) {
            obs->onChrootConfigUpdated(config_.chroot);
        }
    }
}

std::string ConfigManager::getInstancesPath() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return config_.instances_path;
}

std::string ConfigManager::getLogsPath() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return config_.logs_path;
}

std::string ConfigManager::getConfigPath() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return config_.config_path;
}

} // namespace cystem
