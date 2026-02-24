#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "bump.h"

#define MEMORY_SIZE 4096

// do not remove or modify this function
// cur - pointer to the next available free blockf
// size - size of the memory array 
void mmap(size_t cur, size_t size) {
    size_t free_space = size - cur;
    printf("\n");
    if (cur > 0) {
        printf("%5d +---------------+\n", 0);
        printf("       | USED          |\n");
        printf("       | %-10zu B |\n", cur);
    }
    if (free_space > 0) {
        printf("%5zu +---------------+ <-- cur\n", cur);
        printf("       | FREE          |\n");
        printf("       | %-10zu B |\n", free_space);
    }
    printf("%5zu +---------------+\n", size);
    printf("\n");
    printf("Summary: %zu used, %zu free\n", cur, free_space);
    printf("\n");
}

size_t align8(size_t n) {
    return (n + 7) & ~7;
}

void process_file(FILE *fp) {
    size_t cur = 0;
    char cmd[64];
    char numstr[64];

    while (fscanf(fp, "%63s", cmd) != EOF) {

        if (strcmp(cmd, "alloc") == 0 || strcmp(cmd, "allocate") == 0) {
            // Read as string first to preserve exact representation
            fscanf(fp, "%63s", numstr);
            
            // Check for negative
            int is_negative = (numstr[0] == '-');
            
            if (is_negative) {
                printf("%s %s: FAILED ptr=%zu\n", cmd, numstr, cur);
            } else {
                size_t num = (size_t)strtoull(numstr, NULL, 10);
                size_t aligned = align8(num);
                if (aligned < 8) aligned = 8;

                if (num > MEMORY_SIZE || cur + aligned > MEMORY_SIZE) {
                    printf("%s %s: FAILED ptr=%zu\n", cmd, numstr, cur);
                } else {
                    cur += aligned;
                    printf("%s %s: OK ptr=%zu\n", cmd, numstr, cur);
                }
            }

        } else if (strcmp(cmd, "dealloc") == 0 || strcmp(cmd, "deallocate") == 0) {
            cur = 0;
            printf("%s: OK\n", cmd);

        } else if (strcmp(cmd, "mmap") == 0) {
            mmap(cur, MEMORY_SIZE);
        }
    }
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        printf("Usage: %s <input.txt>\n", argv[0]);
        return 1;
    }
// your solution goes here
    FILE *fp = fopen(argv[1], "r");
    if (!fp) return 1;
    process_file(fp);
    fclose(fp);
    return 0;
}