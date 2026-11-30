#!/bin/bash
# Build script for LPC1769 CNC/PnP Firmware
# Cross-compiles for ARM Cortex-M3 using arm-none-eabi-g++
# Generates binary with timestamp: cnc_lpc1769_YYYYMMDDHH.bin

set -e

# Project directories
PROJECT_DIR="$(pwd)"
SRC_DIR="$PROJECT_DIR/src"
INCLUDE_DIR="$PROJECT_DIR/include"
OBJ_DIR="$PROJECT_DIR/obj"
BIN_DIR="$PROJECT_DIR/bin"
BASE_DIR="/mnt/disk/src/desktop_src/CNC_Firmware/lpc1769_cnc/base"

# Compiler
CC=arm-none-eabi-g++
CFLAGS="-std=gnu++14 -g3 -Wall -Wextra -fno-exceptions -fno-rtti -fno-delete-null-pointer-checks"
INCLUDES="-I $INCLUDE_DIR -I $BASE_DIR"

# Get current timestamp for binary naming
TIMESTAMP=$(date +"%Y%m%d%H")
YEAR=$(date +"%Y")

# Binary name format: cnc_lpc1769_YYYYMMDDHH.bin
BIN_NAME="cnc_lpc1769_${TIMESTAMP}.bin"

# Create directories if they don't exist
mkdir -p "$OBJ_DIR"
mkdir -p "$BIN_DIR"

echo "=== Compilando firmware LPC1769 CNC/PnP ==="
echo "Timestamp: $TIMESTAMP"
echo "Año: $YEAR"

# Compile source files
echo "Compilando archivos fuente..."
for cpp_file in "$SRC_DIR"/*.cpp; do
    filename=$(basename "$cpp_file")
    extension="${filename##*.}"
    basename="${filename%.*}"
    echo "Compilando: $filename -> obj/$basename.o"
    $CC $CFLAGS $INCLUDES -c "$cpp_file" -o "$OBJ_DIR/$basename.o"
    echo "  -> OK"
done

echo ""
echo "=== Generando archivo binario ==="

# Generate binary from main.obj using objcopy
# This creates the firmware binary with the timestamp format
if [ -f "obj/main.o" ]; then
    arm-none-eabi-objcopy -O binary -I elf32-littlearm obj/main.o "$BIN_DIR/$BIN_NAME"
    echo "Archivo binario generado: $BIN_DIR/$BIN_NAME"
else
    echo "Error: obj/main.o no encontrado"
    exit 1
fi

# Verify the binary was created
if [ -f "$BIN_DIR/$BIN_NAME" ]; then
    SIZE=$(ls -la "$BIN_DIR/$BIN_NAME" | awk '{print $5}')
    echo ""
    echo "=== FIRMWARE LISTO ==="
    echo "Archivo binario: $BIN_DIR/$BIN_NAME"
    echo "Tamaño: $SIZE bytes"
    echo "Timestamp: $TIMESTAMP"
    echo ""
    echo "Lista de archivos en bin/:"
    ls -la "$BIN_DIR"/
else
    echo "Error: No se pudo generar el archivo binario"
    exit 1
fi

echo ""
echo "Compilacion finalizada exitosamente."