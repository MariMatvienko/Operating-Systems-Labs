#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h> 
#include <math.h>
#include <ctype.h>

#include "contract.h"

#define MAX_LINE 256
#define MAXN     256

int main(void)
{
    char line[MAX_LINE];

    printf("Commands:\n");
    printf("  1 <a> <dx>              - cos_derivative(a, dx)\n");
    printf("  2 <a1> ... <an>         - sort(array, n)\n");
    printf("  q                       - Escape\n");

    while (1)
    {
        printf("> ");
        fflush(stdout);

        if (fgets(line, sizeof(line), stdin) == NULL) break;

        char cmd = line[0];

        if (cmd == 'q' || cmd == 'Q') break;
        if (cmd == '\n' || cmd == '\0') continue; // пустая строка

        if (cmd == '1')
        {
            float a, dx;
            int got = sscanf(line + 1, "%f %f", &a, &dx);

            if (got != 2)
            {
                printf("Error: command 1 requires 2 real arguments\n");
                continue;
            }
            if (dx == 0.0f)
            {
                printf("Error: dx must be != 0\n");
                continue;
            }

            float result = cos_derivative(a, dx);

            if (isnan(result))
                printf("Error: cos_derivative returned NaN\n");
            else
                printf("cos_derivative(%f, %f) = %f\n", a, dx, result);
        }
        else if (cmd == '2')
        {
            size_t len = strlen(line); // уберём потенциальный хвост из пробельных символов
            while (len > 0 && isspace((unsigned char)line[len - 1]))
            {
                line[len - 1] = '\0';  
                len--;
            }

            const char *p = &line[1];      // идем по строке указателем
            char *end = &line[1];
            int n = 0;

            int array[MAXN];
            long i;
            bool bad = false;

            for (i = 0; i < MAXN; i++)
            {
                p = end; // встаём курсором на то месте, где в прошлой итерации закончил strtol
                long v = strtol(p, &end, 10);

                if (end == p)              // очередной элемент не число
                {
                    printf("Error: element number %ld is not a number\n", i + 1);
                    bad = true;
                    break;
                }
                array[i] = (int)v;
                n++;
                if (*end == '\0') break; // числа закончились
            }
            if (i == MAXN && *end != '\0')
                printf("Error: too many numbers, only %d fit\n", MAXN);
            if (bad) continue;

            int *res = sort(array, (size_t)n);

            printf("sort:");
            for (i = 0; i < n; i++)
                printf(" %d", array[i]);
            printf("\n");
            if (res == NULL)               /* lib1 возвращает 0 — сортировка на месте */
                printf("   (library returned NULL; sorted in place)\n");
        }
        else
        {
            printf("Unknown command: '%c'\n", cmd);
        }
    }

    return 0;
}
