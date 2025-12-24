#include "strategy.h"
#include <regex>
#include <fstream>
#include <filesystem>

namespace cystem {

// ============================================================================
// SSHKeyAuthStrategy Implementation
// ============================================================================

SSHKeyAuthStrategy::SSHKeyAuthStrategy(const std::string& public_key) 
    : public_key_(public_key) {}

std::string SSHKeyAuthStrategy::getName() const {
    return "ssh_key";
}

std::string SSHKeyAuthStrategy::getDescription() const {
    return "SSH Public Key Authentication - Most secure method using public key cryptography. "
           "Users authenticate using private keys without transmitting passwords.";
}

AuthResult SSHKeyAuthStrategy::validateRequest(const std::string& username, 
                                                const std::string& data) {
    if (username.empty()) {
        return AuthResult::failureResult("Username is required", 1);
    }
    
    if (data.empty()) {
        return AuthResult::failureResult("Public key is required", 2);
    }
    
    if (!validateKeyFormat(data)) {
        return AuthResult::failureResult("Invalid SSH public key format", 3);
    }
    
    return AuthResult::successResult("SSH key validation successful");
}

AuthResult SSHKeyAuthStrategy::authenticate(const std::string& username, 
                                             const std::string& credentials) {
    // In a real implementation, this would verify the SSH key signature
    // For now, we just validate the key format
    
    if (!validateKeyFormat(credentials)) {
        return AuthResult::failureResult("Invalid SSH key format", 1);
    }
    
    return AuthResult::successResult("SSH key authentication successful");
}

std::string SSHKeyAuthStrategy::generateConfig(const std::string& chroot_path) const {
    std::string config = R"(# SSH Key Authentication Configuration
PubkeyAuthentication yes
AuthorizedKeysFile .ssh/authorized_keys
PasswordAuthentication no
ChallengeResponseAuthentication no
PermitEmptyPasswords no
)";
    
    if (!public_key_.empty()) {
        std::string ssh_dir = chroot_path + "/home/<username>/.ssh";
        std::string auth_keys_path = ssh_dir + "/authorized_keys";
        
        // Create directory if needed
        std::filesystem::create_directories(ssh_dir);
        
        // Write authorized_keys file
        std::ofstream auth_keys(auth_keys_path);
        if (auth_keys.is_open()) {
            auth_keys << public_key_ << "\n";
            auth_keys.close();
        }
    }
    
    return config;
}

bool SSHKeyAuthStrategy::validateConfig(const std::string& chroot_path) const {
    std::string ssh_dir = chroot_path + "/home/<username>/.ssh";
    std::string auth_keys_path = ssh_dir + "/authorized_keys";
    
    return std::filesystem::exists(auth_keys_path);
}

std::vector<std::string> SSHKeyAuthStrategy::getRequiredPackages() const {
    return {"openssh-server"};
}

bool SSHKeyAuthStrategy::isAvailable() const {
    // Check if openssh-server is available
    return system("command -v sshd >/dev/null 2>&1") == 0;
}

void SSHKeyAuthStrategy::setPublicKey(const std::string& key) {
    public_key_ = key;
}

std::string SSHKeyAuthStrategy::getPublicKey() const {
    return public_key_;
}

bool SSHKeyAuthStrategy::validateKeyFormat(const std::string& key) const {
    // SSH public key format: <keytype> <base64key> <comment>
    // Example: ssh-rsa AAAAB3NzaC1yc2EAAAADAQABAAABAQ...
    
    if (key.empty()) return false;
    
    std::istringstream iss(key);
    std::string key_type, key_data, comment;
    
    if (!(iss >> key_type >> key_data)) {
        return false;
    }
    
    // Valid key types
    const std::vector<std::string> valid_types = {
        "ssh-rsa", "ssh-dss", "ssh-ed25519", 
        "ecdsa-sha2-nistp256", "ecdsa-sha2-nistp384", "ecdsa-sha2-nistp521"
    };
    
    bool valid_type = false;
    for (const auto& type : valid_types) {
        if (key_type == type) {
            valid_type = true;
            break;
        }
    }
    
    if (!valid_type) return false;
    
    // Validate base64 data (basic check)
    for (char c : key_data) {
        if (!std::isalnum(c) && c != '+' && c != '/' && c != '=') {
            return false;
        }
    }
    
    return true;
}

// ============================================================================
// PasswordAuthStrategy Implementation
// ============================================================================

PasswordAuthStrategy::PasswordAuthStrategy(const std::string& password) 
    : password_(password) {}

std::string PasswordAuthStrategy::getName() const {
    return "password";
}

std::string PasswordAuthStrategy::getDescription() const {
    return "Password Authentication - Standard username/password authentication. "
           "Less secure than SSH keys but more convenient for some use cases.";
}

AuthResult PasswordAuthStrategy::validateRequest(const std::string& username, 
                                                  const std::string& data) {
    if (username.empty()) {
        return AuthResult::failureResult("Username is required", 1);
    }
    
    if (data.empty()) {
        return AuthResult::failureResult("Password is required", 2);
    }
    
    return AuthResult::successResult("Password validation successful");
}

AuthResult PasswordAuthStrategy::authenticate(const std::string& username, 
                                               const std::string& credentials) {
    // In a real implementation, this would verify against stored password hash
    // For now, we just check non-empty
    
    if (credentials.empty()) {
        return AuthResult::failureResult("Password cannot be empty", 1);
    }
    
    return AuthResult::successResult("Password authentication successful");
}

std::string PasswordAuthStrategy::generateConfig(const std::string& chroot_path) const {
    std::string config = R"(# Password Authentication Configuration
PubkeyAuthentication yes
PasswordAuthentication yes
ChallengeResponseAuthentication no
PermitEmptyPasswords no
)";
    
    return config;
}

bool PasswordAuthStrategy::validateConfig(const std::string& chroot_path) const {
    // Check if password is set for user
    std::string shadow_path = chroot_path + "/etc/shadow";
    return std::filesystem::exists(shadow_path);
}

std::vector<std::string> PasswordAuthStrategy::getRequiredPackages() const {
    return {"openssh-server", "libpam-passwdqc"};
}

bool PasswordAuthStrategy::isAvailable() const {
    return system("command -v sshd >/dev/null 2>&1") == 0;
}

void PasswordAuthStrategy::setPassword(const std::string& password) {
    password_ = password;
}

std::string PasswordAuthStrategy::getPassword() const {
    return password_;
}

void PasswordAuthStrategy::setMinLength(int length) {
    min_length_ = length;
}

int PasswordAuthStrategy::getMinLength() const {
    return min_length_;
}

void PasswordAuthStrategy::requireUppercase(bool require) {
    require_uppercase_ = require;
}

bool PasswordAuthStrategy::getRequireUppercase() const {
    return require_uppercase_;
}

void PasswordAuthStrategy::requireLowercase(bool require) {
    require_lowercase_ = require;
}

bool PasswordAuthStrategy::getRequireLowercase() const {
    return require_lowercase_;
}

void PasswordAuthStrategy::requireDigits(bool require) {
    require_digits_ = require;
}

bool PasswordAuthStrategy::getRequireDigits() const {
    return require_digits_;
}

void PasswordAuthStrategy::requireSpecialChars(bool require) {
    require_special_ = require;
}

bool PasswordAuthStrategy::getRequireSpecialChars() const {
    return require_special_;
}

AuthResult PasswordAuthStrategy::validatePassword(const std::string& password) const {
    if (password.length() < min_length_) {
        return AuthResult::failureResult(
            "Password must be at least " + std::to_string(min_length_) + " characters", 1);
    }
    
    bool has_upper = false, has_lower = false, has_digit = false, has_special = false;
    
    for (char c : password) {
        if (std::isupper(c)) has_upper = true;
        else if (std::islower(c)) has_lower = true;
        else if (std::isdigit(c)) has_digit = true;
        else if (std::ispunct(c)) has_special = true;
    }
    
    if (require_uppercase_ && !has_upper) {
        return AuthResult::failureResult("Password must contain uppercase letter", 2);
    }
    
    if (require_lowercase_ && !has_lower) {
        return AuthResult::failureResult("Password must contain lowercase letter", 3);
    }
    
    if (require_digits_ && !has_digit) {
        return AuthResult::failureResult("Password must contain digit", 4);
    }
    
    if (require_special_ && !has_special) {
        return AuthResult::failureResult("Password must contain special character", 5);
    }
    
    return AuthResult::successResult("Password meets policy requirements");
}

// ============================================================================
// MFAAuthStrategy Implementation
// ============================================================================

MFAAuthStrategy::MFAAuthStrategy() {}

std::string MFAAuthStrategy::getName() const {
    return "mfa";
}

std::string MFAAuthStrategy::getDescription() const {
    return "Multi-Factor Authentication - Combines multiple authentication methods "
           "for enhanced security. Requires multiple factors to authenticate.";
}

AuthResult MFAAuthStrategy::validateRequest(const std::string& username, 
                                             const std::string& data) {
    if (username.empty()) {
        return AuthResult::failureResult("Username is required", 1);
    }
    
    if (factors_.empty()) {
        return AuthResult::failureResult("No authentication factors configured", 2);
    }
    
    return AuthResult::successResult("MFA validation successful");
}

AuthResult MFAAuthStrategy::authenticate(const std::string& username, 
                                          const std::string& credentials) {
    if (factors_.empty()) {
        return AuthResult::failureResult("No authentication factors configured", 1);
    }
    
    size_t successful_factors = 0;
    std::string last_error;
    
    // Attempt authentication with each factor
    for (const auto& factor : factors_) {
        AuthResult result = factor->authenticate(username, credentials);
        if (result.success) {
            successful_factors++;
        } else {
            last_error = result.message;
        }
    }
    
    if (successful_factors >= required_factors_) {
        return AuthResult::successResult(
            "MFA authentication successful (" + std::to_string(successful_factors) + 
            "/" + std::to_string(factors_.size()) + " factors verified)");
    }
    
    return AuthResult::failureResult(
        "MFA authentication failed: " + last_error, 2);
}

std::string MFAAuthStrategy::generateConfig(const std::string& chroot_path) const {
    std::string config = "# Multi-Factor Authentication Configuration\n\n";
    
    for (const auto& factor : factors_) {
        config += "# " + factor->getName() + " configuration\n";
        config += factor->generateConfig(chroot_path);
        config += "\n";
    }
    
    config += "# MFA requires " + std::to_string(required_factors_) + 
              " of " + std::to_string(factors_.size()) + " factors\n";
    
    return config;
}

bool MFAAuthStrategy::validateConfig(const std::string& chroot_path) const {
    for (const auto& factor : factors_) {
        if (!factor->validateConfig(chroot_path)) {
            return false;
        }
    }
    return true;
}

std::vector<std::string> MFAAuthStrategy::getRequiredPackages() const {
    std::vector<std::string> packages;
    for (const auto& factor : factors_) {
        auto factor_packages = factor->getRequiredPackages();
        packages.insert(packages.end(), factor_packages.begin(), factor_packages.end());
    }
    return packages;
}

bool MFAAuthStrategy::isAvailable() const {
    if (factors_.empty()) return false;
    
    for (const auto& factor : factors_) {
        if (!factor->isAvailable()) {
            return false;
        }
    }
    return true;
}

void MFAAuthStrategy::addFactor(std::unique_ptr<IAuthenticationStrategy> strategy) {
    if (strategy) {
        factors_.push_back(std::move(strategy));
    }
}

void MFAAuthStrategy::removeFactor(const std::string& strategy_name) {
    factors_.erase(
        std::remove_if(factors_.begin(), factors_.end(),
            [&strategy_name](const std::unique_ptr<IAuthenticationStrategy>& factor) {
                return factor->getName() == strategy_name;
            }),
        factors_.end()
    );
}

std::vector<std::string> MFAAuthStrategy::getFactorNames() const {
    std::vector<std::string> names;
    for (const auto& factor : factors_) {
        names.push_back(factor->getName());
    }
    return names;
}

void MFAAuthStrategy::setRequiredFactors(size_t count) {
    if (count > 0 && count <= factors_.size()) {
        required_factors_ = count;
    }
}

size_t MFAAuthStrategy::getRequiredFactors() const {
    return required_factors_;
}

// ============================================================================
// AuthenticationContext Implementation
// ============================================================================

AuthenticationContext::AuthenticationContext() {
    strategy_ = std::make_unique<SSHKeyAuthStrategy>();
}

AuthenticationContext::AuthenticationContext(std::unique_ptr<IAuthenticationStrategy> strategy) 
    : strategy_(std::move(strategy)) {}

void AuthenticationContext::setStrategy(std::unique_ptr<IAuthenticationStrategy> strategy) {
    strategy_ = std::move(strategy);
}

IAuthenticationStrategy* AuthenticationContext::getStrategy() const {
    return strategy_.get();
}

AuthResult AuthenticationContext::authenticate(const std::string& username, 
                                                const std::string& credentials) {
    if (!strategy_) {
        return AuthResult::failureResult("No authentication strategy set", 1);
    }
    return strategy_->authenticate(username, credentials);
}

AuthResult AuthenticationContext::validateRequest(const std::string& username, 
                                                   const std::string& data) {
    if (!strategy_) {
        return AuthResult::failureResult("No authentication strategy set", 1);
    }
    return strategy_->validateRequest(username, data);
}

std::string AuthenticationContext::generateConfig(const std::string& chroot_path) const {
    if (!strategy_) {
        return "# No authentication strategy configured\n";
    }
    return strategy_->generateConfig(chroot_path);
}

bool AuthenticationContext::validateConfig(const std::string& chroot_path) const {
    if (!strategy_) {
        return false;
    }
    return strategy_->validateConfig(chroot_path);
}

std::string AuthenticationContext::getStrategyName() const {
    if (!strategy_) {
        return "none";
    }
    return strategy_->getName();
}

std::string AuthenticationContext::getStrategyDescription() const {
    if (!strategy_) {
        return "No authentication strategy configured";
    }
    return strategy_->getDescription();
}

std::vector<std::string> AuthenticationContext::getRequiredPackages() const {
    if (!strategy_) {
        return {};
    }
    return strategy_->getRequiredPackages();
}

bool AuthenticationContext::isStrategyAvailable() const {
    if (!strategy_) {
        return false;
    }
    return strategy_->isAvailable();
}

// ============================================================================
// AuthStrategyFactory Implementation
// ============================================================================

std::unique_ptr<IAuthenticationStrategy> AuthStrategyFactory::createSSHKeyStrategy(
    const std::string& public_key) {
    
    return std::make_unique<SSHKeyAuthStrategy>(public_key);
}

std::unique_ptr<IAuthenticationStrategy> AuthStrategyFactory::createPasswordStrategy(
    const std::string& password) {
    
    return std::make_unique<PasswordAuthStrategy>(password);
}

std::unique_ptr<IAuthenticationStrategy> AuthStrategyFactory::createMFAStrategy(
    const std::vector<std::unique_ptr<IAuthenticationStrategy>>& factors) {
    
    auto mfa = std::make_unique<MFAAuthStrategy>();
    for (const auto& factor : factors) {
        mfa->addFactor(std::unique_ptr<IAuthenticationStrategy>(factor->clone()));
    }
    return std::move(mfa);
}

std::unique_ptr<IAuthenticationStrategy> AuthStrategyFactory::createStrategy(
    const std::string& type, const std::string& data) {
    
    if (type == "ssh_key" || type == "publickey") {
        return createSSHKeyStrategy(data);
    } else if (type == "password") {
        return createPasswordStrategy(data);
    } else if (type == "mfa") {
        auto mfa = std::make_unique<MFAAuthStrategy>();
        mfa->addFactor(createSSHKeyStrategy(data));
        return std::move(mfa);
    }
    
    // Default to SSH key
    return createSSHKeyStrategy();
}

} // namespace cystem
