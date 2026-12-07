#!/usr/bin/env python3
"""Convert a 240x240 PNG to a C array of RGB565 pixels for FM-1 LCD."""
import sys
import warnings
from PIL import Image

# Suppress deprecation warnings
warnings.filterwarnings("ignore", category=DeprecationWarning)

def rgb_to_rgb565(r, g, b):
    """Convert 8-bit RGB to 16-bit RGB565."""
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)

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
    
    print("/* Auto-generated from splash screen PNG */")
    print("static const uint16_t splash_bitmap[240 * 240] = {")
    
    for i in range(0, len(pixels), 8):
        row = []
        for j in range(8):
            if i + j < len(pixels):
                r, g, b = pixels[i + j]
                row.append(f"0x{rgb_to_rgb565(r, g, b):04X}")
        print("    " + ", ".join(row) + ",")
    
    print("};")

if __name__ == '__main__':
    main()