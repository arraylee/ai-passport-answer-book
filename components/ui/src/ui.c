#include "answer_book/ui.h"

#include "answer_book/assets.h"
#include "answer_book/ui_layout.h"
#include "lvgl.h"

#include <string.h>

#define AB_BACKGROUND_COUNT AB_BACKGROUND_RESOURCE_COUNT
#define AB_ANSWER_IMAGE_COUNT AB_ANSWER_RESOURCE_COUNT

typedef struct {
    lv_obj_t *background;
    lv_obj_t *answer;
    lv_obj_t *mic_halo_outer;
    lv_obj_t *mic_halo_inner;
    lv_obj_t *mic_core;
    lv_obj_t *page_left;
    lv_obj_t *page_right;
    lv_obj_t *page_sweep;
    lv_image_dsc_t backgrounds[AB_BACKGROUND_COUNT];
    lv_image_dsc_t answers[AB_ANSWER_IMAGE_COUNT];
    bool assets_ready;
    uint32_t revision;
} ui_state_t;

static ui_state_t U;

static lv_obj_t *make_rect(lv_obj_t *parent, int x, int y, int w, int h, uint32_t color)
{
    lv_obj_t *object = lv_obj_create(parent);
    lv_obj_remove_style_all(object);
    lv_obj_set_pos(object, x, y);
    lv_obj_set_size(object, w, h);
    lv_obj_set_style_bg_color(object, lv_color_hex(color), 0);
    lv_obj_set_style_bg_opa(object, LV_OPA_COVER, 0);
    lv_obj_remove_flag(object, LV_OBJ_FLAG_SCROLLABLE);
    return object;
}

static lv_obj_t *make_ring(lv_obj_t *parent, uint32_t color, int width)
{
    lv_obj_t *ring = make_rect(parent, 120, 151, 1, 1, color);
    lv_obj_set_style_bg_opa(ring, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(ring, width, 0);
    lv_obj_set_style_border_color(ring, lv_color_hex(color), 0);
    lv_obj_set_style_radius(ring, LV_RADIUS_CIRCLE, 0);
    return ring;
}

static const lv_image_dsc_t *background_for(ab_state_t state)
{
    switch (state) {
        case AB_STATE_LISTENING: return &U.backgrounds[1];
        case AB_STATE_PAGE_TURN: return &U.backgrounds[2];
        case AB_STATE_ANSWER: return &U.backgrounds[3];
        case AB_STATE_TOO_SHORT: return &U.backgrounds[4];
        case AB_STATE_MIC_ERROR: return &U.backgrounds[5];
        case AB_STATE_IDLE:
        default: return &U.backgrounds[0];
    }
}

static bool load_descriptor(
    ab_resource_type_t type,
    uint16_t id,
    lv_image_dsc_t *descriptor)
{
    ab_resource_view_t view;
    if (!ab_assets_get(type, id, &view)) return false;
    memset(descriptor, 0, sizeof(*descriptor));
    descriptor->header.magic = LV_IMAGE_HEADER_MAGIC;
    descriptor->header.cf = view.pixel_format == AB_PIXEL_RGB565
        ? LV_COLOR_FORMAT_RGB565 : LV_COLOR_FORMAT_I4;
    descriptor->header.w = view.width;
    descriptor->header.h = view.height;
    descriptor->header.stride = view.stride;
    descriptor->data_size = view.data_size;
    descriptor->data = view.data;
    return true;
}

static bool load_descriptors(void)
{
    if (!ab_assets_ready()) return false;
    for (uint16_t index = 0; index < AB_BACKGROUND_COUNT; ++index) {
        if (!load_descriptor(AB_RESOURCE_BACKGROUND, index, &U.backgrounds[index])) return false;
    }
    for (uint16_t index = 0; index < AB_ANSWER_IMAGE_COUNT; ++index) {
        if (!load_descriptor(AB_RESOURCE_ANSWER, index, &U.answers[index])) return false;
    }
    return true;
}

static void hide(lv_obj_t *object, bool hidden)
{
    if (hidden) lv_obj_add_flag(object, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_remove_flag(object, LV_OBJ_FLAG_HIDDEN);
}

static void set_width(void *object, int32_t width)
{
    lv_obj_set_width((lv_obj_t *)object, width);
}

static void set_x(void *object, int32_t x)
{
    lv_obj_set_x((lv_obj_t *)object, x);
}

static void start_page_turn(void)
{
    lv_obj_set_width(U.page_left, 8);
    lv_obj_set_width(U.page_right, 8);
    lv_obj_set_x(U.page_left, 112);
    lv_obj_set_x(U.page_right, 120);
    lv_obj_set_x(U.page_sweep, 118);
    lv_anim_t animation;
    lv_anim_init(&animation);
    lv_anim_set_var(&animation, U.page_left);
    lv_anim_set_exec_cb(&animation, set_width);
    lv_anim_set_values(&animation, 8, 92);
    lv_anim_set_duration(&animation, 720);
    lv_anim_set_path_cb(&animation, lv_anim_path_ease_out);
    lv_anim_start(&animation);
    lv_anim_set_var(&animation, U.page_left);
    lv_anim_set_exec_cb(&animation, set_x);
    lv_anim_set_values(&animation, 112, 28);
    lv_anim_start(&animation);
    lv_anim_set_var(&animation, U.page_right);
    lv_anim_set_exec_cb(&animation, set_width);
    lv_anim_set_values(&animation, 8, 92);
    lv_anim_start(&animation);
    lv_anim_set_var(&animation, U.page_sweep);
    lv_anim_set_exec_cb(&animation, set_x);
    lv_anim_set_values(&animation, 118, 204);
    lv_anim_set_duration(&animation, 820);
    lv_anim_start(&animation);
}

bool ab_ui_init(void)
{
    const ab_ui_rect_t answer_frame = ab_ui_answer_frame();
    lv_obj_t *screen = lv_screen_active();
    lv_obj_remove_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(screen, lv_color_hex(0x08072A), 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(screen, 0, 0);

    U.assets_ready = load_descriptors();
    if (!U.assets_ready) {
        lv_obj_t *label = lv_label_create(screen);
        lv_label_set_text(label, "ASSET ERROR");
        lv_obj_set_style_text_color(label, lv_color_hex(0xFFE8A6), 0);
        lv_obj_set_style_text_font(label, &lv_font_montserrat_28, 0);
        lv_obj_center(label);
        return false;
    }

    U.background = lv_image_create(screen);
    lv_obj_set_pos(U.background, 0, 0);
    lv_image_set_src(U.background, &U.backgrounds[0]);

    U.answer = lv_image_create(screen);
    lv_obj_set_pos(U.answer, answer_frame.x, answer_frame.y);
    lv_image_set_src(U.answer, &U.answers[0]);
    lv_obj_add_flag(U.answer, LV_OBJ_FLAG_HIDDEN);

    U.mic_halo_outer = make_ring(screen, 0xA88BFF, 3);
    U.mic_halo_inner = make_ring(screen, 0xF5C968, 2);
    U.mic_core = make_rect(screen, 106, 120, 28, 34, 0x6B4ED6);
    lv_obj_set_style_radius(U.mic_core, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_width(U.mic_core, 3, 0);
    lv_obj_set_style_border_color(U.mic_core, lv_color_hex(0xFFE8A6), 0);

    U.page_left = make_rect(screen, 112, 104, 8, 116, 0xFFF1C8);
    U.page_right = make_rect(screen, 120, 104, 8, 116, 0xFFF7DF);
    U.page_sweep = make_rect(screen, 118, 99, 2, 126, 0xFFF4B5);
    lv_obj_set_style_border_width(U.page_left, 1, 0);
    lv_obj_set_style_border_color(U.page_left, lv_color_hex(0xF5C968), 0);
    lv_obj_set_style_border_width(U.page_right, 1, 0);
    lv_obj_set_style_border_color(U.page_right, lv_color_hex(0xF5C968), 0);
    U.revision = 0;
    return true;
}

static void update_microphone(uint16_t units, uint64_t now_ms)
{
    const uint16_t phase = (uint16_t)(now_ms % 1200u);
    const uint16_t breath = phase < 600u ? phase / 15u : (1200u - phase) / 15u;
    if (units < breath) units = breath;
    const ab_ui_mic_effect_t effect = ab_ui_mic_effect(units);
    const int outer = effect.halo_diameter;
    const int inner = 58 + (outer - 58) * 2 / 3;
    lv_obj_set_pos(U.mic_halo_outer, 120 - outer / 2, 151 - outer / 2);
    lv_obj_set_size(U.mic_halo_outer, outer, outer);
    lv_obj_set_style_border_opa(U.mic_halo_outer, effect.halo_opacity, 0);
    lv_obj_set_pos(U.mic_halo_inner, 120 - inner / 2, 151 - inner / 2);
    lv_obj_set_size(U.mic_halo_inner, inner, inner);
    lv_obj_set_style_border_opa(
        U.mic_halo_inner, (lv_opa_t)(100 + effect.halo_opacity / 2), 0);
    lv_obj_set_size(U.mic_core, 28, effect.core_height);
    lv_obj_set_pos(U.mic_core, 106, 137 - effect.core_height / 2);
    lv_obj_set_style_bg_opa(
        U.mic_core, (lv_opa_t)(130 + effect.halo_opacity / 2), 0);
}

void ab_ui_render(
    ab_session_view_t session,
    uint16_t meter_units,
    uint64_t now_ms)
{
    if (!U.assets_ready) return;
    const bool state_changed = session.revision != U.revision;
    if (state_changed) {
        U.revision = session.revision;
        lv_image_set_src(U.background, background_for(session.state));
        if (session.state == AB_STATE_PAGE_TURN) start_page_turn();
    }
    hide(U.answer, true);
    hide(U.mic_halo_outer, session.state != AB_STATE_LISTENING);
    hide(U.mic_halo_inner, session.state != AB_STATE_LISTENING);
    hide(U.mic_core, session.state != AB_STATE_LISTENING);
    hide(U.page_left, session.state != AB_STATE_PAGE_TURN);
    hide(U.page_right, session.state != AB_STATE_PAGE_TURN);
    hide(U.page_sweep, session.state != AB_STATE_PAGE_TURN);

    switch (session.state) {
        case AB_STATE_LISTENING: {
            update_microphone(meter_units, now_ms);
            break;
        }
        case AB_STATE_ANSWER:
            if (session.answer_index < AB_ANSWER_IMAGE_COUNT) {
                lv_image_set_src(U.answer, &U.answers[session.answer_index]);
                hide(U.answer, false);
            }
            break;
        default:
            break;
    }
}
