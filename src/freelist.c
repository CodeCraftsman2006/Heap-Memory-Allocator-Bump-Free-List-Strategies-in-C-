#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>
#include "freelist.h"

#define MEMORY_SIZE 65535
#define HEADER_SIZE (4 * sizeof(uint16_t))
#define NULL_PTR UINT16_MAX

uint8_t memory[MEMORY_SIZE];

typedef struct {
    uint16_t prev;
    uint16_t next;
    uint16_t size;
    uint16_t used;
} header_t;

uint16_t *alloc_table = NULL;
uint32_t alloc_count = 0;
uint32_t alloc_capacity = 0;

header_t *get_header(uint16_t addr) {
    return (header_t *)(memory + addr);
}

// DO NOT REMOVE OR MODIFY THIS FUNCTION
// memory points to the beginning of the memory array
void freelist_mmap(uint8_t *memory) {
    printf("\n");
    
    
    uint16_t cur = 0;
    uint16_t block_num = 0;
    uint16_t total_used = 0;
    uint16_t total_free = 0;
    
    // header has 4 short ints
    const uint16_t header_size = 4 * sizeof(uint16_t);
    
    uint16_t MEM_MAX = UINT16_MAX;

    while (cur != MEM_MAX) {
        // header contains these values 
        // in this order
        uint16_t *header = (uint16_t *)(memory + cur);
        uint16_t prev = header[0];
        uint16_t next = header[1];
        uint16_t size = header[2];
        uint16_t used = header[3];
        
        if (used) {
            total_used += size;
        } else {
            total_free += size;
        }
        
        printf("%5u +--------------------+\n", cur);
        printf("      | Block %-3d %-8s |\n", block_num, used ? "[USED]" : "[FREE]");
        printf("      | header:  %-10u |\n", header_size);
        printf("      | data:  %-10u |\n", size - header_size);
        
        if (prev == MEM_MAX) {
            printf("      | prev:  NULL        |\n");
        } else {
            printf("      | prev:  %-10u |\n", prev);
        }
        
        if (next == MEM_MAX) {
            printf("      | next:  NULL        |\n");
        } else {
            printf("      | next:  %-10u |\n", next);
        }

        if (next == MEM_MAX) {
            break;
        }
        
        cur = next;
        block_num++;
    }
    
    printf("%5u +--------------------+\n", MEMORY_SIZE);
    printf("\n");
    printf("Summary: %d blocks, %u used, %u free\n", block_num + 1, total_used, total_free);
    printf("\n");
}


//DO NOT REMOVE OR MODIFY THIS FUNCTION
void usage() {
    printf("Usage: freelist [options] <input.txt>\n");
    printf("\n");
    printf("Options:\n");
    printf("  -f     first-fit allocation strategy (default)\n");
    printf("  -b     best-fit allocation strategy\n");
    printf("  -w     worst-fit allocation strategy\n");
    printf("  -h     Show this help\n");
    printf("\n");
    printf("Commands in input file:\n");
    printf("  alloc <size>       allocate block of given size\n");
    printf("  dealloc <id>          free block by allocation id\n");
    printf("  mmap               show memory map\n");
}



uint16_t align8(uint16_t n) {
    return (n + 7) & ~7;
}

//selecting block()
uint16_t select_block(uint16_t needed, char strategy) {

    uint16_t cur = 0;
    uint16_t best = NULL_PTR;

    while (cur != NULL_PTR) {
        header_t *h = get_header(cur);

        if (!h->used && h->size >= needed) {

            if (strategy == 'f')
                return cur;

            if (strategy == 'b') {
                if (best == NULL_PTR ||
                    h->size < get_header(best)->size)
                    best = cur;
            }

            if (strategy == 'w') {
                if (best == NULL_PTR ||
                    h->size > get_header(best)->size)
                    best = cur;
            }
        }

        cur = h->next;
    }

    return best;
}

//split_block()
void split_block(uint16_t addr, uint16_t needed) {

    header_t *h = get_header(addr);

    if (h->size >= needed + HEADER_SIZE + 8) {

        uint16_t new_addr = addr + needed;
        header_t *new_block = get_header(new_addr);

        new_block->size = h->size - needed;
        new_block->used = 0;

        new_block->prev = addr;
        new_block->next = h->next;

        if (h->next != NULL_PTR)
            get_header(h->next)->prev = new_addr;

        h->next = new_addr;
        h->size = needed;
    }
}



//coalesce() block()
void coalesce(uint16_t addr) {

    header_t *h = get_header(addr);

    // merge with next
    if (h->next != NULL_PTR) {
        header_t *next = get_header(h->next);

        if (!next->used) {
            h->size += next->size;
            h->next = next->next;

            if (next->next != NULL_PTR)
                get_header(next->next)->prev = addr;
        }
    }

    // mergin with da prev
    if (h->prev != NULL_PTR) {
        header_t *prev = get_header(h->prev);

        if (!prev->used) {
            prev->size += h->size;
            prev->next = h->next;

            if (h->next != NULL_PTR)//i pray
                get_header(h->next)->prev = h->prev;
        }
    }
}


//allocate() block:
void allocate(uint16_t size, char strategy) {

    uint16_t original_size = size;
    size = align8(size);
    if (size < 8) size = 8;
    uint16_t needed = size + HEADER_SIZE;

    uint16_t addr = select_block(needed, strategy);

    if (addr == NULL_PTR) {
        printf("alloc %u: FAILED\n", original_size);
        return;
    }

    split_block(addr, needed);

    header_t *h = get_header(addr);
    h->used = 1;

    uint16_t data_ptr = addr + HEADER_SIZE;
    printf("alloc %u: OK id=%u data_ptr=%u\n", original_size, alloc_count, data_ptr);

    if (alloc_count >= alloc_capacity) {
        alloc_capacity = alloc_capacity == 0 ? 64 : alloc_capacity * 2;
        alloc_table = realloc(alloc_table, alloc_capacity * sizeof(uint16_t));
    }
    alloc_table[alloc_count++] = addr;
}

//deallocate() block:
void deallocate(uint32_t id) {

    if (id >= alloc_count) {
        printf("dealloc %u: FAILED\n", id);
        return;
    }

    uint16_t addr = alloc_table[id];
    header_t *h = get_header(addr);

    if (!h->used) {
        printf("dealloc %u: FAILED\n", id);
        return;
    }

    h->used = 0;
    coalesce(addr);
    printf("dealloc %u: OK\n", id);
}

//process_file() block:


void process_file(FILE *fp, char strategy) {
    char cmd[20];
    uint32_t num;

    while (fscanf(fp, "%s", cmd) != EOF) {

        if (strcmp(cmd, "alloc") == 0) {
            fscanf(fp, "%u", &num);
            allocate((uint16_t)num, strategy);

        } else if (strcmp(cmd, "dealloc") == 0) {
            fscanf(fp, "%u", &num);
            deallocate(num);

        } else if (strcmp(cmd, "mmap") == 0) {
            freelist_mmap(memory);
        }
    }
}

int main(int argc, char *argv[]) {
    //your solution goes here
    char strategy = 'f';
    char *file = NULL;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-b") == 0) strategy = 'b';
        else if (strcmp(argv[i], "-w") == 0) strategy = 'w';
        else if (strcmp(argv[i], "-f") == 0) strategy = 'f';
        else if (strcmp(argv[i], "-h") == 0) { usage(); return 0; }
        else file = argv[i];
    }

    if (!file) {
        usage();
        return 1;
    }

    if (strategy == 'f') printf("Strategy: first-fit\n");
    else if (strategy == 'b') printf("Strategy: best-fit\n");
    else if (strategy == 'w') printf("Strategy: worst-fit\n");

    FILE *fp = fopen(file, "r");
    if (!fp) return 1;

    // Initialize first block
    header_t *h = (header_t *)memory;
    h->prev = NULL_PTR;
    h->next = NULL_PTR;
    h->size = MEMORY_SIZE;
    h->used = 0;

    process_file(fp, strategy);

    fclose(fp);
    return 0;
}