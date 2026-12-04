/* Functions called from loader.asm using the cdecl convention:
   arguments are on the stack, the result is returned in eax. */

int sum_of_three(int arg1, int arg2, int arg3)
{
    return arg1 + arg2 + arg3;
}

int max_of_two(int a, int b)
{
    if (a > b)
        return a;
    return b;
}

int factorial(int n)
{
    if (n <= 1)
        return 1;
    return n * factorial(n - 1);    /* recursive: each call uses the stack */
}