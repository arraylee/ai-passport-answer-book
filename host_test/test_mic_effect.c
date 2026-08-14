#include <assert.h>
#include <stdint.h>
#include <stdio.h>

typedef struct {
    uint16_t core_height;
    uint16_t halo_diameter;
    uint8_t halo_opacity;
} ab_ui_mic_effect_t;

extern ab_ui_mic_effect_t ab_ui_mic_effect(uint16_t meter_units);

int main(void)
{
    const ab_ui_mic_effect_t quiet = ab_ui_mic_effect(0);
    const ab_ui_mic_effect_t medium = ab_ui_mic_effect(500);
    const ab_ui_mic_effect_t loud = ab_ui_mic_effect(1000);
    const ab_ui_mic_effect_t clamped = ab_ui_mic_effect(2000);

    assert(quiet.core_height < medium.core_height);
    assert(medium.core_height < loud.core_height);
    assert(quiet.halo_diameter < medium.halo_diameter);
    assert(medium.halo_diameter < loud.halo_diameter);
    assert(quiet.halo_opacity < medium.halo_opacity);
    assert(medium.halo_opacity < loud.halo_opacity);
    assert(clamped.core_height == loud.core_height);
    assert(clamped.halo_diameter == loud.halo_diameter);
    assert(clamped.halo_opacity == loud.halo_opacity);
    puts("microphone effect tests passed");
    return 0;
}
