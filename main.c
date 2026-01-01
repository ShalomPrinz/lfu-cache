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

uchar read_byte(cache_t cache, uchar *start, long int off)
{
    // Calc block offset
    int b_mask = (1 << cache.b) - 1;
    int block_offset = off & b_mask;

    // calc set index
    int s_mask = (1 << cache.s) - 1;
    int set_index = (off >> cache.b) & s_mask;

    // tag is all remaining bits after set index and block offset
    long int tag = off >> (cache.b + cache.s);

    // Search in cache -> set i -> all lines
    cache_line_t *set = cache.cache[set_index];
    for (int i = 0; i < cache.E; i++)
    {
        // Search in line i
        if (set[i].valid && set[i].tag == tag)
        {
            // Cache hit
            set[i].frequency++;
            return set[i].block[block_offset];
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