#ifndef CYSTEM_OBSERVER_H
#define CYSTEM_OBSERVER_H

#include <string>
#include <functional>
#include <memory>
#include <vector>
#include <chrono>
#include <mutex>
#include <atomic>

namespace cystem {

// ============================================================================
// Event Types
// ============================================================================

/**
 * Event Types Enumeration
 */
enum class EventType {
    // Build events
    BUILD_STARTED,
    BUILD_STEP_COMPLETED,
    BUILD_STEP_FAILED,
    BUILD_COMPLETED,
    BUILD_FAILED,
    
    // Service events
    SERVICE_STARTED,
    SERVICE_STOPPED,
    SERVICE_RESTARTED,
    SERVICE_FAILED,
    
    // Security events
    AUTHENTICATION_SUCCESS,
    AUTHENTICATION_FAILURE,
    FIREWALL_BLOCKED,
    SUSPICIOUS_ACTIVITY,
    
    // System events
    MOUNT_ADDED,
    MOUNT_REMOVED,
    CONFIG_CHANGED,
    
    // Generic
    INFO,
    WARNING,
    ERROR
};

/**
 * Event Structure
 */
struct Event {
    EventType type;
    std::string source;
    std::string message;
    std::chrono::time_point<std::chrono::system_clock> timestamp;
    int severity;  // 0-10, higher is more severe
    std::string data;
    
    static Event create(EventType type, const std::string& source, 
                        const std::string& message, int severity = 0,
                        const std::string& data = "");
};

// ============================================================================
// Observer Interface
// ============================================================================

/**
 * Observer Interface - Receives events
 */
class IEventObserver {
public:
    virtual ~IEventObserver() = default;
    
    // Called when an event occurs
    virtual void onEvent(const Event& event) = 0;
    
    // Get observer priority (higher = receives events first)
    virtual int getPriority() const;
    
    // Check if observer should receive this event type
    virtual bool acceptsEventType(EventType type) const;
    
    // Get observer name
    virtual std::string getName() const;
};

// ============================================================================
// Concrete Observers
// ============================================================================

/**
 * File Logger - Logs events to file
 */
class FileLogger : public IEventObserver {
public:
    explicit FileLogger(const std::string& log_file_path = "/opt/cystem/logs/audit.log");
    ~FileLogger() override;
    
    void onEvent(const Event& event) override;
    
    int getPriority() const override;
    std::string getName() const override;
    
    // Set log file path
    void setLogFile(const std::string& path);
    
    // Set minimum severity to log
    void setMinSeverity(int severity);
    
    // Get log file path
    std::string getLogFile() const;
    
    // Flush logs
    void flush();
    
    // Rotate log file
    bool rotate(const std::string& backup_path);
    
private:
    std::string log_file_path_;
    int min_severity_ = 0;
    std::mutex file_mutex_;
    bool initialized_ = false;
    
    void ensureInitialized();
    std::string formatEvent(const Event& event) const;
};

/**
 * Console Logger - Logs events to console
 */
class ConsoleLogger : public IEventObserver {
public:
    ConsoleLogger();
    
    void onEvent(const Event& event) override;
    
    int getPriority() const override;
    std::string getName() const override;
    
    // Set minimum severity to display
    void setMinSeverity(int severity);
    
    // Enable/disable colors
    void enableColors(bool enable);
    
    // Set output stream
    void setOutputStream(std::ostream* stream);
    
private:
    int min_severity_ = 0;
    bool use_colors_ = true;
    std::ostream* output_stream_;
    
    std::string formatEvent(const Event& event) const;
    const char* getSeverityString(int severity) const;
    const char* getColor(int severity) const;
};

/**
 * Syslog Logger - Logs events to system logger
 */
class SyslogLogger : public IEventObserver {
public:
    SyslogLogger(const std::string& app_name = "cystem");
    ~SyslogLogger() override;
    
    void onEvent(const Event& event) override;
    
    int getPriority() const override;
    std::string getName() const override;
    
    // Set syslog facility
    void setFacility(int facility);
    
private:
    std::string app_name_;
    int facility_;
    bool initialized_ = false;
    
    void ensureInitialized();
    int mapSeverityToSyslog(int severity) const;
};

/**
 * Callback Observer - Calls function on events
 */
class CallbackObserver : public IEventObserver {
public:
    explicit CallbackObserver(std::function<void(const Event&)> callback,
                              const std::string& name = "CallbackObserver");
    
    void onEvent(const Event& event) override;
    
    int getPriority() const override;
    std::string getName() const override;
    
    // Set callback
    void setCallback(std::function<void(const Event&)> callback);
    
private:
    std::function<void(const Event&)> callback_;
    std::string name_;
};

// ============================================================================
// Event Subject (Observable)
// ============================================================================

/**
 * Event Subject - Manages observers and distributes events
 */
class EventSubject {
public:
    EventSubject();
    ~EventSubject();
    
    // Disable copying
    EventSubject(const EventSubject&) = delete;
    EventSubject& operator=(const EventSubject&) = delete;
    
    // Register observer
    void registerObserver(std::shared_ptr<IEventObserver> observer);
    
    // Unregister observer
    void unregisterObserver(std::shared_ptr<IEventObserver> observer);
    
    // Unregister by name
    void unregisterObserver(const std::string& name);
    
    // Notify all observers
    void notify(const Event& event);
    
    // Get observer count
    size_t getObserverCount() const;
    
    // Check if observer exists
    bool hasObserver(const std::string& name) const;
    
    // Get all observer names
    std::vector<std::string> getObserverNames() const;
    
private:
    std::vector<std::shared_ptr<IEventObserver>> observers_;
    std::mutex mutex_;
};

// ============================================================================
// Event Logger (Facade)
// ============================================================================

/**
 * Event Logger - High-level interface for event logging
 */
class EventLogger {
public:
    // Get singleton instance
    static EventLogger& getInstance();
    
    // Delete copy constructor and assignment operator
    EventLogger(const EventLogger&) = delete;
    EventLogger& operator=(const EventLogger&) = delete;
    
    // Initialize default loggers
    void initialize();
    void initialize(const std::string& log_file_path);
    
    // Log events
    void log(EventType type, const std::string& source, 
             const std::string& message, int severity = 0,
             const std::string& data = "");
    
    // Convenience methods
    void debug(const std::string& source, const std::string& message);
    void info(const std::string& source, const std::string& message);
    void warning(const std::string& source, const std::string& message);
    void error(const std::string& source, const std::string& message);
    
    // Build events
    void buildStarted(const std::string& instance_name);
    void buildStepCompleted(const std::string& step_name);
    void buildStepFailed(const std::string& step_name, const std::string& error);
    void buildCompleted(const std::string& instance_name);
    void buildFailed(const std::string& instance_name, const std::string& error);
    
    // Security events
    void authSuccess(const std::string& username, const std::string& source);
    void authFailure(const std::string& username, const std::string& source,
                     const std::string& reason);
    void firewallBlocked(const std::string& ip, const std::string& port);
    
    // Service events
    void serviceStarted(const std::string& service_name);
    void serviceStopped(const std::string& service_name);
    void serviceFailed(const std::string& service_name, const std::string& error);
    
    // Add custom observer
    void addObserver(std::shared_ptr<IEventObserver> observer);
    
    // Remove observer
    void removeObserver(const std::string& name);
    
    // Get subject
    EventSubject& getSubject();
    
private:
    EventLogger();
    ~EventLogger();
    
    EventSubject subject_;
    bool initialized_ = false;
    
    void ensureInitialized();
};

} // namespace cystem

#endif // CYSTEM_OBSERVER_H
