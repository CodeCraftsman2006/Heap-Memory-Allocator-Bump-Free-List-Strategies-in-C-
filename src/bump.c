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
    char line[256];

    while (fgets(line, sizeof(line), fp) != NULL) {
        /* trim leading whitespace */
        char *p = line;
        while (*p == ' ' || *p == '\t') p++;
        if (*p == '\n' || *p == '\r' || *p == '\0') continue;

        /* trim trailing newline */
        char *nl = p + strlen(p) - 1;
        while (nl >= p && (*nl == '\n' || *nl == '\r')) *nl-- = '\0';

        int is_allocate = (strncmp(p, "allocate", 8) == 0 && (p[8]==' '||p[8]=='\t'||p[8]=='\0'));
        int is_alloc    = (strncmp(p, "alloc", 5) == 0    && (p[5]==' '||p[5]=='\t'||p[5]=='\0'));

        if (is_allocate || is_alloc) {
            const char *cmdword = is_allocate ? "allocate" : "alloc";
            char *rest = p + (is_allocate ? 8 : 5);
            while (*rest == ' ' || *rest == '\t') rest++;

            if (*rest == '\0') continue; /* no number, skip */

            int is_neg = (*rest == '-');
            if (is_neg) {
                printf("%s %s: FAILED ptr=%zu\n", cmdword, rest, cur);
            } else {
                size_t num = (size_t)strtoull(rest, NULL, 10);
                size_t aligned = align8(num);
                if (aligned < 8) aligned = 8;
                if (num > MEMORY_SIZE || cur + aligned > MEMORY_SIZE) {
                    printf("%s %s: FAILED ptr=%zu\n", cmdword, rest, cur);
                } else {
                    cur += aligned;
                    printf("%s %s: OK ptr=%zu\n", cmdword, rest, cur);
                }
            }

        } else if (strcmp(p, "deallocate") == 0) {
            cur = 0;
            printf("deallocate: OK\n");
        } else if (strcmp(p, "dealloc") == 0) {
            cur = 0;
            printf("dealloc: OK\n");
        } else if (strcmp(p, "mmap") == 0) {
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