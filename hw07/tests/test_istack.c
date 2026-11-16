
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

#include "../istack.h"

static int passed = 0;
static int failed = 0;

#define TEST(name, condition) do { \
    if (condition) { \
        printf("PASS: %s\n", name); \
        passed++; \
    } else { \
        printf("FAIL: %s\n", name); \
        failed++; \
    } \
} while (0)

/* Test 1: Pop on empty stack leaves *v unchanged. */
static void test_empty_pop(void)
{
    istack_t *s = istack_create();
    int v = 123;

    int result = istack_pop(s, &v);

    TEST("empty pop leaves value unchanged",
         result == -1 && v == 123);

    istack_destroy(s);
}

/* Test 2: Peek on empty stack leaves *v unchanged. */
static void test_empty_peek(void)
{
    istack_t *s = istack_create();
    int v = 456;

    int result = istack_peek(s, &v);

    TEST("empty peek leaves value unchanged",
         result == -1 && v == 456);

    istack_destroy(s);
}

/* Test 3: Last in, first out. */
static void test_lifo(void)
{
    istack_t *s = istack_create();
    int a, b, c;

    istack_push(s, 10);
    istack_push(s, 20);
    istack_push(s, 30);

    istack_pop(s, &a);
    istack_pop(s, &b);
    istack_pop(s, &c);

    TEST("last in, first out",
         a == 30 && b == 20 && c == 10);

    istack_destroy(s);
}

/* Test 4: Capacity doubles from 8 to 16. */
static void test_capacity_growth(void)
{
    istack_t *s = istack_create();

    bool initial = istack_capacity(s) == 8;

    for (int i = 0; i < 8; i++) {
        istack_push(s, i);
    }

    bool full = istack_count(s) == 8 &&
                istack_capacity(s) == 8;

    istack_push(s, 8);

    bool doubled = istack_capacity(s) == 16;

    bool values_correct = true;
    for (int i = 8; i >= 0; i--) {
        int v;
        if (istack_pop(s, &v) != 0 || v != i) {
            values_correct = false;
            break;
        }
    }

    TEST("capacity starts at 8, doubles to 16, preserves values",
         initial && full && doubled && values_correct);

    istack_destroy(s);
}

/* Test 5: 1000 pushes and pops. */
static void test_many_values(void)
{
    istack_t *s = istack_create();
    bool correct = true;

    for (int i = 0; i < 1000; i++) {
        if (istack_push(s, i) != 0) {
            correct = false;
            break;
        }
    }

    for (int i = 999; i >= 0 && correct; i--) {
        int v;

        if (istack_pop(s, &v) != 0 || v != i) {
            correct = false;
        }
    }

    TEST("1000 pushes and pops", correct);

    istack_destroy(s);
}

/* Test 6: to_array returns bottom-first independent copy. */
static void test_to_array(void)
{
    istack_t *s = istack_create();

    istack_push(s, 10);
    istack_push(s, 20);
    istack_push(s, 30);

    size_t n = 0;
    int *array = istack_to_array(s, &n);

    bool correct = array != NULL &&
                   n == 3 &&
                   array[0] == 10 &&
                   array[1] == 20 &&
                   array[2] == 30;

    if (array != NULL) {
        array[0] = 999;
        correct = correct && istack_peek(s, &array[0]) == 0 &&
                  array[0] == 30;
    }

    TEST("to_array is bottom-first and independent", correct);

    free(array);
    istack_destroy(s);
}

/* Test 7: NULL arguments. */
static void test_null_arguments(void)
{
    int v = 42;
    size_t n = 99;

    bool correct =
        istack_push(NULL, 1) == -1 &&
        istack_pop(NULL, &v) == -1 &&
        istack_peek(NULL, &v) == -1 &&
        istack_count(NULL) == 0 &&
        istack_is_empty(NULL) &&
        istack_capacity(NULL) == 0 &&
        istack_to_array(NULL, &n) == NULL &&
        n == 0;

    istack_destroy(NULL);

    TEST("NULL arguments", correct);
}

/* Test 8: Two stacks are independent. */
static void test_independent_stacks(void)
{
    istack_t *a = istack_create();
    istack_t *b = istack_create();

    istack_push(a, 100);
    istack_push(b, 200);
    istack_push(a, 300);

    int x, y;

    istack_pop(a, &x);
    istack_pop(b, &y);

    TEST("two stacks are independent", x == 300 && y == 200);

    istack_destroy(a);
    istack_destroy(b);
}

/* Test 9: Destroying a nonempty stack. */
static void test_destroy_nonempty(void)
{
    istack_t *s = istack_create();

    for (int i = 0; i < 20; i++) {
        istack_push(s, i);
    }

    istack_destroy(s);

    TEST("destroy nonempty stack", true);
}

int main(void)
{
    test_empty_pop();
    test_empty_peek();
    test_lifo();
    test_capacity_growth();
    test_many_values();
    test_to_array();
    test_null_arguments();
    test_independent_stacks();
    test_destroy_nonempty();

    printf("\nResults: %d passed, %d failed\n",
           passed, failed);

    return failed == 0 ? 0 : 1;
}