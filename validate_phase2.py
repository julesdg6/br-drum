#!/usr/bin/env python3
"""
BR-DRUM Phase 2 Optimization Validation Script

This script validates that the Phase 2 optimization files are correctly
implemented and ready for integration testing.
"""

import os
import sys
import re

def check_file_exists(filepath, description):
    """Check if a file exists and report status"""
    if os.path.exists(filepath):
        size = os.path.getsize(filepath)
        print(f"✓ {description}: {filepath} ({size:,} bytes)")
        return True
    else:
        print(f"✗ {description}: {filepath} - MISSING")
        return False

def check_sine_lut():
    """Validate sine lookup table"""
    filepath = 'core/dsp/synth_lut.c'
    if not os.path.exists(filepath):
        return False
    
    with open(filepath, 'r') as f:
        content = f.read()
    
    # Check for sine_lut declaration
    if 'const int16_t sine_lut[1024]' in content:
        print("✓ Sine LUT: 1024 entries declared")
        return True
    else:
        print("✗ Sine LUT: Not found or incorrect size")
        return False

def check_kick_sweeps():
    """Validate kick sweep curves"""
    filepath = 'core/dsp/synth_lut.c'
    if not os.path.exists(filepath):
        return False
    
    with open(filepath, 'r') as f:
        content = f.read()
    
    checks = [
        ('kick_808_sweep[138]', '808 kick sweep (138 points)'),
        ('kick_909_sweep[111]', '909 kick sweep (111 points)'),
        ('kick_606_sweep[166]', '606 kick sweep (166 points)'),
    ]
    
    all_pass = True
    for pattern, description in checks:
        if pattern in content:
            print(f"✓ {description}")
        else:
            print(f"✗ {description} - MISSING")
            all_pass = False
    
    return all_pass

def check_optimized_functions():
    """Validate optimized synthesis functions"""
    filepath = 'core/dsp/synth_optimized.c'
    if not os.path.exists(filepath):
        return False
    
    with open(filepath, 'r') as f:
        content = f.read()
    
    functions = [
        'synth_kick_808_optimized',
        'synth_kick_909_optimized',
        'synth_kick_606_optimized',
        'synth_snare_909_optimized',
        'synth_drum_optimized'
    ]
    
    all_pass = True
    for func in functions:
        if func in content:
            print(f"✓ Function: {func}")
        else:
            print(f"✗ Function: {func} - MISSING")
            all_pass = False
    
    return all_pass

def check_documentation():
    """Validate documentation files"""
    docs = [
        ('docs/phase2_optimization.md', 'Optimization guide'),
        ('PHASE2_IMPLEMENTATION_SUMMARY.md', 'Implementation summary')
    ]
    
    all_pass = True
    for filepath, description in docs:
        if check_file_exists(filepath, description):
            pass
        else:
            all_pass = False
    
    return all_pass

def main():
    """Run all validation checks"""
    print("=" * 60)
    print("BR-DRUM Phase 2 Optimization Validation")
    print("=" * 60)
    print()
    
    # Change to project directory
    if not os.path.exists('core/dsp'):
        print("Error: Run this script from the br-drum-analysis root directory")
        sys.exit(1)
    
    all_checks = []
    
    print("### File Existence Checks ###")
    all_checks.append(check_file_exists('core/dsp/synth_lut.h', 'Sine LUT header'))
    all_checks.append(check_file_exists('core/dsp/synth_lut.c', 'Sine LUT implementation'))
    all_checks.append(check_file_exists('core/dsp/synth_optimized.c', 'Optimized synthesis'))
    print()
    
    print("### Content Validation ###")
    all_checks.append(check_sine_lut())
    all_checks.append(check_kick_sweeps())
    all_checks.append(check_optimized_functions())
    print()
    
    print("### Documentation ###")
    all_checks.append(check_documentation())
    print()
    
    print("=" * 60)
    if all(all_checks):
        print("✓ ALL CHECKS PASSED - Ready for integration testing")
        print("=" * 60)
        return 0
    else:
        print("✗ SOME CHECKS FAILED - Review implementation")
        print("=" * 60)
        return 1

if __name__ == '__main__':
    sys.exit(main())
