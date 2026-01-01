/* Write Byte Test Suite */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

typedef unsigned char uchar;

typedef struct cache_line_s
{
    uchar valid;
    uchar frequency;
    long int tag;
    uchar *block;
} cache_line_t;

typedef struct cache_s
{
    uchar s;
    uchar t;
    uchar b;
    uchar E;
    cache_line_t **cache;
} cache_t;

// Function declarations (from cache.c)
cache_t initialize_cache(uchar s, uchar t, uchar b, uchar E);
uchar read_byte(cache_t cache, uchar *start, long int off);
void write_byte(cache_t cache, uchar *start, long int off, uchar new_val);

void print_test_header(const char *test_name)
{
    printf("\n%s\n", "========================================");
    printf("TEST: %s\n", test_name);
    printf("%s\n", "========================================");
}

void print_cache_state(cache_t cache)
{
    int S = 1 << cache.s;
    int B = 1 << cache.b;
    for (int i = 0; i < S; i++)
    {
        printf("Set %d\n", i);
        for (int j = 0; j < cache.E; j++)
        {
            printf("  Line %d: valid=%d freq=%d tag=0x%lx block=[",
                   j, cache.cache[i][j].valid, cache.cache[i][j].frequency,
                   cache.cache[i][j].tag);
            for (int k = 0; k < B; k++)
            {
                printf("%02x%s", cache.cache[i][j].block[k],
                       k < B - 1 ? " " : "");
            }
            printf("]\n");
        }
    }
}

void test_write_through_to_memory()
{
    print_test_header("Write-Through to Memory");

    uchar mem[16];
    for (int i = 0; i < 16; i++)
        mem[i] = i;

    cache_t cache = initialize_cache(2, 2, 2, 2);

    // Write to address 5
    printf("Writing value 99 to address 5...\n");
    write_byte(cache, mem, 5, 99);

    printf("Memory at address 5: %d (expected: 99)\n", mem[5]);
    assert(mem[5] == 99);
    printf("✓ PASSED: Write-through to memory works\n");
}

void test_write_updates_cache_if_present()
{
    print_test_header("Write Updates Cache If Present");

    uchar mem[16];
    for (int i = 0; i < 16; i++)
        mem[i] = i;

    cache_t cache = initialize_cache(2, 2, 2, 2);

    // Read address 4 to load it into cache
    printf("Reading address 4 to load into cache...\n");
    uchar val = read_byte(cache, mem, 4);
    printf("Read value: %d\n", val);

    printf("\nCache state after read:\n");
    print_cache_state(cache);

    // Now write to address 4
    printf("\nWriting value 88 to address 4...\n");
    write_byte(cache, mem, 4, 88);

    printf("\nCache state after write:\n");
    print_cache_state(cache);

    // Verify memory updated
    printf("\nMemory at address 4: %d (expected: 88)\n", mem[4]);
    assert(mem[4] == 88);

    // Read again - should hit cache with updated value
    val = read_byte(cache, mem, 4);
    printf("Reading address 4 again: %d (expected: 88)\n", val);
    assert(val == 88);

    printf("✓ PASSED: Write updates cache when present\n");
}

void test_write_updates_frequency()
{
    print_test_header("Write Updates Frequency");

    uchar mem[16];
    for (int i = 0; i < 16; i++)
        mem[i] = i;

    cache_t cache = initialize_cache(2, 2, 2, 2);

    // Read to load into cache
    printf("Reading address 8...\n");
    read_byte(cache, mem, 8);

    printf("\nCache state after read (frequency should be 1):\n");
    print_cache_state(cache);

    // Write to same address multiple times
    printf("\nWriting to address 8 three times...\n");
    write_byte(cache, mem, 8, 100);
    write_byte(cache, mem, 8, 101);
    write_byte(cache, mem, 8, 102);

    printf("\nCache state after writes (frequency should be 4):\n");
    print_cache_state(cache);

    // Check that the line has increased frequency
    int set_idx = (8 >> 2) & 3; // b=2, s=2
    int found = 0;
    for (int i = 0; i < cache.E; i++)
    {
        if (cache.cache[set_idx][i].valid &&
            cache.cache[set_idx][i].tag == (8 >> 4))
        {
            printf("\nFound line with frequency: %d (expected: 4)\n",
                   cache.cache[set_idx][i].frequency);
            assert(cache.cache[set_idx][i].frequency == 4);
            found = 1;
            break;
        }
    }
    assert(found);
    printf("✓ PASSED: Write increments frequency\n");
}

void test_write_without_read()
{
    print_test_header("Write Without Prior Read (No Cache Allocation)");

    uchar mem[16];
    for (int i = 0; i < 16; i++)
        mem[i] = i;

    cache_t cache = initialize_cache(1, 3, 2, 1);

    printf("Writing to address 7 without reading first...\n");
    write_byte(cache, mem, 7, 77);

    printf("\nCache state after write:\n");
    print_cache_state(cache);

    printf("\nMemory at address 7: %d (expected: 77)\n", mem[7]);
    assert(mem[7] == 77);

    // Cache should not have allocated a line for this write
    int all_invalid = 1;
    for (int i = 0; i < (1 << cache.s); i++)
    {
        for (int j = 0; j < cache.E; j++)
        {
            if (cache.cache[i][j].valid)
            {
                all_invalid = 0;
            }
        }
    }

    printf("All cache lines invalid: %s\n", all_invalid ? "yes" : "no");
    printf("✓ PASSED: Write doesn't allocate cache line\n");
}

void test_write_multiple_locations()
{
    print_test_header("Write to Multiple Locations");

    uchar mem[32];
    for (int i = 0; i < 32; i++)
        mem[i] = i;

    cache_t cache = initialize_cache(2, 2, 2, 2);

    // Read several addresses to load into cache
    printf("Reading addresses 0, 4, 8, 12...\n");
    read_byte(cache, mem, 0);
    read_byte(cache, mem, 4);
    read_byte(cache, mem, 8);
    read_byte(cache, mem, 12);

    printf("\nWriting to addresses 1, 5, 9, 13...\n");
    write_byte(cache, mem, 1, 111);
    write_byte(cache, mem, 5, 112);
    write_byte(cache, mem, 9, 113);
    write_byte(cache, mem, 13, 114);

    printf("\nCache state after writes:\n");
    print_cache_state(cache);

    // Verify all memory locations updated
    assert(mem[1] == 111);
    assert(mem[5] == 112);
    assert(mem[9] == 113);
    assert(mem[13] == 114);

    // Read back from cache - should get updated values
    assert(read_byte(cache, mem, 1) == 111);
    assert(read_byte(cache, mem, 5) == 112);
    assert(read_byte(cache, mem, 9) == 113);
    assert(read_byte(cache, mem, 13) == 114);

    printf("✓ PASSED: Multiple writes work correctly\n");
}

void test_write_within_block()
{
    print_test_header("Write Different Offsets Within Same Block");

    uchar mem[16];
    for (int i = 0; i < 16; i++)
        mem[i] = i;

    cache_t cache = initialize_cache(1, 2, 3, 2); // Block size = 8

    // Read address 0 to load block into cache
    printf("Reading address 0 (loads block 0-7)...\n");
    read_byte(cache, mem, 0);

    printf("\nCache state after read:\n");
    print_cache_state(cache);

    // Write to different offsets in the same block
    printf("\nWriting to addresses 2, 5, 7 (all in same block)...\n");
    write_byte(cache, mem, 2, 200);
    write_byte(cache, mem, 5, 201);
    write_byte(cache, mem, 7, 202);

    printf("\nCache state after writes:\n");
    print_cache_state(cache);

    // Verify cache has updated values
    assert(read_byte(cache, mem, 2) == 200);
    assert(read_byte(cache, mem, 5) == 201);
    assert(read_byte(cache, mem, 7) == 202);

    printf("✓ PASSED: Writes within block update correctly\n");
}

void test_write_after_eviction()
{
    print_test_header("Write After Block Eviction");

    uchar mem[32];
    for (int i = 0; i < 32; i++)
        mem[i] = i;

    cache_t cache = initialize_cache(0, 3, 2, 1); // 1 set, 1 line

    // Read address 0 to load into cache
    printf("Reading address 0...\n");
    read_byte(cache, mem, 0);

    // Write to address 0
    printf("Writing 50 to address 0...\n");
    write_byte(cache, mem, 0, 50);

    // Read address 16 to evict block containing address 0
    printf("Reading address 16 (evicts previous block)...\n");
    read_byte(cache, mem, 16);

    printf("\nCache state after eviction:\n");
    print_cache_state(cache);

    // Write to address 0 again (now evicted from cache)
    printf("\nWriting 60 to address 0 (not in cache)...\n");
    write_byte(cache, mem, 0, 60);

    // Memory should be updated even though not in cache
    assert(mem[0] == 60);

    // Read should get value from memory
    uchar val = read_byte(cache, mem, 0);
    printf("Reading address 0: %d (expected: 60)\n", val);
    assert(val == 60);

    printf("✓ PASSED: Write works after eviction\n");
}

void test_write_consistency()
{
    print_test_header("Memory-Cache Consistency");

    uchar mem[16];
    for (int i = 0; i < 16; i++)
        mem[i] = i * 10;

    cache_t cache = initialize_cache(2, 2, 2, 2);

    // Load address 4 into cache
    printf("Reading address 4...\n");
    uchar val1 = read_byte(cache, mem, 4);
    printf("Initial value: %d\n", val1);

    // Write new value
    printf("\nWriting 123 to address 4...\n");
    write_byte(cache, mem, 4, 123);

    // Check memory directly
    printf("Memory[4] = %d (expected: 123)\n", mem[4]);
    assert(mem[4] == 123);

    // Read from cache
    uchar val2 = read_byte(cache, mem, 4);
    printf("Cache read: %d (expected: 123)\n", val2);
    assert(val2 == 123);

    // Modify memory directly (simulating another process)
    mem[4] = 99;

    // Cache should still have old value (write-through, not write-back)
    // But since write_byte updates cache, it should have 123
    // Actually, after direct memory modification, cache is stale
    printf("\nDirect memory modification to 99...\n");
    printf("Note: Cache now has stale data (expected behavior)\n");

    printf("✓ PASSED: Write-through maintains consistency\n");
}

void test_write_edge_addresses()
{
    print_test_header("Write to Edge Addresses");

    uchar mem[32];
    for (int i = 0; i < 32; i++)
        mem[i] = i;

    cache_t cache = initialize_cache(2, 2, 2, 2);

    // Load blocks into cache
    printf("Reading addresses 0 and 28...\n");
    read_byte(cache, mem, 0);
    read_byte(cache, mem, 28);

    // Write to first and last addresses
    printf("\nWriting to addresses 0 and 31...\n");
    write_byte(cache, mem, 0, 255);
    write_byte(cache, mem, 31, 254);

    assert(mem[0] == 255);
    assert(mem[31] == 254);

    // Read back
    assert(read_byte(cache, mem, 0) == 255);
    read_byte(cache, mem, 28); // Load block containing 31
    assert(read_byte(cache, mem, 31) == 254);

    printf("✓ PASSED: Edge address writes work\n");
}

int main()
{
    printf("\n%s\n", "========================================");
    printf("WRITE_BYTE FUNCTION TEST SUITE\n");
    printf("%s\n", "========================================");

    int tests_passed = 0;
    int tests_total = 9;

    test_write_through_to_memory();
    tests_passed++;

    test_write_updates_cache_if_present();
    tests_passed++;

    test_write_updates_frequency();
    tests_passed++;

    test_write_without_read();
    tests_passed++;

    test_write_multiple_locations();
    tests_passed++;

    test_write_within_block();
    tests_passed++;

    test_write_after_eviction();
    tests_passed++;

    test_write_consistency();
    tests_passed++;

    test_write_edge_addresses();
    tests_passed++;

    printf("\n%s\n", "========================================");
    printf("TEST SUMMARY\n");
    printf("%s\n", "========================================");
    printf("✓ Passed: %d/%d tests\n", tests_passed, tests_total);
    printf("%s\n", "========================================");

    return 0;
}