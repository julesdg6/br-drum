#!/usr/bin/env python3
"""Convert a 240x240 PNG to a C array of RGB565 pixels for FM-1 LCD.

Output is pre-byte-swapped for big-endian LCD wire format (Felucca convention).
The FM-1's SPI LCD expects big-endian RGB565, so we swap the bytes here to match.
"""
import sys
import warnings
from PIL import Image

# Suppress deprecation warnings
warnings.filterwarnings("ignore", category=DeprecationWarning)

def rgb_to_rgb565(r, g, b):
    """Convert 8-bit RGB to 16-bit RGB565 (little-endian native)."""
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)

def byte_swap_16(value):
    """Swap bytes in a 16-bit value for big-endian wire format."""
    return ((value & 0xFF) << 8) | ((value >> 8) & 0xFF)

def main():
    if len(sys.argv) != 2:
        print(f"Usage: {sys.argv[0]} <input.png>")
        sys.exit(1)
    
    img = Image.open(sys.argv[1])
    if img.size != (240, 240):
        print(f"Error: image must be 240x240, got {img.size}")
        sys.exit(1)
    
    # Convert to RGB if needed
    if img.mode != 'RGB':
        img = img.convert('RGB')
    
    pixels = list(img.getdata())
    
    print("// Auto-generated from splash screen PNG")
    print("// Pre-byte-swapped for big-endian LCD wire format (Felucca convention)")
    print("#define SPLASH_WIDTH 240")
    print("#define SPLASH_HEIGHT 240")
    print()
    print("static const uint16_t splash_bitmap[] = {")
    
    for i in range(0, len(pixels), 8):
        row = []
        for j in range(8):
            if i + j < len(pixels):
                r, g, b = pixels[i + j]
                rgb565 = rgb_to_rgb565(r, g, b)
                swapped = byte_swap_16(rgb565)
                row.append(f"0x{swapped:04X}")
        print("    " + ", ".join(row) + ",")
    
    print("};")

if __name__ == '__main__':
    main()
