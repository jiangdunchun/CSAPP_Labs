/*
 * mm-naive.c - The fastest, least memory-efficient malloc package.
 * 
 * In this naive approach, a block is allocated by simply incrementing
 * the brk pointer.  A block is pure payload. There are no headers or
 * footers.  Blocks are never coalesced or reused. Realloc is
 * implemented directly using mm_malloc and mm_free.
 *
 * NOTE TO STUDENTS: Replace this header comment with your own header
 * comment that gives a high level description of your solution.
 */
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <unistd.h>
#include <string.h>

#include "mm.h"
#include "memlib.h"
#include "config.h"

/*********************************************************
 * NOTE TO STUDENTS: Before you do anything else, please
 * provide your team information in the following struct.
 ********************************************************/
team_t team = {
    /* Team name */
    "ateam",
    /* First member's full name */
    "Harry Bovik",
    /* First member's email address */
    "bovik@cs.cmu.edu",
    /* Second member's full name (leave blank if none) */
    "",
    /* Second member's email address (leave blank if none) */
    ""
};

/* single word (4) or double word (8) alignment */
#define ALIGNMENT 8

/* rounds up to the nearest multiple of ALIGNMENT */
#define ALIGN(size) (((size) + (ALIGNMENT-1)) & ~0x7)

#define MIN(x, y) ((x) < (y) ? (x) : (y))
#define MAX(x, y) ((x) > (y) ? (x) : (y))

#define SIZE_T_SIZE (ALIGN(sizeof(size_t)))
#define SIZE_T_SIZE_2 (SIZE_T_SIZE << 1)
#define PTR_SIZE (ALIGN(sizeof(char *)))
#define PTR_SIZE_2 (PTR_SIZE << 1)
#define MIN_BLK_SIZE (SIZE_T_SIZE_2 + PTR_SIZE_2)

#define PACK(size, alloc) ((size) | (alloc))
#define GET(p) (*(size_t *)(p))
#define PUT(p, val) (*(size_t *)(p) = (val))
#define GET_SIZE(p) (GET(p) & ~0x7)
#define IS_EMPTY(p) (!(GET(p) & 0x1))
#define HDRP(bp) ((char *)(bp) - SIZE_T_SIZE)
#define FTRP(bp) ((char *)(bp) + GET_SIZE(HDRP(bp)) - SIZE_T_SIZE_2)
#define NEXT_BLKP(bp) ((char *)(bp) + GET_SIZE(((char *)(bp) - SIZE_T_SIZE)))
#define PREV_BLKP(bp) ((char *)(bp) - MAX(GET_SIZE(((char *)(bp) - SIZE_T_SIZE_2)), SIZE_T_SIZE_2))
#define HEAD_BLKP() ((char *)(mem_heap_lo()) + SIZE_T_SIZE)
#define OUTOF_HEAP(bp) ((char *)(bp) >= (char *)(mem_heap_hi()) || (char *)(bp) < (char *)(mem_heap_lo()))

char *head_empty_blkp = NULL;
#define PREV_EMPTY_BLKP(bp) (*(char **)(bp))
#define NEXT_EMPTY_BLKP(bp) (*(char **)(bp + PTR_SIZE))



//#define DEBUG_INFO
#ifdef DEBUG_INFO
#define LOG_INFO(fmt, ...) fprintf(stderr, "%s(%d):" fmt, __FUNCTION__, __LINE__, ##__VA_ARGS__)
void PRINT_HEAP() {
    char *now_bp = HEAD_BLKP();
    size_t used_size = 0;
    fprintf(stderr, "+----------------------+\n");
    while (!OUTOF_HEAP(now_bp)) {
        size_t bp_size = GET_SIZE(HDRP(now_bp));
        size_t bp_alloc = !IS_EMPTY(HDRP(now_bp));
        //fprintf(stderr, "| %-10p%8i%2i |\n", now_bp, bp_size, bp_alloc);

        if (bp_alloc) {
            used_size += bp_size - SIZE_T_SIZE_2;
            // fprintf(stderr, "| %-10p%8i%2i |\n", now_bp, bp_size, bp_alloc);
            // fprintf(stderr, "+----------------------+\n");
        }
        else {
            fprintf(stderr, "| %-10p%8i%2i |\n", now_bp, bp_size, bp_alloc);
            fprintf(stderr, "| prev->%-14p |\n", PREV_EMPTY_BLKP(now_bp));
            fprintf(stderr, "| next->%-14p |\n", NEXT_EMPTY_BLKP(now_bp));
            fprintf(stderr, "+----------------------+\n");

        }

        now_bp = NEXT_BLKP(now_bp);
        //fprintf(stderr, "+----------------------+\n");
    }
    fprintf(stderr, "************************\n");
    size_t heap_size = mem_heapsize();
    size_t used_percent = (size_t)((double)used_size / (double)heap_size * 100.);
    fprintf(stderr, "* head->%-14p *\n", head_empty_blkp);
    fprintf(stderr, "* %-6i/%-8i(%2i%%) *\n", used_size, heap_size, used_percent);
    fprintf(stderr, "************************\n");
}
#else
#define LOG_INFO(fmt, ...)
#define PRINT_HEAP()
#endif




/* 
 * mm_init - initialize the malloc package.
 */
int mm_init(void)
{
    LOG_INFO("init\n");
    head_empty_blkp = NULL;
    return 0;
}

/* 
 * mm_malloc - Allocate a block by incrementing the brk pointer.
 *     Always allocate a block whose size is a multiple of the alignment.
 */
void *mm_malloc(size_t size)
{
    LOG_INFO("alloc %d\n", size);

    int new_size = ALIGN(size + SIZE_T_SIZE_2);

    char *res = NULL;
    
    char *now_bp = head_empty_blkp;
    size_t bp_size = MAX_HEAP;
    while (now_bp) {
        size_t now_size = GET_SIZE(HDRP(now_bp));
        if (new_size <= now_size) {
            // res = now_bp;
            // bp_size = now_size;
            // break;
            if (now_size < bp_size) {
                res = now_bp;
                bp_size = now_size;
            }
        }
        now_bp = NEXT_EMPTY_BLKP(now_bp);
    }

    if (!res) {
        if ((res = (char *)mem_sbrk(new_size)) == NULL) {
            LOG_INFO("alloc error\n");
            return NULL;
        }
        
        res += SIZE_T_SIZE;

        PUT(HDRP(res), PACK(new_size, 1));
        PUT(FTRP(res), PACK(new_size, 1));
    }
    else {
        // check if the remain size is less than MIN_BLK_SIZE
        size_t rem_size = bp_size - new_size;
        rem_size = rem_size <= MIN_BLK_SIZE ? 0 : rem_size;
        new_size = bp_size - rem_size;

        char *prev_bp = PREV_EMPTY_BLKP(res);
        char *next_bp = NEXT_EMPTY_BLKP(res);

        PUT(HDRP(res), PACK(new_size, 1));
        PUT(FTRP(res), PACK(new_size, 1));

        if (rem_size > 0) {
            char *rem_bp = NEXT_BLKP(res);

            PUT(HDRP(rem_bp), rem_size);
            PUT(FTRP(rem_bp), rem_size);

            PREV_EMPTY_BLKP(rem_bp) = prev_bp;
            if (prev_bp) NEXT_EMPTY_BLKP(prev_bp) = rem_bp;
            else head_empty_blkp = rem_bp;

            NEXT_EMPTY_BLKP(rem_bp) = next_bp;
            if (next_bp) PREV_EMPTY_BLKP(next_bp) = rem_bp;
        }
        else {
            if (prev_bp) NEXT_EMPTY_BLKP(prev_bp) = next_bp;
            else head_empty_blkp = next_bp;

            if (next_bp) PREV_EMPTY_BLKP(next_bp) = prev_bp;
        }
    }

    PRINT_HEAP();
    LOG_INFO("return %p\n", res);
    return res;
}

/*
 * mm_free - Freeing a block does nothing.
 */
void mm_free(void *ptr)
{
    LOG_INFO("free %p\n", ptr);

    char *bp = (char *)(ptr);
    char *new_bp = bp;
    size_t new_bp_size = GET_SIZE(HDRP(bp));
    char *prev_bp = NULL;
    char *next_bp = NULL;
    int find_prev = 1;
    int find_next = 1;

    if (!OUTOF_HEAP(PREV_BLKP(bp)) && IS_EMPTY(HDRP(PREV_BLKP(bp)))) {
        new_bp_size += GET_SIZE(HDRP(PREV_BLKP(bp)));
        new_bp = PREV_BLKP(bp);
        prev_bp = PREV_EMPTY_BLKP(PREV_BLKP(bp));
        find_prev = 0;
    }

    if (!OUTOF_HEAP(NEXT_BLKP(bp)) && IS_EMPTY(HDRP(NEXT_BLKP(bp)))) {
        new_bp_size += GET_SIZE(HDRP(NEXT_BLKP(bp)));
        next_bp = NEXT_EMPTY_BLKP(NEXT_BLKP(bp));
        find_next = 0;
    }

    PUT(HDRP(new_bp), new_bp_size);
    PUT(FTRP(new_bp), new_bp_size);

    if (find_next) {
        char *now_bp = NEXT_BLKP(new_bp);
        while (!OUTOF_HEAP(now_bp)) {
            if (IS_EMPTY(HDRP(now_bp))) {
                next_bp = now_bp;
                break;
            }
            now_bp = NEXT_BLKP(now_bp);
        }
    }
    NEXT_EMPTY_BLKP(new_bp) = next_bp;
    if (next_bp) PREV_EMPTY_BLKP(next_bp) = new_bp;

    if (find_prev) {
        char *now_bp = PREV_BLKP(new_bp);
        while (!OUTOF_HEAP(now_bp)) {
            if (IS_EMPTY(HDRP(now_bp))) {
                prev_bp = now_bp;
                break;
            }
            now_bp = PREV_BLKP(now_bp);
        }
    }
    PREV_EMPTY_BLKP(new_bp) = prev_bp;
    if (prev_bp) NEXT_EMPTY_BLKP(prev_bp) = new_bp;
    else head_empty_blkp = new_bp;


    PRINT_HEAP();
}

/*
 * mm_realloc - Implemented simply in terms of mm_malloc and mm_free
 */
void *mm_realloc(void *ptr, size_t size)
{
    LOG_INFO("realloc %p %d\n ", ptr, size);

    void *res = mm_malloc(size);
    if (!res) return NULL;

    size_t old_size = GET_SIZE(HDRP(ptr));

    memcpy(res, ptr, MIN(size, old_size));
    mm_free(ptr);

    return res;
}