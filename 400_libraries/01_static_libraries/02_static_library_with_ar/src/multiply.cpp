#include "numbers.h"

int multiply(int a, int b)
{
    int result = 0;

    while(b > 0)
    {
        result += a;
        b = subtract(b, 1);
    }

    return result;
}