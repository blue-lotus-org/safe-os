#include "observer.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <chrono>
#include <ctime>
#include <syslog.h>
#include <iostream>

namespace cystem {

// ============================================================================
// Event Implementation
// ============================================================================

Event Event::create(EventType type, const std::string& source, 
                    const std::string& message, int severity,
                    const std::string& data) {
    
    Event event;
    event.type = type;
    event.source = source;
    event.message = message;
    event.timestamp = std::chrono::system_clock::now();
    event.severity = severity;
    event.data = data;
    
    return event;
}

// ============================================================================
// IEventObserver Implementation
// ============================================================================

int IEventObserver::getPriority() const {
    return 0;
}

bool IEventObserver::acceptsEventType(EventType type) const {
    return true;  // Accept all by default
}

std::string IEventObserver::getName() const {
    return "AnonymousObserver";
}

// ============================================================================
// FileLogger Implementation
// ============================================================================

FileLogger::FileLogger(const std::string& log_file_path) 
    : log_file_path_(log_file_path) {}

FileLogger::~FileLogger() {
    flush();
}

void FileLogger::onEvent(const Event& event) {
    if (event.severity < min_severity_) {
        return;
    }
    
    std::lock_guard<std::mutex> lock(file_mutex_);
    
    ensureInitialized();
    
    std::ofstream log_file(log_file_path_, std::ios::app);
    if (log_file.is_open()) {
        log_file << formatEvent(event) << std::endl;
    }
}

int FileLogger::getPriority() const {
    return 100;  // High priority for file logging
}

std::string FileLogger::getName() const {
    return "FileLogger";
}

void FileLogger::setLogFile(const std::string& path) {
    std::lock_guard<std::mutex> lock(file_mutex_);
    log_file_path_ = path;
    initialized_ = false;
}

void FileLogger::setMinSeverity(int severity) {
    min_severity_ = severity;
}

std::string FileLogger::getLogFile() const {
    return log_file_path_;
}

void FileLogger::flush() {
    std::lock_guard<std::mutex> lock(file_mutex_);
    // File stream is opened in append mode each time, so no explicit flush needed
}

bool FileLogger::rotate(const std::string& backup_path) {
    std::lock_guard<std::mutex> lock(file_mutex_);
    
    try {
        if (std::filesystem::exists(log_file_path_)) {
            std::filesystem::rename(log_file_path_, backup_path);
            initialized_ = false;
            return true;
        }
        return true;  // No file to rotate
    } catch (const std::exception&) {
        return false;
    }
}

void FileLogger::ensureInitialized() {
    if (!initialized_) {
        // Ensure directory exists
        std::filesystem::path log_path(log_file_path_);
        if (log_path.has_parent_path()) {
            std::filesystem::create_directories(log_path.parent_path());
        }
        initialized_ = true;
    }
}

std::string FileLogger::formatEvent(const Event& event) const {
    auto time = std::chrono::system_clock::to_time_t(event.timestamp);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        event.timestamp.time_since_epoch()) % 1000;
    
    std::ostringstream oss;
    oss << std::put_time(std::localtime(&time), "%Y-%m-%d %H:%M:%S");
    oss << "." << std::setfill('0') << std::setw(3) << ms.count();
    oss << " [" << event.source << "] ";
    oss << event.message;
    
    if (!event.data.empty()) {
        oss << " [" << event.data << "]";
    }
    
    return oss.str();
}

// ============================================================================
// ConsoleLogger Implementation
// ============================================================================

ConsoleLogger::ConsoleLogger() : output_stream_(&std::cout) {}

void ConsoleLogger::onEvent(const Event& event) {
    if (event.severity < min_severity_) {
        return;
    }
    
    std::string formatted = formatEvent(event);
    
    if (output_stream_) {
        if (event.severity >= 7) {
            // High severity - stderr
            std::cerr << formatted << std::endl;
        } else {
            (*output_stream_) << formatted << std::endl;
        }
    }
}

int ConsoleLogger::getPriority() const {
    return 50;  // Medium priority
}

std::string ConsoleLogger::getName() const {
    return "ConsoleLogger";
}

void ConsoleLogger::setMinSeverity(int severity) {
    min_severity_ = severity;
}

void ConsoleLogger::enableColors(bool enable) {
    use_colors_ = enable;
}

void ConsoleLogger::setOutputStream(std::ostream* stream) {
    output_stream_ = stream;
}

std::string ConsoleLogger::formatEvent(const Event& event) const {
    auto time = std::chrono::system_clock::to_time_t(event.timestamp);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        event.timestamp.time_since_epoch()) % 1000;
    
    std::ostringstream oss;
    oss << std::put_time(std::localtime(&time), "%H:%M:%S");
    oss << "." << std::setfill('0') << std::setw(3) << ms.count();
    oss << " [" << event.source << "] ";
    oss << getSeverityString(event.severity) << ": ";
    oss << event.message;
    
    return oss.str();
}

const char* ConsoleLogger::getSeverityString(int severity) const {
    if (severity >= 10) return "CRITICAL";
    if (severity >= 7) return "ERROR";
    if (severity >= 4) return "WARNING";
    if (severity >= 1) return "INFO";
    return "DEBUG";
}

const char* ConsoleLogger::getColor(int severity) const {
    if (severity >= 10) return "\033[31m";  // Red
    if (severity >= 7) return "\033[91m";   // Light red
    if (severity >= 4) return "\033[93m";   // Yellow
    if (severity >= 1) return "\033[32m";   // Green
    return "\033[37m";  // White
}

// ============================================================================
// SyslogLogger Implementation
// ============================================================================

SyslogLogger::SyslogLogger(const std::string& app_name) 
    : app_name_(app_name), facility_(LOG_USER) {}

SyslogLogger::~SyslogLogger() {
    if (initialized_) {
        closelog();
    }
}

void SyslogLogger::onEvent(const Event& event) {
    ensureInitialized();
    
    int priority = mapSeverityToSyslog(event.severity);
    
    std::string formatted = "[" + event.source + "] " + event.message;
    
    syslog(priority, "%s", formatted.c_str());
}

int SyslogLogger::getPriority() const {
    return 10;  // Low priority
}

std::string SyslogLogger::getName() const {
    return "SyslogLogger";
}

void SyslogLogger::setFacility(int facility) {
    facility_ = facility;
}

void SyslogLogger::ensureInitialized() {
    if (!initialized_) {
        openlog(app_name_.c_str(), LOG_PID | LOG_CONS, facility_);
        initialized_ = true;
    }
}

int SyslogLogger::mapSeverityToSyslog(int severity) const {
    if (severity >= 10) return LOG_CRIT;
    if (severity >= 7) return LOG_ERR;
    if (severity >= 4) return LOG_WARNING;
    if (severity >= 1) return LOG_INFO;
    return LOG_DEBUG;
}

// ============================================================================
// CallbackObserver Implementation
// ============================================================================

CallbackObserver::CallbackObserver(std::function<void(const Event&)> callback,
                                   const std::string& name)
    : callback_(std::move(callback)), name_(name) {}

void CallbackObserver::onEvent(const Event& event) {
    if (callback_) {
        callback_(event);
    }
}

int CallbackObserver::getPriority() const {
    return 0;
}

std::string CallbackObserver::getName() const {
    return name_;
}

void CallbackObserver::setCallback(std::function<void(const Event&)> callback) {
    callback_ = std::move(callback);
}

// ============================================================================
// EventSubject Implementation
// ============================================================================

EventSubject::EventSubject() {}

EventSubject::~EventSubject() {
    std::lock_guard<std::mutex> lock(mutex_);
    observers_.clear();
}

void EventSubject::registerObserver(std::shared_ptr<IEventObserver> observer) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    // Check if already registered
    for (const auto& existing : observers_) {
        if (existing->getName() == observer->getName()) {
            return;  // Already registered
        }
    }
    
    observers_.push_back(std::move(observer));
}

void EventSubject::unregisterObserver(std::shared_ptr<IEventObserver> observer) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    observers_.erase(
        std::remove_if(observers_.begin(), observers_.end(),
            [&observer](const std::shared_ptr<IEventObserver>& existing) {
                return existing.get() == observer.get();
            }),
        observers_.end()
    );
}

void EventSubject::unregisterObserver(const std::string& name) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    observers_.erase(
        std::remove_if(observers_.begin(), observers_.end(),
            [&name](const std::shared_ptr<IEventObserver>& observer) {
                return observer->getName() == name;
            }),
        observers_.end()
    );
}

void EventSubject::notify(const Event& event) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    // Collect observers to notify (copy to avoid issues during iteration)
    std::vector<std::shared_ptr<IEventObserver>> to_notify;
    for (const auto& observer : observers_) {
        if (observer->acceptsEventType(event.type)) {
            to_notify.push_back(observer);
        }
    }
    
    // Sort by priority (higher first)
    std::sort(to_notify.begin(), to_notify.end(),
        [](const std::shared_ptr<IEventObserver>& a, 
           const std::shared_ptr<IEventObserver>& b) {
            return a->getPriority() > b->getPriority();
        });
    
    // Notify
    for (const auto& observer : to_notify) {
        observer->onEvent(event);
    }
}

size_t EventSubject::getObserverCount() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return observers_.size();
}

bool EventSubject::hasObserver(const std::string& name) const {
    std::lock_guard<std::mutex> lock(mutex_);
    
    for (const auto& observer : observers_) {
        if (observer->getName() == name) {
            return true;
        }
    }
    return false;
}

std::vector<std::string> EventSubject::getObserverNames() const {
    std::lock_guard<std::mutex> lock(mutex_);
    
    std::vector<std::string> names;
    for (const auto& observer : observers_) {
        names.push_back(observer->getName());
    }
    return names;
}

// ============================================================================
// EventLogger Implementation
// ============================================================================

EventLogger& EventLogger::getInstance() {
    static EventLogger instance;
    return instance;
}

EventLogger::EventLogger() {}

EventLogger::~EventLogger() {}

void EventLogger::initialize() {
    initialize("/opt/cystem/logs/audit.log");
}

void EventLogger::initialize(const std::string& log_file_path) {
    if (initialized_) {
        return;
    }
    
    // Add file logger
    auto file_logger = std::make_shared<FileLogger>(log_file_path);
    subject_.registerObserver(file_logger);
    
    // Add console logger
    auto console_logger = std::make_shared<ConsoleLogger>();
    subject_.registerObserver(console_logger);
    
    // Add syslog logger (if available)
    auto syslog_logger = std::make_shared<SyslogLogger>("cystem");
    subject_.registerObserver(syslog_logger);
    
    initialized_ = true;
}

void EventLogger::ensureInitialized() {
    if (!initialized_) {
        initialize();
    }
}

void EventLogger::log(EventType type, const std::string& source, 
                      const std::string& message, int severity,
                      const std::string& data) {
    ensureInitialized();
    
    Event event = Event::create(type, source, message, severity, data);
    subject_.notify(event);
}

void EventLogger::debug(const std::string& source, const std::string& message) {
    log(EventType::INFO, source, message, 0);
}

void EventLogger::info(const std::string& source, const std::string& message) {
    log(EventType::INFO, source, message, 1);
}

void EventLogger::warning(const std::string& source, const std::string& message) {
    log(EventType::WARNING, source, message, 4);
}

void EventLogger::error(const std::string& source, const std::string& message) {
    log(EventType::ERROR, source, message, 7);
}

void EventLogger::buildStarted(const std::string& instance_name) {
    log(EventType::BUILD_STARTED, "Builder", 
        "Build started for instance: " + instance_name, 1);
}

void EventLogger::buildStepCompleted(const std::string& step_name) {
    log(EventType::BUILD_STEP_COMPLETED, "Builder",
        "Build step completed: " + step_name, 2);
}

void EventLogger::buildStepFailed(const std::string& step_name, const std::string& error) {
    log(EventType::BUILD_STEP_FAILED, "Builder",
        "Build step failed: " + step_name + " - " + error, 7);
}

void EventLogger::buildCompleted(const std::string& instance_name) {
    log(EventType::BUILD_COMPLETED, "Builder",
        "Build completed for instance: " + instance_name, 2);
}

void EventLogger::buildFailed(const std::string& instance_name, const std::string& error) {
    log(EventType::BUILD_FAILED, "Builder",
        "Build failed for instance: " + instance_name + " - " + error, 9);
}

void EventLogger::authSuccess(const std::string& username, const std::string& source) {
    log(EventType::AUTHENTICATION_SUCCESS, "Security",
        "Authentication successful for user: " + username + " from " + source, 1);
}

void EventLogger::authFailure(const std::string& username, const std::string& source,
                              const std::string& reason) {
    log(EventType::AUTHENTICATION_FAILURE, "Security",
        "Authentication failed for user: " + username + " from " + source + 
        " - Reason: " + reason, 5);
}

void EventLogger::firewallBlocked(const std::string& ip, const std::string& port) {
    log(EventType::FIREWALL_BLOCKED, "Firewall",
        "Blocked connection from " + ip + " on port " + port, 4);
}

void EventLogger::serviceStarted(const std::string& service_name) {
    log(EventType::SERVICE_STARTED, "Service",
        "Service started: " + service_name, 1);
}

void EventLogger::serviceStopped(const std::string& service_name) {
    log(EventType::SERVICE_STOPPED, "Service",
        "Service stopped: " + service_name, 1);
}

void EventLogger::serviceFailed(const std::string& service_name, const std::string& error) {
    log(EventType::SERVICE_FAILED, "Service",
        "Service failed: " + service_name + " - " + error, 8);
}

void EventLogger::addObserver(std::shared_ptr<IEventObserver> observer) {
    subject_.registerObserver(std::move(observer));
}

void EventLogger::removeObserver(const std::string& name) {
    subject_.unregisterObserver(name);
}

EventSubject& EventLogger::getSubject() {
    return subject_;
}

} // namespace cystem
