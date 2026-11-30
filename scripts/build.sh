#!/bin/bash
# Build script for LPC1769 CNC/PnP Firmware
# Cross-compiles for ARM Cortex-M3 using arm-none-eabi-g++

set -e

# Project directories
PROJECT_DIR="$(pwd)"
SRC_DIR="$PROJECT_DIR/src"
INCLUDE_DIR="$PROJECT_DIR/include"
OBJ_DIR="$PROJECT_DIR/obj"
BASE_DIR="/mnt/disk/src/desktop_src/CNC_Firmware/lpc1769_cnc/base"

# Compiler
CC=arm-none-eabi-g++
CFLAGS="-std=gnu++14 -g3 -Wall -Wextra -fno-exceptions -fno-rtti -fno-delete-null-pointer-checks"
INCLUDES="-I $INCLUDE_DIR -I $BASE_DIR"

# Create obj directory if it doesn't exist
mkdir -p "$OBJ_DIR"

echo "=== Compilando firmware LPC1769 CNC/PnP ==="
echo "Objetos a compilar..."

# Compile source files
for cpp_file in "$SRC_DIR"/*.cpp; do
    filename=$(basename "$cpp_file")
    extension="${filename##*.}"
    basename="${filename%.*}"
    echo "Compilando: $filename -> obj/$basename.o"
    $CC $CFLAGS $INCLUDES -c "$cpp_file" -o "$OBJ_DIR/$basename.o"
    echo "  -> OK"
done

echo ""
echo "=== Compilacion completada ==="
echo "Archivos objeto generados en $OBJ_DIR/"
ls -la "$OBJ_DIR"/*.o