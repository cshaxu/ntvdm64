#include "common/base_srv/scope.h"
#include "launch_options.h"

static const wchar_t *skip_space(const wchar_t *text)
{
    while (*text == L' ' || *text == L'\t') ++text;
    return text;
}

int run16_parse_launch_options(const wchar_t *command, run16_launch_options *options)
{
    int has_id=0;
    if (!options) return 0;
    *options=(run16_launch_options){0};
    if (!command) return 0;
    command=skip_space(command);
    while (command[0]==L'-' && command[1]==L'-') {
        size_t length=wcscspn(command,L" \t");
        if (!options->wait && length==6 && !wcsncmp(command,L"--wait",6))
            options->wait=1;
        else if (!has_id && broker_parse_id(command,length,&options->run16_id))
            has_id=1;
        else return 0;
        command=skip_space(command+length);
    }
    if (!*command) return 0;
    options->command=command;
    return 1;
}
