#!/bin/bash
#
# Cystem Uninstallation Script
# 
# This script removes the Cystem application from the system.
# It handles:
# - Stopping running services
# - Removing binaries and libraries
# - Cleaning up configuration directories
# - Removing system service files
#
# Author: lotuschain
# Version: 2.0.0
#

set -e  # Exit on error

# ============================================================================
# Configuration
# ============================================================================

# Application information
APP_NAME="cystem"
APP_VERSION="2.0.0"

# Installation paths (should match install.sh)
PREFIX="${PREFIX:-/usr/local}"
BIN_DIR="${PREFIX}/bin"
LIB_DIR="${PREFIX}/lib"
SHARE_DIR="${PREFIX}/share"
CONFIG_DIR="/etc/cystem"
DATA_DIR="/var/lib/cystem"
LOG_DIR="/var/log/cystem"

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
CYAN='\033[0;36m'
NC='\033[0m' # No Color

# ============================================================================
# Utility Functions
# ============================================================================

print_info() {
    echo -e "${BLUE}[INFO]${NC} $1"
}

print_success() {
    echo -e "${GREEN}[SUCCESS]${NC} $1"
}

print_warning() {
    echo -e "${YELLOW}[WARNING]${NC} $1"
}

print_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

print_header() {
    echo ""
    echo -e "${CYAN}========================================${NC}"
    echo -e "${CYAN}  $1${NC}"
    echo -e "${CYAN}========================================${NC}"
    echo ""
}

print_section() {
    echo ""
    echo -e "${YELLOW}--- $1 ---${NC}"
    echo ""
}

check_root() {
    if [ "$(id -u)" -ne 0 ]; then
        print_error "This script must be run as root"
        exit 1
    fi
}

confirm_deletion() {
    local item="$1"
    local path="$2"
    
    echo -e "${RED}  $item${NC}"
    echo -e "${RED}    Path: $path${NC}"
}

# ============================================================================
# Pre-Uninstall Checks
# ============================================================================

check_running_instances() {
    print_section "Checking for Running Instances"
    
    if [ ! -d "$DATA_DIR" ]; then
        print_info "No data directory found"
        return 0
    fi
    
    local instances=($(ls -d "$DATA_DIR"/*/ 2>/dev/null | xargs -n1 basename 2>/dev/null || true))
    
    if [ ${#instances[@]} -eq 0 ]; then
        print_info "No running instances found"
        return 0
    fi
    
    print_warning "Found ${#instances[@]} instance(s):"
    for instance in "${instances[@]}"; do
        echo "  - $instance"
    done
    
    echo ""
    print_warning "These instances will be DELETED along with all their data!"
    echo ""
}

check_running_services() {
    print_section "Checking for Running Services"
    
    local running_services=()
    
    # Check for running SSH servers started by cystem
    if pgrep -f "sshd.*cystem" > /dev/null 2>&1; then
        running_services+=("SSH servers")
    fi
    
    # Check for running ttyd processes
    if pgrep -f "ttyd.*cystem" > /dev/null 2>&1; then
        running_services+=("Web terminals (ttyd)")
    fi
    
    if [ ${#running_services[@]} -eq 0 ]; then
        print_info "No running services found"
    else
        print_warning "Found running services: ${running_services[*]}"
        print_info "These services will be stopped"
    fi
}

# ============================================================================
# Stop Services
# ============================================================================

stop_services() {
    print_section "Stopping Services"
    
    # Stop SSH servers
    if pgrep -f "sshd.*cystem" > /dev/null 2>&1; then
        print_info "Stopping SSH servers..."
        pkill -f "sshd.*cystem" 2>/dev/null || true
        sleep 1
    fi
    
    # Stop web terminals
    if pgrep -f "ttyd.*cystem" > /dev/null 2>&1; then
        print_info "Stopping web terminals..."
        pkill -f "ttyd.*cystem" 2>/dev/null || true
        sleep 1
    fi
    
    # Unmount any remaining mounts
    print_info "Unmounting filesystems..."
    for mount_point in "$DATA_DIR"/*/rootfs/proc "$DATA_DIR"/*/rootfs/sys "$DATA_DIR"/*/rootfs/dev; do
        if mountpoint -q "$mount_point" 2>/dev/null; then
            umount "$mount_point" 2>/dev/null || true
        fi
    done
    
    print_success "All services stopped"
}

# ============================================================================
# Remove Application Files
# ============================================================================

remove_binaries() {
    print_section "Removing Binaries"
    
    # Remove main binary
    if [ -f "$BIN_DIR/${APP_NAME}" ]; then
        rm -f "$BIN_DIR/${APP_NAME}"
        print_info "Removed: $BIN_DIR/${APP_NAME}"
    fi
    
    # Remove cmake-generated files
    if [ -f "$LIB_DIR/lib${APP_NAME}.so" ]; then
        rm -f "$LIB_DIR/lib${APP_NAME}.so"
        print_info "Removed: $LIB_DIR/lib${APP_NAME}.so"
    fi
    
    print_success "Binaries removed"
}

remove_directories() {
    print_section "Removing Directories"
    
    # Remove configuration
    if [ -d "$CONFIG_DIR" ]; then
        print_warning "Removing configuration directory: $CONFIG_DIR"
        rm -rf "$CONFIG_DIR"
    else
        print_info "Configuration directory not found: $CONFIG_DIR"
    fi
    
    # Remove data directory
    if [ -d "$DATA_DIR" ]; then
        print_warning "Removing data directory: $DATA_DIR"
        rm -rf "$DATA_DIR"
    else
        print_info "Data directory not found: $DATA_DIR"
    fi
    
    # Remove log directory
    if [ -d "$LOG_DIR" ]; then
        print_warning "Removing log directory: $LOG_DIR"
        rm -rf "$LOG_DIR"
    else
        print_info "Log directory not found: $LOG_DIR"
    fi
    
    # Remove share directory
    if [ -d "${SHARE_DIR}/${APP_NAME}" ]; then
        rm -rf "${SHARE_DIR}/${APP_NAME}"
        print_info "Removed: ${SHARE_DIR}/${APP_NAME}"
    fi
    
    print_success "Directories removed"
}

remove_service_files() {
    print_section "Removing Service Files"
    
    # Remove systemd service
    if [ -f "/etc/systemd/system/${APP_NAME}.service" ]; then
        rm -f "/etc/systemd/system/${APP_NAME}.service"
        print_info "Removed: /etc/systemd/system/${APP_NAME}.service"
        systemctl daemon-reload 2>/dev/null || true
    fi
    
    # Remove init script
    if [ -f "${SHARE_DIR}/${APP_NAME}/init.d/cystem" ]; then
        rm -f "${SHARE_DIR}/${APP_NAME}/init.d/cystem"
        print_info "Removed init script"
    fi
    
    print_success "Service files removed"
}

remove_build_artifacts() {
    print_section "Removing Build Artifacts"
    
    if [ -d "$PWD/build" ]; then
        rm -rf "$PWD/build"
        print_info "Removed: $PWD/build"
    else
        print_info "Build directory not found"
    fi
    
    print_success "Build artifacts removed"
}

# ============================================================================
# Cleanup Functions
# ============================================================================

cleanup_cache() {
    print_section "Cleaning Cache"
    
    # Remove any temporary files
    find /tmp -name "*${APP_NAME}*" -type f -mtime +1 -delete 2>/dev/null || true
    
    print_success "Cache cleaned"
}

update_ldconfig() {
    print_section "Updating Library Cache"
    
    if [ -d "$LIB_DIR" ]; then
        ldconfig 2>/dev/null || true
        print_info "Updated library cache"
    fi
}

# ============================================================================
# Summary
# ============================================================================

print_summary() {
    print_header "Uninstallation Complete"
    
    echo -e "${GREEN}========================================${NC}"
    echo -e "${GREEN}  $APP_NAME v$APP_VERSION Uninstalled${NC}"
    echo -e "${GREEN}========================================${NC}"
    echo ""
    echo "Removed components:"
    echo "  - Binaries:        $BIN_DIR/${APP_NAME}"
    echo "  - Configuration:   $CONFIG_DIR"
    echo "  - Data:            $DATA_DIR"
    echo "  - Logs:            $LOG_DIR"
    echo "  - Scripts:         ${SHARE_DIR}/${APP_NAME}"
    echo "  - Service files:   /etc/systemd/system/${APP_NAME}.service"
    echo ""
    echo "Note:"
    echo "  - All chroot instances have been deleted"
    echo "  - All configuration data has been removed"
    echo "  - Any custom settings have been lost"
    echo ""
    print_success "Uninstallation completed successfully!"
}

# ============================================================================
# Main Uninstallation Process
# ============================================================================

main() {
    print_header "$APP_NAME Uninstallation"
    
    echo "This script will remove $APP_NAME and all associated data"
    echo "Version: $APP_VERSION"
    echo ""
    
    # Check for root
    check_root
    
    # Pre-uninstall checks
    check_running_instances
    check_running_services
    
    # Confirmation
    echo ""
    echo -e "${RED}WARNING: This will DELETE ALL DATA associated with $APP_NAME${NC}"
    echo ""
    echo -n "Do you want to continue? [y/N] "
    read -r response
    echo ""
    
    if [ "$response" != "y" ] && [ "$response" != "Y" ]; then
        print_info "Uninstallation cancelled"
        exit 0
    fi
    
    # Stop services
    stop_services
    
    # Remove application files
    remove_binaries
    remove_directories
    remove_service_files
    
    # Cleanup
    cleanup_cache
    update_ldconfig
    remove_build_artifacts
    
    # Print summary
    print_summary
}

# ============================================================================
# Entry Point
# ============================================================================

# Parse command line options
while [[ $# -gt 0 ]]; do
    case $1 in
        --prefix=*)
            PREFIX="${1#*=}"
            shift
            ;;
        --force)
            FORCE=true
            shift
            ;;
        --help)
            echo "Usage: $0 [OPTIONS]"
            echo ""
            echo "Options:"
            echo "  --prefix=PATH  Installation prefix (default: /usr/local)"
            echo "  --force        Skip confirmation"
            echo "  --help         Show this help message"
            exit 0
            ;;
        *)
            print_error "Unknown option: $1"
            exit 1
            ;;
    esac
done

# Run main uninstallation
main
