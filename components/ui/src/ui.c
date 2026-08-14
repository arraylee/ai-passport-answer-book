#include "answer_book/ui.h"

#include "answer_book/ui_assets.h"
#include "answer_book/ui_layout.h"
#include "lvgl.h"

#include <stddef.h>

LV_FONT_DECLARE(lv_font_cn_16);

typedef struct {
    lv_obj_t *background;
    lv_obj_t *title;
    lv_obj_t *status;
    lv_obj_t *prompt;
    lv_obj_t *answer;
    lv_obj_t *error;
    lv_obj_t *mic_halo_outer;
    lv_obj_t *mic_halo_inner;
    lv_obj_t *mic_core;
    lv_obj_t *page_left;
    lv_obj_t *page_right;
    lv_obj_t *page_sweep;
    uint32_t revision;
    ab_state_t state;
} ui_state_t;

static ui_state_t U;

static lv_obj_t *make_label(lv_obj_t *parent, ab_ui_rect_t rect)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_obj_set_pos(label, rect.x, rect.y);
    lv_obj_set_size(label, rect.w, rect.h);
    lv_obj_set_style_text_font(label, &lv_font_cn_16, 0);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_color(label, lv_color_hex(0xFFF0B0), 0);
    lv_obj_set_style_bg_opa(label, LV_OPA_TRANSP, 0);
    return label;
}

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
        case AB_STATE_LISTENING: return &ab_asset_listening;
        case AB_STATE_PAGE_TURN: return &ab_asset_page_turn;
        case AB_STATE_ANSWER: return &ab_asset_answer;
        case AB_STATE_TOO_SHORT: return &ab_asset_too_short;
        case AB_STATE_MIC_ERROR: return &ab_asset_mic_error;
        case AB_STATE_IDLE:
        default: return &ab_asset_idle;
    }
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
    const ab_ui_layout_t layout = ab_ui_layout();
    lv_obj_t *screen = lv_screen_active();
    lv_obj_remove_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(screen, lv_color_hex(0x08072A), 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(screen, 0, 0);

    U.background = lv_image_create(screen);
    lv_obj_set_pos(U.background, 0, 0);
    lv_image_set_src(U.background, &ab_asset_idle);

    U.mic_halo_outer = make_ring(screen, 0xA88BFF, 3);
    U.mic_halo_inner = make_ring(screen, 0xF5C968, 2);
    U.mic_core = make_rect(screen, 106, 120, 28, 34, 0x6B4ED6);
    lv_obj_set_style_radius(U.mic_core, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_width(U.mic_core, 3, 0);
    lv_obj_set_style_border_color(U.mic_core, lv_color_hex(0xFFE8A6), 0);

    U.title = make_label(screen, layout.title);
    U.status = make_label(screen, (ab_ui_rect_t){20, 228, 200, 28});
    U.prompt = make_label(screen, layout.prompt);
    U.answer = make_label(screen, layout.answer);
    U.error = make_label(screen, layout.error);
    lv_obj_set_style_text_color(U.answer, lv_color_hex(0x352252), 0);
    lv_obj_set_style_text_color(U.error, lv_color_hex(0xFFF0B0), 0);

    U.page_left = make_rect(screen, 112, 104, 8, 116, 0xFFF1C8);
    U.page_right = make_rect(screen, 120, 104, 8, 116, 0xFFF7DF);
    U.page_sweep = make_rect(screen, 118, 99, 2, 126, 0xFFF4B5);
    lv_obj_set_style_border_width(U.page_left, 1, 0);
    lv_obj_set_style_border_color(U.page_left, lv_color_hex(0xF5C968), 0);
    lv_obj_set_style_border_width(U.page_right, 1, 0);
    lv_obj_set_style_border_color(U.page_right, lv_color_hex(0xF5C968), 0);
    U.revision = 0;
    U.state = AB_STATE_IDLE;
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
    const char *answer,
    uint64_t now_ms)
{
    const bool state_changed = session.revision != U.revision;
    if (state_changed) {
        U.revision = session.revision;
        U.state = session.state;
        lv_image_set_src(U.background, background_for(session.state));
        if (session.state == AB_STATE_PAGE_TURN) start_page_turn();
    }
    lv_label_set_text(U.prompt, ab_ui_prompt_for_state(session.state));
    hide(U.title, false);
    hide(U.status, true);
    hide(U.prompt, false);
    hide(U.answer, true);
    hide(U.error, true);
    hide(U.mic_halo_outer, session.state != AB_STATE_LISTENING);
    hide(U.mic_halo_inner, session.state != AB_STATE_LISTENING);
    hide(U.mic_core, session.state != AB_STATE_LISTENING);
    hide(U.page_left, session.state != AB_STATE_PAGE_TURN);
    hide(U.page_right, session.state != AB_STATE_PAGE_TURN);
    hide(U.page_sweep, session.state != AB_STATE_PAGE_TURN);

    switch (session.state) {
        case AB_STATE_IDLE:
            lv_label_set_text(U.title, "答案之书");
            break;
        case AB_STATE_LISTENING: {
            lv_label_set_text(U.title, "说出你的问题");
            lv_label_set_text(U.status, "正在感应你的声音");
            hide(U.status, false);
            update_microphone(meter_units, now_ms);
            break;
        }
        case AB_STATE_PAGE_TURN:
            lv_label_set_text(U.title, "答案正在显现");
            break;
        case AB_STATE_ANSWER:
            lv_label_set_text(U.title, "答案是");
            lv_label_set_text(U.answer, answer == NULL ? "" : answer);
            hide(U.answer, false);
            break;
        case AB_STATE_TOO_SHORT:
            lv_label_set_text(U.title, "再试一次");
            lv_label_set_text(U.error, "你的问题太短了");
            hide(U.error, false);
            break;
        case AB_STATE_MIC_ERROR:
            lv_label_set_text(U.title, "暂时无法聆听");
            lv_label_set_text(U.error, "麦克风没有准备好");
            hide(U.error, false);
            break;
        default:
            break;
    }
}
