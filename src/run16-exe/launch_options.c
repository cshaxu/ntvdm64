#include "launch_options.h"

static const wchar_t *skip_space(const wchar_t *text)
{
    while (*text == L' ' || *text == L'\t') ++text;
    return text;
}

int run16_parse_launch_options(const wchar_t *command, run16_launch_options *options)
{
    static const wchar_t wait_option[] = L"--wait";
    const size_t length = sizeof(wait_option)/sizeof(*wait_option) - 1;
    const wchar_t *target;
    if (!options) return 0;
    options->command = NULL;
    options->wait = 0;
    if (!command) return 0;
    target = skip_space(command);
    if (!wcsncmp(target, wait_option, length) &&
        (!target[length] || target[length] == L' ' || target[length] == L'\t')) {
        options->wait = 1;
        target = skip_space(target + length);
    }
    if (!*target || (target[0] == L'-' && target[1] == L'-')) return 0;
    options->command = target;
    return 1;
}
