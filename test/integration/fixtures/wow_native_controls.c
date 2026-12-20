#include <stdio.h>

int wow_fill_window_fixture(void);

int main(void)
{
    int failures = wow_fill_window_fixture() != 0;
    printf("native-controls failures=%d\n", failures);
    return failures;
}
