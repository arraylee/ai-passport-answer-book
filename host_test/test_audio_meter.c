#include "answer_book/audio_meter.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static void fill_alternating(int16_t *samples, size_t count, int16_t amplitude)
{
    for (size_t index = 0; index < count; ++index) {
        samples[index] = (index & 1u) == 0u ? amplitude : (int16_t)-amplitude;
    }
}

static void test_silence_and_dc_fail(void)
{
    int16_t dc[320];
    for (size_t index = 0; index < 320; ++index) {
        dc[index] = 1200;
    }
    ab_audio_meter_t meter;
    ab_audio_meter_reset(&meter);
    ab_audio_meter_push(&meter, dc, 320, 20);
    const ab_audio_summary_t summary = ab_audio_meter_snapshot(&meter);
    assert(summary.current_centidbfs == AB_AUDIO_FLOOR_CDBFS);
    assert(!ab_audio_is_valid(summary));
}

static void test_sustained_signal_passes(void)
{
    int16_t speech[320];
    fill_alternating(speech, 320, 1800);
    ab_audio_meter_t meter;
    ab_audio_meter_reset(&meter);
    for (int frame = 0; frame < 15; ++frame) {
        ab_audio_meter_push(&meter, speech, 320, 20);
    }
    const ab_audio_summary_t summary = ab_audio_meter_snapshot(&meter);
    assert(summary.voiced_ms == 300);
    assert(summary.peak_centidbfs > AB_AUDIO_PEAK_THRESHOLD_CDBFS);
    assert(ab_audio_is_valid(summary));
}

static void test_single_transient_fails(void)
{
    int16_t transient[320];
    fill_alternating(transient, 320, 12000);
    ab_audio_meter_t meter;
    ab_audio_meter_reset(&meter);
    ab_audio_meter_push(&meter, transient, 320, 20);
    assert(!ab_audio_is_valid(ab_audio_meter_snapshot(&meter)));
}

static void test_level_units_clamp(void)
{
    assert(ab_audio_level_units(-7000) == 0);
    assert(ab_audio_level_units(-6000) == 0);
    assert(ab_audio_level_units(-3600) == 500);
    assert(ab_audio_level_units(-1200) == 1000);
    assert(ab_audio_level_units(-200) == 1000);
}

int main(void)
{
    test_silence_and_dc_fail();
    test_sustained_signal_passes();
    test_single_transient_fails();
    test_level_units_clamp();
    puts("audio meter tests passed");
    return 0;
}
