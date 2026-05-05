#include <stdio.h>
#include <stdlib.h>
#include <math.h>

long pthFactor(long n, long p)
{
    if (n <= 0 || p <= 0)

        return 0;

    long sqrtN = (long)sqrt((double)n);
    long *small = (long *)malloc((sqrtN + 2) * sizeof(long));
    if (!small)
        return 0;
    long count = 0;
    for (long d = 1; d <= sqrtN; d++)
    {
        if (n % d == 0)
        {
            small[count++] = d;
        }
    }

    int is_perfect_square = (sqrtN * sqrtN == n);
    long total = is_perfect_square ? (2 * count - 1) : (2 * count);

    if (p > total)
    {
        free(small);
        return 0;
    }

    long result;

    if (p <= count)
    {

        result = small[p - 1];
    }
    else
    {

        long large_index = p - count - 1;
        long start = is_perfect_square ? count - 2 : count - 1;
        result = n / small[start - large_index];
    }

    free(small);
    return result;
}

int main(void)
{

    struct
    {
        long n;
        long p;
        long expected;
    } tests[] = {
        {10, 3, 5},
        {10, 1, 1},
        {10, 4, 10},
        {10, 5, 0},
        {9, 2, 3},
        {9, 3, 9},
        {1, 1, 1},
        {12, 4, 4},
        {1000000000000000L, 1, 1},
    };

    int n_tests = sizeof(tests) / sizeof(tests[0]);
    int passed = 0;

    for (int i = 0; i < n_tests; i++)
    {
        long got = pthFactor(tests[i].n, tests[i].p);
        int ok = (got == tests[i].expected);
        printf("n=%-18ld p=%-4ld expected=%-6ld got=%-6ld  %s\n",
              tests[i].n, tests[i].p,
              tests[i].expected, got,
              ok ? "PASS" : "FAIL");
        if (ok)
            passed++;
    }

    printf("\n%d / %d tests passed.\n", passed, n_tests);
    return 0;
}
