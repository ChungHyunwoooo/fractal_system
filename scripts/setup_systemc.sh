#!/bin/bash
# Setup script for SystemC in external directory
# This script downloads and builds SystemC 2.3.4 for the project

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"
EXTERNAL_DIR="$PROJECT_ROOT/external"
SYSTEMC_VERSION="2.3.4"
SYSTEMC_DIR="$EXTERNAL_DIR/systemc"

echo "====================================="
echo "SystemC Setup for Fractal Project"
echo "====================================="
echo ""

# Create external directory
mkdir -p "$EXTERNAL_DIR"
cd "$EXTERNAL_DIR"

# Check if SystemC already exists
if [ -d "$SYSTEMC_DIR" ] && [ -f "$SYSTEMC_DIR/include/systemc.h" ]; then
    echo "SystemC already installed in external/systemc"
    echo "Version: $(cat $SYSTEMC_DIR/include/sysc/kernel/sc_ver.h | grep SC_VERSION | head -1)"
    exit 0
fi

echo "Downloading SystemC ${SYSTEMC_VERSION}..."
if [ ! -f "systemc-${SYSTEMC_VERSION}.tar.gz" ]; then
    wget https://www.accellera.org/images/downloads/standards/systemc/systemc-${SYSTEMC_VERSION}.tar.gz
fi

echo "Extracting SystemC..."
tar -xzf systemc-${SYSTEMC_VERSION}.tar.gz

echo "Building SystemC..."
cd systemc-${SYSTEMC_VERSION}
mkdir -p build
cd build

../configure --prefix="$SYSTEMC_DIR" --enable-static --disable-shared

echo "Compiling SystemC (this may take a few minutes)..."
make -j$(nproc)

echo "Installing SystemC to external/systemc..."
make install

echo ""
echo "====================================="
echo "SystemC Setup Complete!"
echo "====================================="
echo ""
echo "SystemC installed to: $SYSTEMC_DIR"
echo "Include path: $SYSTEMC_DIR/include"
echo "Library path: $SYSTEMC_DIR/lib-linux64"
echo ""
echo "You can now build the project with:"
echo "  make all"
echo ""
