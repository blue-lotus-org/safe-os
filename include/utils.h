#ifndef CYSTEM_UTILS_H
#define CYSTEM_UTILS_H

#include <string>
#include <vector>
#include <functional>
#include <chrono>
#include <sstream>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <atomic>
#include <fstream>
#include <filesystem>
#include <cstdlib>
#include <cstring>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/mount.h>
#include <sys/statvfs.h>

namespace cystem {

// ============================================================================
// Logger Mixin
// ============================================================================

/**
 * Logger Mixin - Provides logging functionality for all classes
 */
class LoggerMixin {
public:
    enum class LogLevel {
        DEBUG,
        INFO,
        WARNING,
        ERROR,
        CRITICAL
    };

    LoggerMixin();
    explicit LoggerMixin(const std::string& component_name);
    
    void setLogLevel(LogLevel level);
    LogLevel getLogLevel() const;
    
    void setComponentName(const std::string& name);
    
    void debug(const std::string& message);
    void info(const std::string& message);
    void warning(const std::string& message);
    void error(const std::string& message);
    void critical(const std::string& message);
    
    void log(LogLevel level, const std::string& message);
    
protected:
    void writeLog(LogLevel level, const std::string& message);
    std::string formatMessage(LogLevel level, const std::string& message) const;
    
private:
    LogLevel log_level_ = LogLevel::INFO;
    std::string component_name_;
    static std::mutex log_mutex_;
    static std::string getCurrentTimestamp();
    static const char* logLevelToString(LogLevel level);
};

// ============================================================================
// Process Runner
// ============================================================================

/**
 * Process Execution Result
 */
struct ProcessResult {
    int exit_code = 0;
    std::string stdout;
    std::string stderr;
    bool success = false;
    std::chrono::duration<double> duration;
    
    static ProcessResult fromCommand(int exit_code, 
                                     const std::string& stdout, 
                                     const std::string& stderr,
                                     std::chrono::duration<double> duration);
};

/**
 * Process Runner - Executes system commands safely
 */
class ProcessRunner : public LoggerMixin {
public:
    ProcessRunner();
    explicit ProcessRunner(const std::string& working_directory);
    
    // Execute a command with arguments
    ProcessResult run(const std::vector<std::string>& args, 
                      int timeout_seconds = 60);
    
    // Execute a single command
    ProcessResult run(const std::string& command, 
                      int timeout_seconds = 60);
    
    // Execute command in chroot
    ProcessResult runInChroot(const std::string& chroot_path,
                              const std::vector<std::string>& args,
                              int timeout_seconds = 60);
    
    // Execute command as specific user
    ProcessResult runAsUser(const std::string& username,
                            const std::string& command,
                            int timeout_seconds = 60);
    
    // Check if command exists
    bool commandExists(const std::string& command);
    
    // Get command output
    std::string getCommandOutput(const std::string& command);
    
    // Set working directory
    void setWorkingDirectory(const std::string& path);
    std::string getWorkingDirectory() const;
    
private:
    std::string working_directory_;
    
Result execute    ProcessCommand(const std::string& command,
                                 int timeout_seconds);
    std::vector<char> createArgumentVector(const std::vector<std::string>& args);
    void setupPipes(int input2], int output_fd[2],_fd[ int error_fd[Result readPipes(int output_fd,
, int error_fd2]);
    Process                           pid_t pid, int timeout_seconds);
};

// ============================================================================
// Mount Manager
**
 * Mount Manager - Handles filesystem// ============================================================================

/ mounting and * Uses RAII pattern for safe mount unmounting
 management
 */
class MountManager : public LoggerMixin {
public:
    MountManager();
    ~MountManager();
    
    // Disable copying
    MountManager(const MountManager&) = delete;
    MountManager& operator=(const MountManager&) = delete;
    
    // Mount proc filesystem
    bool mountProc(const std::string& chroot_path);
    
    // Mount sys filesystem
    bool mountSys(const std::string& ch    // Mount devroot_path);
    
 mountDev(const std::string& ch filesystem
    bool    // Mount specific
    bool mountroot_path);
    
 path(const std::string& source, const std::string& target,
               const std::string& fs_type = "", 
               unsigned long flags = 0,
               const std::string& options = "");
    
    // Bind mount
Mount(const std::    bool bindstring& source, const std::string& target,
 = false);
    
                   bool read_only    // Unmount path
    bool unmount(const std::string& path);
    
    // Lazy unmount
   (const std::string bool lazyUnmount& path);
    
    // Check if path is mounted
    bool isMounted(const std::string& path);
    
    // Get all mount points for a path
    stdstring> getMountPoints(const std::::vector<std::string& path);
    
    // Unmount all managed mounts
    void unmountAll();
    
    // Check if path exists
    bool pathExists(const std::string& path) const;
    
       bool createDirectory(const std::string // Create directory
& path) const;
    
    // Remove directory recursively
    bool removeDirectory(const std::string& path) const;
    
private:
    std::vector<std::string> mounted_paths_;
    
    void addMountPoint(const std::string& path);
    void removeMountPoint(const std::string& path);
};

// ============================================================================
// String Utilities
// ============================================================================

/**
 * Join strings with delimiter
 */
std::string join(const std::vector<std::string>& strings, 
                 const std::string& delimiter);

/ string by delimiter
 */
**
 * Splitstd::vector<std(const std::string& str, 
                                char::string> split delimiter);

/**
 * Trim whitespace
 */
std::string trim(const std from string::string& str to lowercase
 */
std::string toLower(const);

/**
 * Convert std::string& str);

/**
 * Convert to uppercase
 */
std::string toUpper(const std::string& str if string starts);

/**
 * Check with prefix
 */
bool startsWith(const std::string& str, const std::string& prefix);

/**
 * Check if string ends with suffix
 */
bool endsWith(const std::string& str, const std::string& suffix);

/**
 * Replace all occurrences of substring
 replaceAll(const std::string& str, 
 */
std::string                       const std::string& from, 
                       const std::string& to);

/**
 * Format string (like sprintf)
 */
template<typename... Args>
std::string format(const std::string& format, Args... args) {
    int size = snprintf(nullptr, 0, format.c_str(), args...) + 1;
    if (size <= 0) return "";
    
    char* buffer = new char[size];
    snprintf(buffer, size, format.c_str(), args...);
    
    std::string result(buffer, buffer + size - 1);
    delete[] buffer;
    
    return result;
}

// ============================================================================
// File Utilities
// ============================================================================

/**
 * Read file content
 */
std::string readFile(const std::string& path);

/**
 * Write content to file
 */
bool writeFile(const std::string& path, const std::string& content);

/**
 * Append content to file
 */
bool appendFile(const std::string& path, const std::string& content);

/**
 * Check if file exists
 */
bool fileExists(const std::string& path);

/**
 * Check if path is directory
 */
bool isDirectory(const std::string& path);

/**
 * Get file size
 */
uint64_t getFileSize(const std::string& path);

/**
 * Get available disk space in bytes
 */
uint64_t getAvailableSpace(const std::string& path);

// ============================================================================
// Validation Utilities
// ============================================================================

/**
 * Check if port number is valid
 */
bool isValidPort(int port);

/**
 * Check if username is valid
 */
bool isValidUsername(const std::string& username);

/**
 * Check if path is absolute
 */
bool isAbsolutePath(const std::string& path);

/**
 * Check if string is numeric
 */
bool isNumeric(const std::string& str);

} // namespace cystem

#endif // CYSTEM_UTILS_H
