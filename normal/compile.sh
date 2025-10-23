#!/bin/bash

# Fast compilation script for maximum performance

echo "=== Building Lightning Network Simulator ==="

# Create build directory
mkdir -p build
cd build

# Configure with maximum optimization
cmake .. -DCMAKE_BUILD_TYPE=Release

# Build with all available cores
make -j$(nproc)

# Check if build was successful
if [ $? -eq 0 ]; then
    echo "Build successful!"
    echo "Executable: ./build/ln_simulator"
    echo ""
    echo "Usage: ./build/ln_simulator [setting_name]"
    echo "Example: ./build/ln_simulator test_run"
else
    echo "Build failed!"
    exit 1
fi