#include "answer_book/answer_picker.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static void test_indexes_stay_in_range_and_avoid_recent_five(void)
{
    ab_answer_picker_t picker;
    ab_answer_picker_init(&picker);
    size_t history[20];
    for (size_t round = 0; round < 20; ++round) {
        history[round] = ab_answer_picker_next(
            &picker, 12, (uint32_t)(round * 7u + 3u));
        assert(history[round] < 12);
        const size_t start = round > 5 ? round - 5 : 0;
        for (size_t prior = start; prior < round; ++prior) {
            assert(history[round] != history[prior]);
        }
    }
}

static void test_small_corpora_terminate_and_avoid_immediate_repeat(void)
{
    for (size_t count = 1; count <= 6; ++count) {
        ab_answer_picker_t picker;
        ab_answer_picker_init(&picker);
        size_t previous = SIZE_MAX;
        for (size_t round = 0; round < 50; ++round) {
            const size_t next = ab_answer_picker_next(&picker, count, 0);
            assert(next < count);
            if (count > 1) {
                assert(next != previous);
            }
            previous = next;
        }
    }
}

static void test_empty_corpus_returns_sentinel(void)
{
    ab_answer_picker_t picker;
    ab_answer_picker_init(&picker);
    assert(ab_answer_picker_next(&picker, 0, 123) == SIZE_MAX);
}

int main(void)
{
    test_indexes_stay_in_range_and_avoid_recent_five();
    test_small_corpora_terminate_and_avoid_immediate_repeat();
    test_empty_corpus_returns_sentinel();
    puts("answer picker tests passed");
    return 0;
}
