#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>
#include "freelist.h"

#define MEMORY_SIZE  65535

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

int main(int argc, char *argv[]) {

    // your solution goes here
    return 0;
}