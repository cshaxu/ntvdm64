#include "../../../src/compat/wow_user_borrow_scope.c"

BOOL WINAPI fixture_user_borrow_window_relation(wow_window_words_binding *source,
    ULONG relation, wow_window_words_binding **target)
{
    return borrow_window_relation_indexed(source, relation, target, NULL, 0);
}
