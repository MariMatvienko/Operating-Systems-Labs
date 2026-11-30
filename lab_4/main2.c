#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <dlfcn.h>
#include <ctype.h>
#include <stdbool.h>

#include "contract.h"

#define LIB1   "liblab1.so"
#define LIB2   "liblab2.so"

#define LIB1_PATH   "$ORIGIN/" LIB1    // $ORIGIN - ищет путь относительно папки программы, а не текущей папки
#define LIB2_PATH   "$ORIGIN/" LIB2
#define LIB_DEFAULT LIB1_PATH

#define SYM_COS_DERIVATIVE  "cos_derivative"
#define SYM_SORT            "sort"

#define MAX_LINE 256
#define MAXN     256

typedef float (*cos_derivative_fn)(float, float);
typedef int *(*sort_fn)(int *, size_t); 

static void *g_handle = NULL;
static cos_derivative_fn g_cos_deriv = NULL;
static sort_fn g_sort = NULL;
static const char *g_current_lib = NULL;

static int load_library(const char *path) 
{
    void *h = dlopen(path, RTLD_NOW);
    if (h == NULL) 
    {
        fprintf(stderr, "dlopen failed: %s\n", dlerror());
        return -1;
    }

    (void)dlerror();

    const char *err;

    cos_derivative_fn cos_deriv = (cos_derivative_fn) dlsym(h, SYM_COS_DERIVATIVE);
    if ((err = dlerror()) != NULL)
    {
        fprintf(stderr, "dlsym(%s) failed: %s\n", SYM_COS_DERIVATIVE, err);
        dlclose(h);
        return -1;
    }

    sort_fn sort = (sort_fn) dlsym(h, SYM_SORT);
    if ((err = dlerror()) != NULL)
    {
        fprintf(stderr, "dlsym(%s) failed: %s\n", SYM_SORT, err);
        dlclose(h);
        return -1;
    }

    if (g_handle != NULL)  // закрываем дескриптор библиотеки, которая была до этого
    {
        dlclose(g_handle);
    }

    g_handle = h;
    g_current_lib = path;

    g_cos_deriv = cos_deriv;
    g_sort = sort;

    printf("[library loaded: %s]\n", path);
    return 0;
}

int main(void) 
{
    char line[MAX_LINE];

    if (load_library(LIB_DEFAULT) != 0) 
    {
        fprintf(stderr,"Failed to load the initial library\n");
        return 1;
    }

    printf("Commands:\n");
    printf("   0                       - switch library\n");
    printf("   1 <a> <dx>              - cos_derivative(a, dx)\n");
    printf("   2 <a1> ... <an>         - sort(array, n)\n");
    printf("   q                       - Escape\n");

    while (1) 
    {
        printf("[%s] > ", g_current_lib);
        fflush(stdout);

        if (fgets(line, sizeof(line), stdin) == NULL) break;

        char cmd = line[0];

        if (cmd == 'q' || cmd == 'Q') break;
        if (cmd == '\n' || cmd == '\0') continue;

        if (cmd == '0') 
        {
            const char *next;
            if (strstr(g_current_lib, LIB2) != NULL) 
            {
                next = LIB1_PATH;
            } else {
                next = LIB2_PATH;
            }
            load_library(next);
        } else if (cmd == '1') 
        {
            float a, dx;
            int n = sscanf(line + 1, "%f %f", &a, &dx);
            if (n != 2) 
            {
                printf("Error: command 1 requires 2 real-number arguments\n");
            } else if (g_cos_deriv == NULL) {
                printf("Error: library not loaded\n");
            } else 
            {
                float result = g_cos_deriv(a, dx);
                if (isnan(result)) 
                {
                    printf("Error: cos_derivative returned NAN\n");
                } else 
                {
                    printf("cos_derivative(%.6f, %.6f) = %.6f\n", a, dx, result);
                }
            }
        } else if (cmd == '2')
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

            int *res = g_sort(array, (size_t)n);

            printf("sort:");
            for (i = 0; i < n; i++)
                printf(" %d", array[i]);
            printf("\n");
            if (res == NULL)
                printf("Error: library returned NULL\n");
        } else 
        {
            printf("Error: Unknown command: '%c'\n", cmd);
        }
    }

    if (g_handle != NULL) 
    {
        dlclose(g_handle);
        g_handle = NULL;
    }

    return 0;
}