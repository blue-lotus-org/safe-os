#ifndef CYSTEM_STRATEGY_H
#define CYSTEM_STRATEGY_H

#include <string>
#include <memory>
#include <functional>
#include <vector>
#include <optional>

namespace cystem {

// ============================================================================
// Authentication Strategy Pattern
// ============================================================================

/**
 * Authentication Result
 */
struct AuthResult {
    bool success;
    std::string message;
    int error_code;
    
    static AuthResult successResult(const std::string& message = "Authentication successful") {
        return {true, message, 0};
    }
    
    static AuthResult failureResult(const std::string& message, int error_code = 1) {
        return {false, message, error_code};
    }
};

/**
 * Authentication Strategy Interface
 * Defines the interface for different authentication methods
 */
class IAuthenticationStrategy {
public:
    virtual ~IAuthenticationStrategy() = default;
    
    virtual std::string getName() const = 0;
    virtual std::string getDescription() const = 0;
    
    // Validate authentication request
    virtual AuthResult validateRequest(const std::string& username, 
                                       const std::string& data) = 0;
    
    // Authenticate user
    virtual AuthResult authenticate(const std::string& username, 
                                    const std::string& credentials) = 0;
    
    // Generate authentication configuration
    virtual std::string generateConfig(const std::string& chroot_path) const = 0;
    
    // Validate configuration
    virtual bool validateConfig(const std::string& chroot_path) const = 0;
    
    // Get required packages
    virtual std::vector<std::string> getRequiredPackages() const = 0;
    
    // Check if strategy is available
    virtual bool isAvailable() const = 0;
};

/**
 * SSH Key Authentication Strategy
 * Most secure authentication method using public key cryptography
 */
class SSHKeyAuthStrategy : public IAuthenticationStrategy {
public:
    explicit SSHKeyAuthStrategy(const std::string& public_key = "");
    
    std::string getName() const override;
    std::string getDescription() const override;
    
    AuthResult validateRequest(const std::string& username, 
                               const std::string& data) override;
    
    AuthResult authenticate(const std::string& username, 
                            const std::string& credentials) override;
    
    std::string generateConfig(const std::string& chroot_path) const override;
    bool validateConfig(const std::string& chroot_path) const override;
    
    std::vector<std::string> getRequiredPackages() const override;
    bool isAvailable() const override;
    
    // Set public key
    void setPublicKey(const std::string& key);
    std::string getPublicKey() const;
    
private:
    std::string public_key_;
    
    bool validateKeyFormat(const std::string& key) const;
};

/**
 * Password Authentication Strategy
 * Standard password-based authentication
 */
class PasswordAuthStrategy : public IAuthenticationStrategy {
public:
    explicit PasswordAuthStrategy(const std::string& password = "");
    
    std::string getName() const override;
    std::string getDescription() const override;
    
    AuthResult validateRequest(const std::string& username, 
                               const std::string& data) override;
    
    AuthResult authenticate(const std::string& username, 
                            const std::string& credentials) override;
    
    std::string generateConfig(const std::string& chroot_path) const override;
    bool validateConfig(const std::string& chroot_path) const override;
    
    std::vector<std::string> getRequiredPackages() const override;
    bool isAvailable() const override;
    
    // Set password
    void setPassword(const std::string& password);
    std::string getPassword() const;
    
    // Password policy
    void setMinLength(int length);
    int getMinLength() const;
    
    void requireUppercase(bool require);
    bool getRequireUppercase() const;
    
    void requireLowercase(bool require);
    bool getRequireLowercase() const;
    
    void requireDigits(bool require);
    bool getRequireDigits() const;
    
    void requireSpecialChars(bool require);
    bool getRequireSpecialChars() const;
    
    // Validate password against policy
    AuthResult validatePassword(const std::string& password) const;
    
private:
    std::string password_;
    int min_length_ = 8;
    bool require_uppercase_ = true;
    bool require_lowercase_ = true;
    bool require_digits_ = true;
    bool require_special_ = false;
};

/**
 * Multi-Factor Authentication Strategy
 * Combines multiple authentication methods
 */
class MFAAuthStrategy : public IAuthenticationStrategy {
public:
    MFAAuthStrategy();
    
    std::string getName() const override;
    std::string getDescription() const override;
    
    AuthResult validateRequest(const std::string& username, 
                               const std::string& data) override;
    
    AuthResult authenticate(const std::string& username, 
                            const std::string& credentials) override;
    
    std::string generateConfig(const std::string& chroot_path) const override;
    bool validateConfig(const std::string& chroot_path) const override;
    
    std::vector<std::string> getRequiredPackages() const override;
    bool isAvailable() const override;
    
    // Add authentication factor
    void addFactor(std::unique_ptr<IAuthenticationStrategy> strategy);
    
    // Remove factor by name
    void removeFactor(const std::string& strategy_name);
    
    // Get all factors
    std::vector<std::string> getFactorNames() const;
    
    // Set required factors count
    void setRequiredFactors(size_t count);
    size_t getRequiredFactors() const;
    
private:
    std::vector<std::unique_ptr<IAuthenticationStrategy>> factors_;
    size_t required_factors_ = 2;
};

/**
 * Authentication Context
 * Uses Strategy pattern to manage authentication methods
 */
class AuthenticationContext {
public:
    AuthenticationContext();
    explicit AuthenticationContext(std::unique_ptr<IAuthenticationStrategy> strategy);
    
    // Set authentication strategy
    void setStrategy(std::unique_ptr<IAuthenticationStrategy> strategy);
    IAuthenticationStrategy* getStrategy() const;
    
    // Authenticate using current strategy
    AuthResult authenticate(const std::string& username, const std::string& credentials);
    
    // Validate request
    AuthResult validateRequest(const std::string& username, const std::string& data);
    
    // Generate configuration
    std::string generateConfig(const std::string& chroot_path) const;
    
    // Validate configuration
    bool validateConfig(const std::string& chroot_path) const;
    
    // Get strategy name
    std::string getStrategyName() const;
    
    // Get strategy description
    std::string getStrategyDescription() const;
    
    // Get required packages
    std::vector<std::string> getRequiredPackages() const;
    
    // Check if strategy is available
    bool isStrategyAvailable() const;
    
private:
    std::unique_ptr<IAuthenticationStrategy> strategy_;
};

/**
 * Authentication Strategy Factory
 * Creates authentication strategies
 */
class AuthStrategyFactory {
public:
    static std::unique_ptr<IAuthenticationStrategy> createSSHKeyStrategy(
        const std::string& public_key = "");
    
    static std::unique_ptr<IAuthenticationStrategy> createPasswordStrategy(
        const std::string& password = "");
    
    static std::unique_ptr<IAuthenticationStrategy> createMFAStrategy(
        const std::vector<std::unique_ptr<IAuthenticationStrategy>>& factors = {});
    
    static std::unique_ptr<IAuthenticationStrategy> createStrategy(
        const std::string& type, const std::string& data = "");
};

} // namespace cystem

#endif // CYSTEM_STRATEGY_H
