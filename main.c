/* Will Do later */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

typedef struct line_details_s
{
    uchar *start;
    long int off;
    int blockOffset;
    long int tag;
} line_details_t;

cache_t initialize_cache(uchar s, uchar t, uchar b, uchar E)
{
    // Init cache
    cache_t cache;
    cache.s = s;
    cache.t = t;
    cache.b = b;
    cache.E = E;
    int S = 1 << s;
    int B = 1 << b;
    // Cache with S sets
    cache.cache = (cache_line_t **)malloc(S * sizeof(cache_line_t *));

    // Init sets
    for (int i = 0; i < S; i++)
    {
        // allocate set i
        cache.cache[i] = (cache_line_t *)malloc(E * sizeof(cache_line_t));

        // lines[1..E] in set i
        for (int j = 0; j < E; j++)
        {
            cache.cache[i][j].valid = 0;
            cache.cache[i][j].frequency = 0;
            cache.cache[i][j].tag = 0;
            cache.cache[i][j].block = (uchar *)malloc(B * sizeof(uchar));
            // line's block size
            memset(cache.cache[i][j].block, 0, B);
        }
    }

    return cache;
}

uchar replace_cache_line(cache_t cache, cache_line_t *set, line_details_t lineData, int lineIndex)
{
    int B = 1 << cache.b;
    long int blockStart = (lineData.off >> cache.b) << cache.b;
    for (int i = 0; i < B; i++)
    {
        set[lineIndex].block[i] = lineData.start[blockStart + i];
    }

    set[lineIndex].valid = 1;
    set[lineIndex].tag = lineData.tag;
    set[lineIndex].frequency = 1;
    return set[lineIndex].block[lineData.blockOffset];
}

int calc_block_offset(cache_t cache, long int off)
{
    int blockMask = (1 << cache.b) - 1;
    return off & blockMask;
}

int calc_set_index(cache_t cache, long int off)
{
    int setMask = (1 << cache.s) - 1;
    return (off >> cache.b) & setMask;
}

// tag is all remaining bits after set index and block offset
long int calc_tag(cache_t cache, long int off)
{
    return off >> (cache.b + cache.s);
}

uchar read_byte(cache_t cache, uchar *start, long int off)
{
    int blockOffset = calc_block_offset(cache, off);
    int setIndex = calc_set_index(cache, off);
    long int tag = calc_tag(cache, off);

    // Search in cache -> set i -> all lines
    cache_line_t *set = cache.cache[setIndex];
    for (int i = 0; i < cache.E; i++)
    {
        // Search in line i
        if (set[i].valid && set[i].tag == tag)
        {
            // Cache hit
            set[i].frequency++;
            return set[i].block[blockOffset];
        }
    }

    // Cache miss, use LFU. prepare line data
    line_details_t lineData;
    lineData.blockOffset = blockOffset;
    lineData.off = off;
    lineData.start = start;
    lineData.tag = tag;

    // Replace invalid line if exists
    for (int i = 0; i < cache.E; i++)
    {
        if (!set[i].valid)
        {
            return replace_cache_line(cache, set, lineData, i);
        }
    }

    // LFU - replace least used
    int lineIndex = 0;
    uchar minFreq = set[0].frequency;
    for (int i = 1; i < cache.E; i++)
    {
        if (set[i].frequency < minFreq)
        {
            minFreq = set[i].frequency;
            lineIndex = i;
        }
    }
    return replace_cache_line(cache, set, lineData, lineIndex);
}

void write_byte(cache_t cache, uchar *start, long int off, uchar new_val)
{
    // Update in mem
    start[off] = new_val;

    // Update in cache
    int blockOffset = calc_block_offset(cache, off);
    int setIndex = calc_set_index(cache, off);
    long int tag = calc_tag(cache, off);

    // Update cache if data is there
    cache_line_t *set = cache.cache[setIndex];
    for (int i = 0; i < cache.E; i++)
    {
        if (set[i].valid && set[i].tag == tag)
        {
            set[i].block[blockOffset] = new_val;
            set[i].frequency++;
            return;
        }
    }
}

void print_cache(cache_t cache)
{
    int S = 1 << cache.s;
    int B = 1 << cache.b;

    for (int i = 0; i < S; i++)
    {
        printf("Set %d\n", i);
        for (int j = 0; j < cache.E; j++)
        {
            printf("%1d %d 0x%0*lx ", cache.cache[i][j].valid,
                   cache.cache[i][j].frequency, cache.t, cache.cache[i][j].tag);
            for (int k = 0; k < B; k++)
            {
                printf("%02x ", cache.cache[i][j].block[k]);
            }
            puts("");
        }
    }
}

int main()
{
    int n;
    printf("Size of data: ");
    scanf("%d", &n);

    uchar *mem = malloc(n);
    printf("Input data >> ");
    for (int i = 0; i < n; i++)
    {
        scanf("%hhd", mem + i);
    }

    int s, t, b, E;
    printf("s t b E: ");
    scanf("%d %d %d %d", &s, &t, &b, &E);

    cache_t cache = initialize_cache(s, t, b, E);

    while (1)
    {
        scanf("%d", &n);
        if (n < 0)
            break;
        read_byte(cache, mem, n);
    }

    puts("");
    print_cache(cache);
    free(mem);
}
