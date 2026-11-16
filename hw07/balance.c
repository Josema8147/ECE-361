
#include <stdio.h>
#include "istack.h"

/*
 * Returns the closing bracket that matches an opening bracket.
 */
static char expected_close(int opening)
{
    switch (opening) {
        case '(':
            return ')';
        case '[':
            return ']';
        case '{':
            return '}';
        default:
            return '?';
    }
}

/*
 * Checks whether an opening and closing bracket match.
 */
static int brackets_match(int opening, int closing)
{
    return expected_close(opening) == closing;
}

int main(void)
{
    istack_t *stack = istack_create();

    if (stack == NULL) {
        fprintf(stderr, "Memory allocation failed\n");
        return 1;
    }

    size_t pairs = 0;
    size_t deepest = 0;

    size_t line = 1;
    size_t column = 1;

    int ch;

    while ((ch = getchar()) != EOF) {

        /* Handle opening brackets. */
        if (ch == '(' || ch == '[' || ch == '{') {

            if (istack_push(stack, ch) == -1) {
                fprintf(stderr, "Memory allocation failed\n");
                istack_destroy(stack);
                return 1;
            }

            /* Update deepest nesting level. */
            if (istack_count(stack) > deepest) {
                deepest = istack_count(stack);
            }
        }

        /* Handle closing brackets. */
        else if (ch == ')' || ch == ']' || ch == '}') {

            int opening;

            /* No opening bracket exists. */
            if (istack_is_empty(stack)) {
                printf("line %zu, column %zu: "
                       "found '%c', nothing open\n",
                       line, column, ch);

                istack_destroy(stack);
                return 1;
            }

            /* Remove the most recent opening bracket. */
            istack_pop(stack, &opening);

            /* Check whether the brackets match. */
            if (!brackets_match(opening, ch)) {

                printf("line %zu, column %zu: "
                       "found '%c', expected '%c'\n",
                       line, column, ch,
                       expected_close(opening));

                istack_destroy(stack);
                return 1;
            }

            pairs++;
        }

        /* Update line and column positions. */
        if (ch == '\n') {
            line++;
            column = 1;
        }
        else {
            column++;
        }
    }

    /* Check whether any opening brackets remain. */
    if (!istack_is_empty(stack)) {

        int opening;
        size_t remaining = istack_count(stack);

        istack_peek(stack, &opening);

        printf("end of input: %zu still open, "
               "innermost '%c'\n",
               remaining, opening);

        istack_destroy(stack);
        return 1;
    }

    /* All brackets were balanced. */
    printf("balanced: %zu pairs, deepest %zu\n",
           pairs, deepest);

    istack_destroy(stack);

    return 0;
}