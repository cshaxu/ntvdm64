#include <string.h>

int ccpu_high_linear_page(void);
int ccpu_bios_access(void);

int main(int argc, char **argv)
{
    if (argc != 2)
        return 2;
    if (strcmp(argv[1], "high-linear-page") == 0)
        return ccpu_high_linear_page();
    if (strcmp(argv[1], "bios-access") == 0)
        return ccpu_bios_access();
    return 2;
}
