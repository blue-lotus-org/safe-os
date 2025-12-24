#!/bin/bash
#
# Cystem Installation Script
# 
# This script installs the Cystem application to the system.
# It handles:
# - Building the C++ application
# - Installing binaries and libraries
# - Setting up configuration directories
# - Creating necessary symlinks
# - Configuring system resources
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
APP_DESCRIPTION="Secure Chroot Management System"

# Installation paths
PREFIX="${PREFIX:-/usr/local}"
BIN_DIR="${PREFIX}/bin"
LIB_DIR="${PREFIX}/lib"
SHARE_DIR="${PREFIX}/share"
CONFIG_DIR="/etc/cystem"
DATA_DIR="/var/lib/cystem"
LOG_DIR="/var/log/cystem"

# Build configuration
BUILD_DIR="${PWD}/build"
BUILD_TYPE="${BUILD_TYPE:-Release}"

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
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
    echo -e "${BLUE}========================================${NC}"
    echo -e "${BLUE}  $1${NC}"
    echo -e "${BLUE}========================================${NC}"
    echo ""
}

check_root() {
    if [ "$(id -u)" -ne 0 ]; then
        print_error "This script must be run as root"
        exit 1
    fi
}

check_dependencies() {
    print_info "Checking dependencies..."
    
    local missing_deps=()
    
    # Check for required tools
    for tool in cmake g++ make git; do
        if ! command -v $tool &> /dev/null; then
            missing_deps+=("$tool")
        fi
    done
    
    # Check for required system packages
    if ! dpkg -l | grep -q "^ii  debootstrap"; then
        missing_deps+=("debootstrap")
    fi
    
    if [ ${#missing_deps[@]} -ne 0 ]; then
        print_warning "Missing dependencies: ${missing_deps[*]}"
        print_info "Installing missing dependencies..."
        
        apt-get update -qq
        apt-get install -y -qq "${missing_deps[@]}"
    fi
    
    print_success "All dependencies satisfied"
}

# ============================================================================
# Installation Functions
# ============================================================================

create_directories() {
    print_info "Creating directory structure..."
    
    for dir in "$BIN_DIR" "$LIB_DIR" "$SHARE_DIR" "$CONFIG_DIR" "$DATA_DIR" "$LOG_DIR"; do
        if [ ! -d "$dir" ]; then
            mkdir -p "$dir"
            print_info "Created: $dir"
        else
            print_info "Directory exists: $dir"
        fi
    done
    
    # Create scripts directory
    SCRIPTS_DIR="${SHARE_DIR}/${APP_NAME}/scripts"
    mkdir -p "$SCRIPTS_DIR"
    print_info "Created: $SCRIPTS_DIR"
    
    print_success "Directory structure created"
}

build_application() {
    print_header "Building Application"
    
    print_info "Creating build directory..."
    rm -rf "$BUILD_DIR"
    mkdir -p "$BUILD_DIR"
    cd "$BUILD_DIR"
    
    print_info "Configuring CMake..."
    cmake -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
          -DCMAKE_INSTALL_PREFIX="$PREFIX" \
          "$PWD/.."
    
    print_info "Building application..."
    make -j$(nproc)
    
    print_success "Application built successfully"
}

install_application() {
    print_header "Installing Application"
    
    cd "$BUILD_DIR"
    
    print_info "Installing binaries and libraries..."
    make install
    
    # Copy configuration files
    print_info "Installing configuration files..."
    cp -r "$PWD/../config/"* "$CONFIG_DIR/" 2>/dev/null || true
    
    # Copy scripts
    print_info "Installing scripts..."
    cp -r "$PWD/../scripts/"* "${SHARE_DIR}/${APP_NAME}/scripts/"
    chmod +x "${SHARE_DIR}/${APP_NAME}/scripts/"*
    
    # Create symlink for convenience
    if [ ! -L "$BIN_DIR/${APP_NAME}" ]; then
        ln -sf "${SHARE_DIR}/${APP_NAME}/scripts/cystemctl" "$BIN_DIR/${APP_NAME}"
        print_info "Created symlink: $BIN_DIR/${APP_NAME}"
    fi
    
    print_success "Application installed successfully"
}

configure_system() {
    print_header "Configuring System"
    
    # Set permissions on directories
    print_info "Setting directory permissions..."
    chown -R root:root "$CONFIG_DIR" 2>/dev/null || true
    chown -R root:root "$DATA_DIR" 2>/dev/null || true
    chown -R root:root "$LOG_DIR" 2>/dev/null || true
    chmod 755 "$CONFIG_DIR" 2>/dev/null || true
    chmod 755 "$DATA_DIR" 2>/dev/null || true
    chmod 755 "$LOG_DIR" 2>/dev/null || true
    
    # Create log file
    touch "$LOG_DIR/audit.log"
    chmod 644 "$LOG_DIR/audit.log"
    
    print_success "System configuration complete"
}

create_service_files() {
    print_header "Creating Service Files"
    
    # Create systemd service file (optional)
    SYSTEMD_DIR="/etc/systemd/system"
    mkdir -p "$SYSTEMD_DIR"
    
    cat > "$SYSTEMD_DIR/${APP_NAME}.service" << 'EOF'
[Unit]
Description=Cystem - Secure Chroot Management System
After=network.target

[Service]
Type=oneshot
ExecStart=/usr/local/bin/cystem --daemon
RemainAfterExit=yes

[Install]
WantedBy=multi-user.target
EOF
    
    print_info "Created systemd service file"
    
    # Create init script for non-systemd systems
    cat > "${SHARE_DIR}/${APP_NAME}/init.d/cystem" << 'EOF'
#!/bin/bash
### BEGIN INIT INFO
# Provides:          cystem
# Required-Start:    $remote_fs $syslog
# Required-Stop:     $remote_fs $syslog
# Default-Start:     2 3 4 5
# Default-Stop:      0 1 6
# Short-Description: Cystem service
### END INIT INFO

case "$1" in
    start)
        echo "Starting Cystem..."
        ;;
    stop)
        echo "Stopping Cystem..."
        ;;
    restart)
        $0 stop
        sleep 1
        $0 start
        ;;
    *)
        echo "Usage: $0 {start|stop|restart}"
        exit 1
esac
EOF
    
    chmod +x "${SHARE_DIR}/${APP_NAME}/init.d/cystem"
    print_info "Created init script"
    
    print_success "Service files created"
}

print_summary() {
    print_header "Installation Complete"
    
    echo -e "${GREEN}========================================${NC}"
    echo -e "${GREEN}  $APP_NAME v$APP_VERSION${NC}"
    echo -e "${GREEN}========================================${NC}"
    echo ""
    echo "Installation Summary:"
    echo "  - Binary:       $BIN_DIR/${APP_NAME}"
    echo "  - Libraries:    $LIB_DIR/"
    echo "  - Config:       $CONFIG_DIR/"
    echo "  - Data:         $DATA_DIR/"
    echo "  - Logs:         $LOG_DIR/"
    echo "  - Scripts:      ${SHARE_DIR}/${APP_NAME}/scripts/"
    echo ""
    echo "Quick Start:"
    echo "  $APP_NAME help              - Show help"
    echo "  $APP_NAME build myinstance  - Create new instance"
    echo "  $APP_NAME list              - List instances"
    echo ""
    echo "For more information, run: $APP_NAME help"
    echo ""
}

# ============================================================================
# Main Installation Process
# ============================================================================

main() {
    print_header "$APP_NAME Installation"
    
    echo "This script will install $APP_DESCRIPTION"
    echo "Version: $APP_VERSION"
    echo ""
    
    # Check for root
    check_root
    
    # Check dependencies
    check_dependencies
    
    # Create directories
    create_directories
    
    # Build application
    build_application
    
    # Install application
    install_application
    
    # Configure system
    configure_system
    
    # Create service files
    create_service_files
    
    # Print summary
    print_summary
    
    print_success "Installation completed successfully!"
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
        --build-type=*)
            BUILD_TYPE="${1#*=}"
            shift
            ;;
        --help)
            echo "Usage: $0 [OPTIONS]"
            echo ""
            echo "Options:"
            echo "  --prefix=PATH      Installation prefix (default: /usr/local)"
            echo "  --build-type=TYPE  CMake build type (default: Release)"
            echo "  --help             Show this help message"
            exit 0
            ;;
        *)
            print_error "Unknown option: $1"
            exit 1
            ;;
    esac
done

# Run main installation
main
