#ifndef CYSTEM_CLI_H
#define CYSTEM_CLI_H

#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <map>

namespace cystem {

// ============================================================================
// Command Types
// ============================================================================

/**
 * Command result structure
 */
struct CommandResult {
    bool success;
    std::string message;
    int exit_code;
    
    static CommandResult success(const std::string& message = "Success") {
        return {true, message, 0};
    }
    
    static CommandResult failure(const std::string& message, int exit_code = 1) {
        return {false, message, exit_code};
    }
};

/**
 * Command argument structure
 */
struct Argument {
    std::string name;
    std::string short_name;
    std::string description;
    bool required;
    std::string default_value;
    std::function<bool(const std::string&)> validator;
    
    Argument(const std::string& name, const std::string& short_name,
             const std::string& description, bool required = true)
        : name(name), short_name(short_name), description(description),
          required(required), validator(nullptr) {}
    
    Argument& withDefault(const std::string& value) {
        default_value = value;
        return *this;
    }
    
    Argument& withValidator(std::function<bool(const std::string&)> v) {
        validator = std::move(v);
        return *this;
    }
};

/**
 * Command option structure
 */
struct Option {
    std::string name;
    std::string short_name;
    std::string description;
    bool has_value;
    std::string value;
    std::function<bool(const std::string&)> validator;
    
    Option(const std::string& name, const std::string& short_name,
           const std::string& description, bool has_value = false)
        : name(name), short_name(short_name), description(description),
          has_value(has_value), validator(nullptr) {}
    
    Option& withValue(const std::string& v) {
        value = v;
        return *this;
    }
    
    Option& withValidator(std::function<bool(const std::string&)> v) {
        validator = std::move(v);
        return *this;
    }
};

// ============================================================================
// Command Interface
// ============================================================================

/**
 * Command Interface
 */
class ICommand {
public:
    virtual ~ICommand() = default;
    
    // Get command name
    virtual std::string getName() const = 0;
    
    // Get command description
    virtual std::string getDescription() const = 0;
    
    // Get command usage
    virtual std::string getUsage() const = 0;
    
    // Get arguments
    virtual std::vector<Argument> getArguments() const;
    
    // Get options
    virtual std::vector<Option> getOptions() const;
    
    // Execute command
    virtual CommandResult execute(const std::vector<std::string>& args,
                                  const std::map<std::string, std::string>& options) = 0;
    
    // Validate arguments
    virtual bool validate(const std::vector<std::string>& args);
    
    // Print help
    virtual void printHelp() const;
    
    // Print usage
    virtual void printUsage() const;
};

// ============================================================================
// Concrete Commands
// ============================================================================

/**
 * Build Command - Creates a new chroot environment
 */
class BuildCommand : public ICommand {
public:
    std::string getName() const override;
    std::string getDescription() const override;
    std::string getUsage() const override;
    
    std::vector<Argument> getArguments() const override;
    std::vector<Option> getOptions() const override;
    
    CommandResult execute(const std::vector<std::string>& args,
                          const std::map<std::string, std::string>& options) override;
};

/**
 * Start Command - Starts services in chroot environment
 */
class StartCommand : public ICommand {
public:
    std::string getName() const override;
    std::string getDescription() const override;
    std::string getUsage() const override;
    
    std::vector<Argument> getArguments() const override;
    std::vector<Option> getOptions() const override;
    
    CommandResult execute(const std::vector<std::string>& args,
                          const std::map<std::string, std::string>& options) override;
};

/**
 * Stop Command - Stops services in chroot environment
 */
class StopCommand : public ICommand {
public:
    std::string getName() const override;
    std::string getDescription() const override;
    std::string getUsage() const override;
    
    std::vector<Argument> getArguments() const override;
    
    CommandResult execute(const std::vector<std::string>& args,
                          const std::map<std::string, std::string>& options) override;
};

/**
 * Status Command - Shows status of chroot environment
 */
class StatusCommand : public ICommand {
public:
    std::string getName() const override;
    std::string getDescription() const override;
    std::string getUsage() const override;
    
    CommandResult execute(const std::vector<std::string>& args,
                          const std::map<std::string, std::string>& options) override;
};

/**
 * List Command - Lists all instances
 */
class ListCommand : public ICommand {
public:
    std::string getName() const override;
    std::string getDescription() const override;
    std::string getUsage() const override;
    
    CommandResult execute(const std::vector<std::string>& args,
                          const std::map<std::string, std::string>& options) override;
};

/**
 * Delete Command - Deletes a chroot environment
 */
class DeleteCommand : public ICommand {
public:
    std::string getName() const override;
    std::string getDescription() const override;
    std::string getUsage() const override;
    
    std::vector<Argument> getArguments() const override;
    std::vector<Option> getOptions() const override;
    
    CommandResult execute(const std::vector<std::string>& args,
                          const std::map<std::string, std::string>& options) override;
};

/**
 * Profile Command - Manages configuration profiles
 */
class ProfileCommand : public ICommand {
public:
    std::string getName() const override;
    std::string getDescription() const override;
    std::string getUsage() const override;
    
    CommandResult execute(const std::vector<std::string>& args,
                          const std::map<std::string, std::string>& options) override;
};

/**
 * Version Command - Shows version information
 */
class VersionCommand : public ICommand {
public:
    std::string getName() const override;
    std::string getDescription() const override;
    std::string getUsage() const override;
    
    CommandResult execute(const std::vector<std::string>& args,
                          const std::map<std::string, std::string>& options) override;
};

/**
 * Help Command - Shows help information
 */
class HelpCommand : public ICommand {
public:
    std::string getName() const override;
    std::string getDescription() const override;
    std::string getUsage() const override;
    
    CommandResult execute(const std::vector<std::string>& args,
                          const std::map<std::string, std::string>& options) override;
};

// ============================================================================
// CLI Application
// ============================================================================

/**
 * CLI Application - Main command-line interface
 */
class CLIApplication {
public:
    CLIApplication(const std::string& name, const std::string& version);
    ~CLIApplication();
    
    // Disable copying
    CLIApplication(const CLIApplication&) = delete;
    CLIApplication& operator=(const CLIApplication&) = delete;
    
    // Register command
    void registerCommand(std::unique_ptr<ICommand> command);
    
    // Parse and execute
    CommandResult parse(int argc, char* argv[]);
    
    // Execute specific command
    CommandResult execute(const std::string& command_name,
                          const std::vector<std::string>& args,
                          const std::map<std::string, std::string>& options);
    
    // Get command by name
    ICommand* getCommand(const std::string& name) const;
    
    // Get all command names
    std::vector<std::string> getCommandNames() const;
    
    // Print help for all commands
    void printGlobalHelp() const;
    
    // Set error callback
    void setErrorCallback(std::function<void(const std::string&)> callback);
    
    // Get application name
    std::string getName() const;
    
    // Get application version
    std::string getVersion() const;
    
private:
    std::string name_;
    std::string version_;
    std::map<std::string, std::unique_ptr<ICommand>> commands_;
    std::function<void(const std::string&)> error_callback_;
    
    // Parse arguments and options
    void parseArgs(int argc, char* argv[],
                   std::string& command_name,
                   std::vector<std::string>& args,
                   std::map<std::string, std::string>& options);
    
    // Print error
    void printError(const std::string& message);
    
    // Register default commands
    void registerDefaultCommands();
};

// ============================================================================
// Command Factory
// ============================================================================

/**
 * Command Factory - Creates command instances
 */
class CommandFactory {
public:
    static std::unique_ptr<ICommand> create(const std::string& command_name);
};

} // namespace cystem

#endif // CYSTEM_CLI_H
