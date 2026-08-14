#include "answer_book/session.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static const ab_audio_summary_t VALID_AUDIO = {
    .voiced_ms = 340,
    .peak_centidbfs = -2700,
    .current_centidbfs = -3100,
};

static const ab_audio_summary_t QUIET_AUDIO = {
    .voiced_ms = 0,
    .peak_centidbfs = -6100,
    .current_centidbfs = -6500,
};

static void test_owner_and_duration_boundary(void)
{
    ab_session_t session;
    ab_session_init(&session);
    assert(ab_session_press(&session, 1, 1000));
    assert(!ab_session_press(&session, 2, 1100));
    assert(ab_session_release(&session, 2, 3000, VALID_AUDIO)
        == AB_RELEASE_IGNORED);
    assert(ab_session_release(&session, 1, 2999, VALID_AUDIO)
        == AB_RELEASE_TOO_SHORT);
    assert(ab_session_view(&session).state == AB_STATE_TOO_SHORT);

    ab_session_init(&session);
    assert(ab_session_press(&session, 0, 1000));
    assert(ab_session_release(&session, 0, 3000, VALID_AUDIO)
        == AB_RELEASE_REVEAL);
    assert(ab_session_view(&session).state == AB_STATE_PAGE_TURN);
}

static void test_quiet_and_mic_error_recover(void)
{
    ab_session_t session;
    ab_session_init(&session);
    assert(ab_session_press(&session, 2, 100));
    assert(ab_session_release(&session, 2, 2200, QUIET_AUDIO)
        == AB_RELEASE_TOO_SHORT);
    ab_session_tick(&session, 3799);
    assert(ab_session_view(&session).state == AB_STATE_TOO_SHORT);
    ab_session_tick(&session, 3800);
    assert(ab_session_view(&session).state == AB_STATE_IDLE);

    assert(ab_session_press(&session, 0, 4000));
    ab_session_audio_error(&session, 4100);
    assert(ab_session_view(&session).state == AB_STATE_MIC_ERROR);
    assert(ab_session_press(&session, 1, 4200));
    assert(ab_session_view(&session).state == AB_STATE_LISTENING);
    assert(ab_session_view(&session).owner_button == 1);
}

static void test_page_turn_waits_for_answer(void)
{
    ab_session_t session;
    ab_session_init(&session);
    assert(ab_session_press(&session, 0, 1000));
    assert(ab_session_release(&session, 0, 3000, VALID_AUDIO)
        == AB_RELEASE_REVEAL);
    ab_session_tick(&session, 3900);
    assert(ab_session_view(&session).state == AB_STATE_PAGE_TURN);
    assert(ab_session_set_answer(&session, 17));
    ab_session_tick(&session, 3900);
    const ab_session_view_t view = ab_session_view(&session);
    assert(view.state == AB_STATE_ANSWER);
    assert(view.answer_index == 17);
    assert(ab_session_press(&session, 2, 5000));
    assert(ab_session_view(&session).state == AB_STATE_LISTENING);
}

int main(void)
{
    test_owner_and_duration_boundary();
    test_quiet_and_mic_error_recover();
    test_page_turn_waits_for_answer();
    puts("session tests passed");
    return 0;
}
