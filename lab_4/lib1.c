#include "contract.h"
#include <stdbool.h>
#include <math.h>
// здесь реализации номер 1: f’(x) = (f(a + dx) - f(a)) / dx 
// и пузырьковая сортировка

float cos_derivative(float a, float dx)
{
    if (isnan(a) || isinf(a) || isnan(dx) || isinf(dx)) return NAN;
    if (dx == 0.0f) return NAN;
    return (cosf(a + dx) - cosf(a)) / dx;
}

int *sort(int *array, size_t n)
{
    if (n < 2) return array;

    for (int i = 0; i < n - 1; i++)
    {
        bool swapped = false;
        
        for (int j = 0; j < n - i - 1; j++)
        {
            if (array[j] > array[j + 1])
            {
                int t = array[j];
                array[j] = array[j + 1];
                array[j + 1] = t;
                swapped = true;
            }
        }
        
        if (!swapped) break;;
    }

    return array;
}