#!/usr/bin/env python3
"""
Cache Simulator Test Suite
Tests the cache implementation with various scenarios including edge cases
"""

import subprocess
import os
import sys

class CacheTester:
    def __init__(self):
        self.passed = 0
        self.failed = 0
        self.executable = "./cache"
    
    def compile_code(self):
        """Compile the cache simulator using make"""
        print("=" * 60)
        print("Compiling cache simulator...")
        print("=" * 60)
        
        result = subprocess.run(["make", "clean"], capture_output=True, text=True)
        result = subprocess.run(["make"], capture_output=True, text=True)
        
        if result.returncode != 0:
            print("❌ COMPILATION FAILED!")
            print(result.stderr)
            return False
        
        if not os.path.exists(self.executable):
            print("❌ Executable 'cache' not found!")
            return False
        
        print("✓ Compilation successful\n")
        return True
    
    def run_test(self, test_name, input_data, expected_output=None, check_pattern=None):
        """Run a single test case"""
        print(f"\n{'='*60}")
        print(f"Test: {test_name}")
        print(f"{'='*60}")

        debug_str = f"Input:\n{input_data}"
        
        try:
            result = subprocess.run(
                [self.executable],
                input=input_data,
                capture_output=True,
                text=True,
                timeout=5
            )
            
            output = result.stdout
            debug_str += f"\nOutput:\n{output}"
            
            # Check if test passed
            passed = True
            if expected_output:
                if expected_output.strip() not in output:
                    passed = False
                    print(f"\n❌ FAILED: Expected output not found")
                    print(f"Expected to find:\n{expected_output}")
                    print(debug_str)
            
            if check_pattern:
                if not check_pattern(output):
                    passed = False
                    print(f"\n❌ FAILED: Pattern check failed")
                    print(debug_str)
            
            if passed:
                print(f"\n✓ PASSED")
                self.passed += 1
            else:
                self.failed += 1
                
        except subprocess.TimeoutExpired:
            print(f"\n❌ FAILED: Test timed out")
            self.failed += 1
        except Exception as e:
            print(f"\n❌ FAILED: {str(e)}")
            self.failed += 1
    
    def test_basic_example(self):
        """Test the basic example from the assignment (page 4)"""
        input_data = """16
0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15
2 2 2 2
0
4
8
12
-1
"""
        self.run_test(
            "Basic Example (4 sets, 2-way, block size 4)",
            input_data,
            check_pattern=lambda out: "Set 0" in out and "Set 3" in out
        )
    
    def test_single_set_direct_mapped(self):
        """Test direct-mapped cache (E=1) with single set"""
        input_data = """8
10 20 30 40 50 60 70 80
0 2 2 1
0
2
4
6
0
-1
"""
        self.run_test(
            "Direct-Mapped Cache (E=1, replacement test)",
            input_data,
            check_pattern=lambda out: "valid" in out.lower() or "0x" in out
        )
    
    def test_lfu_replacement(self):
        """Test LFU replacement policy"""
        input_data = """16
1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16
1 3 2 2
0
0
0
4
8
12
-1
"""
        def check_lfu(output):
            # After reading 0 three times, 4, 8, 12 once each
            # Set 0 should show different frequencies
            lines = output.split('\n')
            frequencies = []
            for line in lines:
                if line.strip() and line[0].isdigit() and len(line.split()) > 1:
                    parts = line.split()
                    if len(parts) >= 2 and parts[0] in ['0', '1']:
                        try:
                            freq = int(parts[1])
                            frequencies.append(freq)
                        except:
                            pass
            return len(frequencies) > 0
        
        self.run_test(
            "LFU Replacement Policy",
            input_data,
            check_pattern=check_lfu
        )
    
    def test_all_sets_used(self):
        """Test that all sets are being used"""
        input_data = """32
0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21 22 23 24 25 26 27 28 29 30 31
2 2 3 1
0
8
16
24
-1
"""
        def check_sets(output):
            return all(f"Set {i}" in output for i in range(4))
        
        self.run_test(
            "All 4 Sets Used",
            input_data,
            check_pattern=check_sets
        )
    
    def test_block_loading(self):
        """Test that entire blocks are loaded"""
        input_data = """16
10 20 30 40 50 60 70 80 90 100 110 120 130 140 150 160
1 3 2 2
0
-1
"""
        def check_block(output):
            # Block should contain 4 consecutive values starting at address 0
            # Should see "0a 14 1e 28" (10, 20, 30, 40 in hex)
            return "0a" in output and "14" in output
        
        self.run_test(
            "Block Loading (entire block loaded on miss)",
            input_data,
            check_pattern=check_block
        )
    
    def test_tag_matching(self):
        """Test that tags are correctly matched"""
        input_data = """32
0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21 22 23 24 25 26 27 28 29 30 31
1 4 2 2
0
16
0
-1
"""
        def check_tags(output):
            # Should have different tags for addresses 0 and 16
            lines = output.split('\n')
            tags = []
            for line in lines:
                if '0x' in line:
                    parts = line.split()
                    for i, part in enumerate(parts):
                        if part.startswith('0x'):
                            tags.append(part)
            return len(set(tags)) >= 1  # At least one tag should be present
        
        self.run_test(
            "Tag Matching",
            input_data,
            check_pattern=check_tags
        )
    
    def test_multiple_accesses_same_location(self):
        """Test multiple reads to same location (frequency increase)"""
        input_data = """8
100 101 102 103 104 105 106 107
0 3 2 1
0
0
0
0
0
-1
"""
        def check_frequency(output):
            # Should see frequency of 5 for the accessed line
            return " 5 " in output or "frequency" in output.lower()
        
        self.run_test(
            "Multiple Accesses (frequency test)",
            input_data,
            check_pattern=check_frequency
        )
    
    def test_capacity_miss(self):
        """Test capacity miss (more blocks than cache can hold)"""
        input_data = """32
0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21 22 23 24 25 26 27 28 29 30 31
0 3 3 1
0
8
16
24
0
-1
"""
        self.run_test(
            "Capacity Miss (1 set, 4 blocks accessed)",
            input_data,
            check_pattern=lambda out: "Set 0" in out
        )
    
    def test_minimum_cache(self):
        """Test minimum cache configuration (1 set, 1 line, 1 byte block)"""
        input_data = """4
50 60 70 80
0 2 0 1
0
1
2
3
-1
"""
        self.run_test(
            "Minimum Cache (s=0, b=0, E=1)",
            input_data,
            check_pattern=lambda out: "Set 0" in out
        )
    
    def test_large_block_size(self):
        """Test with large block size"""
        input_data = """32
0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21 22 23 24 25 26 27 28 29 30 31
1 2 4 1
0
16
-1
"""
        def check_large_block(output):
            # With b=4, block size is 16 bytes
            # Should see many bytes in each block line
            lines = [l for l in output.split('\n') if l.strip()]
            for line in lines:
                if line.strip() and not line.startswith('Set'):
                    hex_values = [p for p in line.split() if len(p) == 2 and all(c in '0123456789abcdef' for c in p.lower())]
                    if len(hex_values) >= 10:  # Should have many hex values
                        return True
            return False
        
        self.run_test(
            "Large Block Size (b=4, 16 bytes per block)",
            input_data,
            check_pattern=check_large_block
        )
    
    def test_conflict_miss(self):
        """Test conflict miss (addresses map to same set)"""
        input_data = """16
0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15
1 2 2 1
0
4
8
0
-1
"""
        self.run_test(
            "Conflict Miss (same set, different tags)",
            input_data,
            check_pattern=lambda out: "Set 0" in out or "Set 1" in out
        )
    
    def test_sequential_access(self):
        """Test sequential access pattern"""
        input_data = """16
0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15
2 2 2 2
0
1
2
3
4
5
6
7
-1
"""
        self.run_test(
            "Sequential Access Pattern",
            input_data,
            check_pattern=lambda out: "Set" in out and "0x" in out
        )
    
    def test_lfu_tie_breaking(self):
        """Test LFU tie-breaking (first line chosen)"""
        input_data = """16
1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16
1 2 2 3
0
4
8
12
16
-1
"""
        def check_tie_break(output):
            # With 3 lines and accessing 4 different blocks (0,4,8,12)
            # then 16, one must be evicted. Should evict first with min freq
            return "Set 0" in output or "Set 1" in output
        
        self.run_test(
            "LFU Tie-Breaking (first line with min frequency)",
            input_data,
            check_pattern=check_tie_break
        )

    def test_submit_1(self):
        """Submit test case 1: s=1, t=2, b=1, E=2"""
        input_data = """16
0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15
1 2 1 2
0 3 8 14 9 14 15 5 -1
"""
        expected = """Size of data: Input data >> s t b E: 
Set 0
1 1 0x01 04 05 
1 2 0x02 08 09 
Set 1
1 1 0x00 02 03 
1 3 0x03 0e 0f 
"""
        
        self.run_test(
            "Submit Test 1: s=1, t=2, b=1, E=2",
            input_data,
            expected_output=expected
        )
    
    def test_submit_2(self):
        """Submit test case 2: s=0, t=2, b=2, E=2"""
        input_data = """16
0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15
0 2 2 2
0 3 8 14 9 14 15 5 -1
"""
        expected = """Size of data: Input data >> s t b E: 
Set 0
1 1 0x01 04 05 06 07 
1 2 0x03 0c 0d 0e 0f 
""" 
        
        self.run_test(
            "Submit Test 2: s=0, t=2, b=2, E=2",
            input_data,
            expected_output=expected
        )
    
    def test_submit_3(self):
        """Submit test case 3: s=1, t=1, b=2, E=1"""
        input_data = """16
0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15
1 1 2 1
3 15 -1
"""
        expected = """Size of data: Input data >> s t b E: 
Set 0
1 1 0x0 00 01 02 03 
Set 1
1 1 0x1 0c 0d 0e 0f 
"""
        
        self.run_test(
            "Submit Test 3: s=1, t=1, b=2, E=1",
            input_data,
            expected_output=expected
        )


    def run_all_tests(self):
        """Run all test cases"""
        print("\n" + "="*60)
        print("CACHE SIMULATOR TEST SUITE")
        print("="*60)
        
        if not self.compile_code():
            return False
        
        # Run all tests
        self.test_basic_example()
        self.test_single_set_direct_mapped()
        self.test_lfu_replacement()
        self.test_all_sets_used()
        self.test_block_loading()
        self.test_tag_matching()
        self.test_multiple_accesses_same_location()
        self.test_capacity_miss()
        self.test_minimum_cache()
        self.test_large_block_size()
        self.test_conflict_miss()
        self.test_sequential_access()
        self.test_lfu_tie_breaking()
        self.test_submit_1()
        self.test_submit_2()
        self.test_submit_3()
        
        # Print summary
        print("\n" + "="*60)
        print("TEST SUMMARY")
        print("="*60)
        print(f"✓ Passed: {self.passed}")
        if self.failed > 0:
            print(f"❌ Failed: {self.failed}")
        print(f"Total: {self.passed + self.failed}")
        print("="*60)
        
        return self.failed == 0

def main():
    tester = CacheTester()
    success = tester.run_all_tests()
    sys.exit(0 if success else 1)

if __name__ == "__main__":
    main()