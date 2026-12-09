#!/usr/bin/env python3
"""
Validate that all #include "..." files exist in the firmware directory.
Usage: validate_includes.py <firmware_dir>
"""

import re
import sys
from pathlib import Path


def extract_local_includes(c_file):
    """Extract all local #include "..." directives from a C file."""
    includes = []
    try:
        with open(c_file, 'r', encoding='utf-8') as f:
            for line in f:
                # Match #include "filename" (local includes only)
                match = re.match(r'^\s*#\s*include\s+"([^"]+)"', line)
                if match:
                    includes.append(match.group(1))
    except Exception as e:
        print(f"Error reading {c_file}: {e}", file=sys.stderr)
        return []
    return includes


def validate_includes(firmware_dir):
    """Check that all included files exist."""
    firmware_path = Path(firmware_dir)
    
    if not firmware_path.exists():
        print(f"Error: Firmware directory not found: {firmware_dir}", file=sys.stderr)
        return False
    
    # Find all .c files
    c_files = list(firmware_path.glob("*.c"))
    if not c_files:
        print(f"Warning: No .c files found in {firmware_dir}", file=sys.stderr)
        return True
    
    missing_files = []
    
    for c_file in c_files:
        includes = extract_local_includes(c_file)
        for inc in includes:
            # Only check if the include is a local file (not a framework include)
            # Framework includes like platform.c, kit_*.h are expected to be in Dinghy SDK
            inc_path = firmware_path / inc
            
            # Skip framework includes that don't exist locally but will be provided by Dinghy
            if not inc_path.exists():
                # Check if this looks like a framework include (platform.c, kit_*.h pattern)
                if inc.startswith("kit_") or inc == "platform.c":
                    continue  # These are from Dinghy SDK, skip validation
                
                missing_files.append((c_file.name, inc))
    
    if missing_files:
        print(f"Error: {len(missing_files)} missing include file(s):", file=sys.stderr)
        for source, include in missing_files:
            print(f"  - {source} includes '{include}' (not found)", file=sys.stderr)
        return False
    
    print(f"✓ All {len(c_files)} source files have valid includes")
    return True


if __name__ == "__main__":
    if len(sys.argv) != 2:
        print(f"Usage: {sys.argv[0]} <firmware_dir>", file=sys.stderr)
        sys.exit(1)
    
    success = validate_includes(sys.argv[1])
    sys.exit(0 if success else 1)