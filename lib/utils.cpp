#include "utils.h"
#include <algorithm>
#include <cctype>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>

namespace cystem {

// ============================================================================
// Logger Mixin Implementation
// ============================================================================

std::mutex LoggerMixin::log_mutex_;

LoggerMixin::LoggerMixin() : log_level_(LogLevel::INFO) {}

LoggerMixin::LoggerMixin(const std::string& component_name) 
    : component_name_(component_name), log_level_(LogLevel::INFO) {}

void LoggerMixin::setLogLevel(LogLevel level) {
    log_level_ = level;
}

LoggerMixin::LogLevel LoggerMixin::getLogLevel() const {
    return log_level_;
}

void LoggerMixin::setComponentName(const std::string& name) {
    component_name_ = name;
}

std::string LoggerMixin::formatMessage(LogLevel level, const std::string& message) const {
    std::ostringstream oss;
    oss << "[" << getCurrentTimestamp() << "] ";
    oss << "[" << logLevelToString(level) << "]";
    
    if (!component_name_.empty()) {
        oss << " [" << component_name_ << "]";
    }
    
    oss << ": " << message;
    return oss.str();
}

void LoggerMixin::debug(const std::string& message) {
    log(LogLevel::DEBUG, message);
}

void LoggerMixin::info(const std::string& message) {
    log(LogLevel::INFO, message);
}

void LoggerMixin::warning(const std::string& message) {
    log(LogLevel::WARNING, message);
}

void LoggerMixin::error(const std::string& message) {
    log(LogLevel::ERROR, message);
}

void LoggerMixin::critical(const std::string& message) {
    log(LogLevel::CRITICAL, message);
}

void LoggerMixin::log(LogLevel level, const std::string& message) {
    if (level < log_level_) return;
    writeLog(level, message);
}

void LoggerMixin::writeLog(LogLevel level, const std::string& message) {
    std::lock_guard<std::mutex> lock(log_mutex_);
    
    std::string formatted = formatMessage(level, message);
    
    // Write to stderr for ERROR and CRITICAL, stdout for others
    if (level == LogLevel::ERROR || level == LogLevel::CRITICAL) {
        std::cerr << formatted << std::endl;
    } else {
        std::cout << formatted << std::endl;
    }
    
    // Also write to log file
    std::string log_file_path = "/opt/cystem/logs/cystem.log";
    std::ofstream log_file(log_file_path, std::ios::app);
    if (log_file.is_open()) {
        log_file << formatted << std::endl;
    }
}

std::string LoggerMixin::getCurrentTimestamp() {
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()) % 1000;
    
    std::ostringstream oss;
    oss << std::put_time(std::localtime(&time), "%Y-%m-%d %H:%M:%S");
    oss << "." << std::setfill('0') << std::setw(3) << ms.count();
    
    return oss.str();
}

const char* LoggerMixin::logLevelToString(LogLevel level) {
    switch (level) {
        case LogLevel::DEBUG:   return "DEBUG";
        case LogLevel::INFO:    return "INFO";
        case LogLevel::WARNING: return "WARNING";
        case LogLevel::ERROR:   return "ERROR";
        case LogLevel::CRITICAL: return "CRITICAL";
        default:                return "UNKNOWN";
    }
}

// ============================================================================
// ProcessResult Implementation
// ============================================================================

ProcessResult ProcessResult::fromCommand(int exit_code, 
                                          const std::string& stdout, 
                                          const std::string& stderr,
                                          std::chrono::duration<double> duration) {
    ProcessResult result;
    result.exit_code = exit_code;
    result.stdout = stdout;
    result.stderr = stderr;
    result.success = (exit_code == 0);
    result.duration = duration;
    return result;
}

// ============================================================================
// ProcessRunner Implementation
// ============================================================================

ProcessRunner::ProcessRunner() : LoggerMixin("ProcessRunner") {}

ProcessRunner::ProcessRunner(const std::string& working_directory) 
    : LoggerMixin("ProcessRunner"), working_directory_(working_directory) {}

ProcessResult ProcessRunner::run(const std::string& command, int timeout_seconds) {
    auto start = std::chrono::steady_clock::now();
    
    FILE* pipe = popen(command.c_str(), "r");
    if (!pipe) {
        return ProcessResult::fromCommand(-1, "", "Failed to execute command", 
                                          std::chrono::duration<double>::zero());
    }
    
    char buffer[4096];
    std::string stdout_result;
    std::string stderr_result;
    
    // Read stdout
    while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
        stdout_result += buffer;
    }
    
    int exit_code = pclose(pipe);
    
    auto end = std::chrono::steady_clock::now();
    auto duration = end - start;
    
    // Convert exit code
    if (WIFEXITED(exit_code)) {
        exit_code = WEXITSTATUS(exit_code);
    } else {
        exit_code = -1;
    }
    
    return ProcessResult::fromCommand(exit_code, stdout_result, stderr_result, duration);
}

ProcessResult ProcessRunner::run(const std::vector<std::string>& args, 
                                  int timeout_seconds) {
    if (args.empty()) {
        return ProcessResult::fromCommand(-1, "", "No command specified",
                                          std::chrono::duration<double>::zero());
    }
    
    // Build command string
    std::string command = args[0];
    for (size_t i = 1; i < args.size(); i++) {
        command += " \"" + args[i] + "\"";
    }
    
    return run(command, timeout_seconds);
}

ProcessResult ProcessRunner::runInChroot(const std::string& chroot_path,
                                          const std::vector<std::string>& args,
                                          int timeout_seconds) {
    if (args.empty()) {
        return ProcessResult::fromCommand(-1, "", "No command specified",
                                          std::chrono::duration<double>::zero());
    }
    
    std::string command = "chroot " + chroot_path;
    
    for (const auto& arg : args) {
        command += " \"" + arg + "\"";
    }
    
    return run(command, timeout_seconds);
}

ProcessResult ProcessRunner::runAsUser(const std::string& username,
                                        const std::string& command,
                                        int timeout_seconds) {
    std::string full_command = "su - " + username + " -c \"" + command + "\"";
    return run(full_command, timeout_seconds);
}

bool ProcessRunner::commandExists(const std::string& command) {
    std::string check_cmd = "command -v " + command + " >/dev/null 2>&1";
    int result = system(check_cmd.c_str());
    return (result == 0);
}

std::string ProcessRunner::getCommandOutput(const std::string& command) {
    ProcessResult result = run(command);
    return result.stdout;
}

void ProcessRunner::setWorkingDirectory(const std::string& path) {
    working_directory_ = path;
}

std::string ProcessRunner::getWorkingDirectory() const {
    return working_directory_;
}

// ============================================================================
// MountManager Implementation
// ============================================================================

MountManager::MountManager() : LoggerMixin("MountManager") {}

MountManager::~MountManager() {
    unmountAll();
}

bool MountManager::mountProc(const std::string& chroot_path) {
    std::string target = chroot_path + "/proc";
    return mount("proc", target, "proc", MS_NOSUID | MS_NOEXEC | MS_NODEV, "");
}

bool MountManager::mountSys(const std::string& chroot_path) {
    std::string target = chroot_path + "/sys";
    return mount("sys", target, "sysfs", MS_NOSUID | MS_NOEXEC | MS_NODEV, "");
}

bool MountManager::mountDev(const std::string& chroot_path) {
    std::string target = chroot_path + "/dev";
    return bindMount("/dev", target, true);
}

bool MountManager::mountFilesystem(const std::string& source, const std::string& target,
                                    const std::string& fs_type, unsigned long flags,
                                    const std::string& options) {
    if (!createDirectory(target)) {
        error("Failed to create mount point: " + target);
        return false;
    }
    
    int result = mount(source.c_str(), target.c_str(), fs_type.c_str(), flags, 
                       options.empty() ? nullptr : options.c_str());
    
    if (result != 0) {
        error("Failed to mount " + source + " to " + target + ": " + strerror(errno));
        return false;
    }
    
    addMountPoint(target);
    info("Mounted " + source + " to " + target);
    return true;
}

bool MountManager::bindMount(const std::string& source, const std::string& target,
                              bool read_only) {
    unsigned long flags = MS_BIND | MS_NOSUID | MS_NOEXEC;
    if (read_only) {
        flags |= MS_RDONLY;
    }
    
    if (!createDirectory(target)) {
        error("Failed to create bind mount point: " + target);
        return false;
    }
    
    int result = mount(source.c_str(), target.c_str(), "", flags, nullptr);
    
    if (result != 0) {
        error("Failed to bind mount " + source + " to " + target + ": " + strerror(errno));
        return false;
    }
    
    addMountPoint(target);
    info("Bind mounted " + source + " to " + target + (read_only ? " (ro)" : " (rw)"));
    return true;
}

bool MountManager::unmount(const std::string& path) {
    if (!isMounted(path)) {
        warning("Path is not mounted: " + path);
        return true;
    }
    
    int result = ::umount(path.c_str());
    
    if (result != 0) {
        error("Failed to unmount " + path + ": " + strerror(errno));
        return false;
    }
    
    removeMountPoint(path);
    info("Unmounted " + path);
    return true;
}

bool MountManager::lazyUnmount(const std::string& path) {
    if (!isMounted(path)) {
        return true;
    }
    
    int result = ::umount2(path.c_str(), MNT_DETACH);
    
    if (result != 0) {
        error("Failed to lazy unmount " + path + ": " + strerror(errno));
        return false;
    }
    
    removeMountPoint(path);
    info("Lazy unmounted " + path);
    return true;
}

bool MountManager::isMounted(const std::string& path) {
    std::string mounts_path = "/proc/self/mounts";
    std::ifstream mounts(mounts_path);
    
    if (!mounts.is_open()) {
        return false;
    }
    
    std::string line;
    while (std::getline(mounts, line)) {
        // Check if path is in mount line
        if (line.find(path) != std::string::npos) {
            return true;
        }
    }
    
    return false;
}

std::vector<std::string> MountManager::getMountPoints(const std::string& path) {
    std::vector<std::string> result;
    std::string mounts_path = "/proc/self/mounts";
    std::ifstream mounts(mounts_path);
    
    if (!mounts.is_open()) {
        return result;
    }
    
    std::string line;
    while (std::getline(mounts, line)) {
        if (line.find(path) != std::string::npos) {
            // Extract mount point (second field)
            size_t first_space = line.find(' ');
            if (first_space != std::string::npos) {
                size_t second_space = line.find(' ', first_space + 1);
                if (second_space != std::string::npos) {
                    result.push_back(line.substr(first_space + 1, second_space - first_space - 1));
                }
            }
        }
    }
    
    return result;
}

void MountManager::unmountAll() {
    for (const auto& mount_point : mounted_paths_) {
        if (isMounted(mount_point)) {
            lazyUnmount(mount_point);
        }
    }
    mounted_paths_.clear();
}

void MountManager::addMountPoint(const std::string& path) {
    if (std::find(mounted_paths_.begin(), mounted_paths_.end(), path) == mounted_paths_.end()) {
        mounted_paths_.push_back(path);
    }
}

void MountManager::removeMountPoint(const std::string& path) {
    mounted_paths_.erase(
        std::remove(mounted_paths_.begin(), mounted_paths_.end(), path),
        mounted_paths_.end()
    );
}

bool MountManager::pathExists(const std::string& path) const {
    struct stat st;
    return (stat(path.c_str(), &st) == 0);
}

bool MountManager::createDirectory(const std::string& path) const {
    return std::filesystem::create_directories(path);
}

bool MountManager::removeDirectory(const std::string& path) const {
    try {
        std::filesystem::remove_all(path);
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

// ============================================================================
// String Utilities Implementation
// ============================================================================

std::string join(const std::vector<std::string>& strings, const std::string& delimiter) {
    if (strings.empty()) return "";
    
    std::ostringstream oss;
    for (size_t i = 0; i < strings.size(); i++) {
        oss << strings[i];
        if (i < strings.size() - 1) {
            oss << delimiter;
        }
    }
    return oss.str();
}

std::vector<std::string> split(const std::string& str, char delimiter) {
    std::vector<std::string> tokens;
    std::string token;
    std::istringstream iss(str);
    
    while (std::getline(iss, token, delimiter)) {
        tokens.push_back(token);
    }
    
    return tokens;
}

std::string trim(const std::string& str) {
    size_t start = str.find_first_not_of(" \t\n\r");
    if (start == std::string::npos) return "";
    
    size_t end = str.find_last_not_of(" \t\n\r");
    return str.substr(start, end - start + 1);
}

std::string toLower(const std::string& str) {
    std::string result = str;
    std::transform(result.begin(), result.end(), result.begin(),
                   [](unsigned char c) { return std::tolower(c); });
    return result;
}

std::string toUpper(const std::string& str) {
    std::string result = str;
    std::transform(result.begin(), result.end(), result.begin(),
                   [](unsigned char c) { return std::toupper(c); });
    return result;
}

bool startsWith(const std::string& str, const std::string& prefix) {
    if (str.length() < prefix.length()) return false;
    return str.compare(0, prefix.length(), prefix) == 0;
}

bool endsWith(const std::string& str, const std::string& suffix) {
    if (str.length() < suffix.length()) return false;
    return str.compare(str.length() - suffix.length(), suffix.length(), suffix) == 0;
}

std::string replaceAll(const std::string& str, const std::string& from, 
                       const std::string& to) {
    if (from.empty()) return str;
    
    std::string result = str;
    size_t pos = 0;
    
    while ((pos = result.find(from, pos)) != std::string::npos) {
        result.replace(pos, from.length(), to);
        pos += to.length();
    }
    
    return result;
}

// ============================================================================
// File Utilities Implementation
// ============================================================================

std::string readFile(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        return "";
    }
    
    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

bool writeFile(const std::string& path, const std::string& content) {
    std::ofstream file(path);
    if (!file.is_open()) {
        return false;
    }
    
    file << content;
    return file.good();
}

bool appendFile(const std::string& path, const std::string& content) {
    std::ofstream file(path, std::ios::app);
    if (!file.is_open()) {
        return false;
    }
    
    file << content;
    return file.good();
}

bool fileExists(const std::string& path) {
    struct stat st;
    return (stat(path.c_str(), &st) == 0) && S_ISREG(st.st_mode);
}

bool isDirectory(const std::string& path) {
    struct stat st;
    return (stat(path.c_str(), &st) == 0) && S_ISDIR(st.st_mode);
}

uint64_t getFileSize(const std::string& path) {
    struct stat st;
    if (stat(path.c_str(), &st) != 0) {
        return 0;
    }
    return st.st_size;
}

uint64_t getAvailableSpace(const std::string& path) {
    struct statvfs st;
    if (statvfs(path.c_str(), &st) != 0) {
        return 0;
    }
    return static_cast<uint64_t>(st.f_bavail) * st.f_frsize;
}

// ============================================================================
// Validation Utilities Implementation
// ============================================================================

bool isValidPort(int port) {
    return port > 0 && port <= 65535;
}

bool isValidUsername(const std::string& username) {
    if (username.empty() || username.length() > 32) {
        return false;
    }
    
    // First character must be letter
    if (!std::isalpha(username[0])) {
        return false;
    }
    
    // All characters must be alphanumeric or underscore/hyphen
    for (char c : username) {
        if (!std::isalnum(c) && c != '_' && c != '-') {
            return false;
        }
    }
    
    return true;
}

bool isAbsolutePath(const std::string& path) {
    return !path.empty() && path[0] == '/';
}

bool isNumeric(const std::string& str) {
    if (str.empty()) return false;
    
    for (char c : str) {
        if (!std::isdigit(c)) {
            return false;
        }
    }
    
    return true;
}

} // namespace cystem
