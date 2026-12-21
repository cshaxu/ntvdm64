import assert from 'node:assert/strict';

export function verifyMenuWitnesses(kind, has) {
    if (kind === 'menu-resource') {
        assert(has(/^WOW_ORIGINAL_MENU_THUNKS errors=0 cases=6 allocations=0$/));
        assert(has(/^WOW_ORIGINAL_MENU_RESOURCE errors=0 resource_cases=8 parser_cases=8 invalid_repeats=64$/));
    } else if (kind === 'menu-cleanup') {
        assert(has(/^WOW_MENU_CLEANUP errors=0$/));
    } else if (kind === 'process-retirement') {
        assert(has(/^WOW_PROCESS_RETIREMENT errors=0 rounds=2 refusal=2 callout=1$/));
    } else if (kind === 'retirement-lock') {
        assert(has(/^WOW_RETIREMENT_LOCK errors=0 competitor_excluded=2$/));
    } else if (kind === 'window-borrow') {
        assert(has(/^WOW_MENU_TREE errors=0 tracking=1 modes=2$/));
    }
}
