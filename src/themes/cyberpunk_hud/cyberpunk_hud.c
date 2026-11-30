/*
 * Cyberpunk HUD — a Clean Futuristic Sci-Fi Glassmorphism theme for AnimaBoot.
 *
 * Deep obsidian-navy (#0a0f18) with soft dual-zone atmospheric glow, 1px
 * precision HUD lines, frosted-glass header/telemetry/hint capsules, and a
 * horizontal carousel of frosted-glass OS cards with precision reticle rings
 * and subtle corner lock-on brackets.
 */

#include "animaboot/theme_kit.h"

#include "lib/math.h"
#include "lib/str.h"

#define CHUD_BG_TOP 0x0a0f18
#define CHUD_BG_BOT 0x0c1422
#define CHUD_ORANGE 0xff7b00
#define CHUD_CYAN 0x00f0ff
#define CHUD_PALE 0xe4f0fc
#define CHUD_MUTED 0x87a5c3
#define CHUD_GLASS 0x16243a
#define CHUD_NAMES 3

typedef struct {
    Face header;
    Face sub;
    Face names[CHUD_NAMES];
    Face hint;
    Face clock;
    Face kernels;
    Face splash;
    Image backdrop;
    Image frosted;
    Image plain;
    Image glow;
} CyberpunkHudTheme;

static CyberpunkHudTheme chud;

static UINT32 accent_of(const Entry *entry)
{
    if (!str_is_empty(entry->key)) {
        if (str_equal(entry->key, "ubuntu")) {
            return CHUD_ORANGE;
        }
        if (str_equal(entry->key, "windows")) {
            return CHUD_CYAN;
        }
    }

    return entry->accent ? entry->accent : CHUD_CYAN;
}

static void precision_corners(Image *img, float x, float y, float w, float h, float arm,
                              float th, UINT32 color, int alpha)
{
    float x1 = x + w;
    float y1 = y + h;

    draw_line(img, x, y, x + arm, y, th, color, alpha);
    draw_line(img, x, y, x, y + arm, th, color, alpha);
    draw_line(img, x1 - arm, y, x1, y, th, color, alpha);
    draw_line(img, x1, y, x1, y + arm, th, color, alpha);
    draw_line(img, x, y1 - arm, x, y1, th, color, alpha);
    draw_line(img, x, y1, x + arm, y1, th, color, alpha);
    draw_line(img, x1 - arm, y1, x1, y1, th, color, alpha);
    draw_line(img, x1, y1 - arm, x1, y1, th, color, alpha);
}

static void frosted_capsule(Image *screen, float x, float y, float w, float h, float radius,
                            UINT32 border_color, int alpha)
{
    draw_backdrop(screen, &chud.frosted, x, y, w, h, radius, alpha);
    draw_round_rect(screen, x, y, w, h, radius, 0, CHUD_GLASS, alpha * 90 / 256);
    draw_round_rect(screen, x, y, w, h, radius, 1.0f, border_color, alpha * 110 / 256);
    draw_line(screen, x + radius, y + 1.0f, x + w - radius, y + 1.0f, 1.0f, COLOR_WHITE,
              alpha * 48 / 256);
}

static void paint_backdrop_chrome(Image *bd, const Image *screen)
{
    float step = kit_s(screen, 80);
    float m = kit_s(screen, 16);
    float arm = kit_s(screen, 26);
    float w = (float)screen->width;
    float h = (float)screen->height;
    float mid_y = h * 0.50f;
    int i;

    for (i = 0; i < bd->width; i += (int)step) {
        draw_rect(bd, i, 0, 1, bd->height, CHUD_MUTED, 10);
    }
    for (i = 0; i < bd->height; i += (int)step) {
        draw_rect(bd, 0, i, bd->width, 1, CHUD_MUTED, 10);
    }

    /* Outer 1px precision frame and subtle side axis reticles */
    draw_frame(bd, (int)m, (int)m, (int)(w - 2 * m), (int)(h - 2 * m), 1, CHUD_CYAN, 42);
    precision_corners(bd, m, m, w - 2 * m, h - 2 * m, arm, 1.5f, CHUD_CYAN, 150);

    draw_line(bd, kit_x(screen, 28), mid_y, kit_x(screen, 108), mid_y, 1.0f, CHUD_ORANGE, 95);
    draw_rect(bd, (int)kit_x(screen, 106), (int)(mid_y - 2), 4, 4, CHUD_ORANGE, 200);

    draw_line(bd, w - kit_x(screen, 108), mid_y, w - kit_x(screen, 28), mid_y, 1.0f, CHUD_CYAN, 95);
    draw_rect(bd, (int)(w - kit_x(screen, 110)), (int)(mid_y - 2), 4, 4, CHUD_CYAN, 200);
}

static void paint_header(Image *bd, const Image *screen)
{
    float hx = kit_x(screen, 30);
    float hy = kit_y(screen, 24);
    float hw = kit_x(screen, 950);
    float hh = kit_s(screen, 48);
    float tw = text_width(&chud.header, "SYSTEM BOOT MANAGER");

    frosted_capsule(bd, hx, hy, hw, hh, kit_s(screen, 10), CHUD_CYAN, 230);
    draw_text(bd, &chud.header, hx + kit_x(screen, 18),
              (int)(hy + (hh + chud.header.ascent) * 0.5f - kit_s(screen, 2)),
              "SYSTEM BOOT MANAGER", CHUD_PALE, 245);
    draw_text(bd, &chud.header, hx + kit_x(screen, 28) + tw,
              (int)(hy + (hh + chud.header.ascent) * 0.5f - kit_s(screen, 2)),
              "// CYBERNETIC HUD", CHUD_CYAN, 225);

    /* Status badge below header */
    frosted_capsule(bd, hx, hy + hh + kit_s(screen, 10), kit_x(screen, 220), kit_s(screen, 26),
                    kit_s(screen, 6), CHUD_ORANGE, 220);
    draw_text(bd, &chud.sub, hx + kit_x(screen, 14),
              (int)(hy + hh + kit_s(screen, 15) + chud.sub.ascent),
              "SYS.STATUS : NOMINAL", CHUD_ORANGE, 230);
}

static void build_backdrop(const Image *screen)
{
    Image *bd = &chud.backdrop;

    if (!kit_backdrop(bd, screen, CHUD_BG_TOP, CHUD_BG_BOT)) {
        return;
    }

    kit_glow(bd, &chud.glow, kit_x(screen, 360), kit_y(screen, 420), kit_s(screen, 720),
             kit_s(screen, 680), CHUD_ORANGE, 42);
    kit_glow(bd, &chud.glow, kit_x(screen, 920), kit_y(screen, 420), kit_s(screen, 720),
             kit_s(screen, 680), CHUD_CYAN, 42);
    kit_glow(bd, &chud.glow, screen->width / 2.0f, screen->height * 0.5f, kit_s(screen, 780),
             kit_s(screen, 620), 0x1e4c92, 30);

    if (image_alloc(&chud.frosted, screen->width, screen->height)) {
        image_copy(&chud.frosted, bd);
        image_blur(&chud.frosted, (int)kit_s(screen, 18));
    }

    paint_backdrop_chrome(bd, screen);

    if (image_alloc(&chud.plain, screen->width, screen->height)) {
        image_copy(&chud.plain, bd);
    }

    paint_header(bd, screen);
}

static void chud_load(const ThemeContext *context)
{
    const Image *screen = context->screen;

    face_init(&chud.header, context->font_mono, kit_s(screen, 21));
    face_init(&chud.sub, context->font_mono, kit_s(screen, 12));
    face_init(&chud.names[0], context->font_mono, kit_s(screen, 22));
    face_init(&chud.names[1], context->font_mono, kit_s(screen, 18));
    face_init(&chud.names[2], context->font_mono, kit_s(screen, 15));
    face_init(&chud.hint, context->font_mono, kit_s(screen, 14));
    face_init(&chud.clock, context->font_mono, kit_s(screen, 20));
    face_init(&chud.kernels, context->font_mono, kit_s(screen, 16));
    face_init(&chud.splash, context->font_bold, kit_s(screen, 42));

    kit_glow_sprite(&chud.glow);
    build_backdrop(screen);
}

static void mini_sparkline(Image *screen, float x, float y, float w, float h, UINT32 color,
                           int alpha, float now, int bars)
{
    int n = 18;
    float step = w / n;
    int k;

    for (k = 0; k < n; k++) {
        float a = (float)k * 0.6f + now / 180.0f;
        float v = 0.25f + 0.70f * (0.5f + 0.5f * (float)math_sin(a) * (0.65f + 0.35f * (float)math_sin(a * 0.4f)));

        if (bars) {
            float bx = x + k * step;

            draw_line(screen, bx, y + h, bx, y + h - v * h, 2.0f, color, alpha);
        } else if (k < n - 1) {
            float a2 = (float)(k + 1) * 0.6f + now / 180.0f;
            float v2 = 0.25f + 0.70f * (0.5f + 0.5f * (float)math_sin(a2) * (0.65f + 0.35f * (float)math_sin(a2 * 0.4f)));

            draw_line(screen, x + k * step, y + h - v * h, x + (k + 1) * step, y + h - v2 * h,
                      1.5f, color, alpha);
        }
    }
}

static void draw_card(const ThemeContext *context, const ThemeFrame *frame, int i, float spacing,
                      int base_alpha)
{
    Image *screen = context->screen;
    const Entry *entry = &context->entries[i];
    float cx = screen->width / 2.0f;
    float mid = screen->height * 0.50f;
    float weight = clampf(1.0f - absf((float)i - frame->position), 0.0f, 1.0f);
    float scale = 0.84f + 0.16f * weight;
    float pw = kit_s(screen, 336) * scale;
    float ph = kit_s(screen, 360) * scale;
    float px = cx + ((float)i - frame->position) * spacing - pw / 2.0f;
    float py = mid - ph / 2.0f;
    float lcx = px + pw / 2.0f;
    float lcy = py + ph * 0.52f;
    float r_outer = kit_s(screen, 86) * scale;
    float r_inner = kit_s(screen, 72) * scale;
    float tick = kit_s(screen, 10) * scale;
    int lsize = (int)(kit_s(screen, 106) * scale);
    UINT32 accent = accent_of(entry);
    int a = (int)(base_alpha * (0.34f + 0.66f * weight));
    float breath = 0.5f + 0.5f * (float)math_sin((double)frame->now / 700.0);
    char label[80];
    char foot[80];
    Face *name_face;

    if (px + pw < 0 || px > screen->width) {
        return;
    }

    if (weight > 0.05f) {
        kit_glow(screen, &chud.glow, lcx, lcy, pw * 1.15f, ph * 1.10f, accent,
                 (int)(a * weight * (0.18f + 0.08f * breath)));
    }

    /* Frosted-glass card surface + 1px precision border + top specular edge */
    frosted_capsule(screen, px, py, pw, ph, kit_s(screen, 16) * scale, accent, a);

    /* Thin precision header and footer rules */
    draw_line(screen, px + kit_s(screen, 28) * scale, py + kit_s(screen, 54) * scale,
              px + pw - kit_s(screen, 28) * scale, py + kit_s(screen, 54) * scale, 1.0f,
              COLOR_WHITE, a * 38 / 256);
    draw_line(screen, px + kit_s(screen, 40) * scale, py + ph - kit_s(screen, 48) * scale,
              px + pw - kit_s(screen, 40) * scale, py + ph - kit_s(screen, 48) * scale, 1.0f,
              accent, a * 72 / 256);

    /* Card title */
    str_to_upper(label, entry->title, sizeof(label));
    str_append(label, entry_is_system(entry) ? " // OS" : " // SYS", sizeof(label));
    name_face = kit_fit(chud.names, CHUD_NAMES, label, pw - kit_s(screen, 40));
    kit_text_center(screen, name_face, lcx, (int)(py + kit_s(screen, 22) * scale + name_face->ascent),
                    label, CHUD_PALE, a);

    /* Precision reticle rings + 4 hairline crosshair ticks */
    draw_ring(screen, lcx, lcy, r_outer, 1.0f, accent, a * 95 / 256);
    draw_ring(screen, lcx, lcy, r_inner, 1.0f, COLOR_WHITE, a * 40 / 256);
    draw_line(screen, lcx - r_outer - tick, lcy, lcx - r_outer + 3.0f, lcy, 1.0f, CHUD_PALE, a * 180 / 256);
    draw_line(screen, lcx + r_outer - 3.0f, lcy, lcx + r_outer + tick, lcy, 1.0f, CHUD_PALE, a * 180 / 256);
    draw_line(screen, lcx, lcy - r_outer - tick, lcx, lcy - r_outer + 3.0f, 1.0f, CHUD_PALE, a * 180 / 256);
    draw_line(screen, lcx, lcy + r_outer - 3.0f, lcx, lcy + r_outer + tick, 1.0f, CHUD_PALE, a * 180 / 256);

    /* Soft logo aura + crisp tinted OS silhouette */
    kit_glow(screen, &chud.glow, lcx, lcy, lsize * 1.65f, lsize * 1.65f, accent,
             (int)(a * (0.20f + 0.16f * weight)));
    kit_logo(screen, entry, &chud.names[0], lcx - lsize / 2.0f, lcy - lsize / 2.0f, (float)lsize,
             accent, a);
    kit_logo(screen, entry, &chud.names[0], lcx - lsize / 2.0f, lcy - lsize / 2.0f, (float)lsize,
             CHUD_PALE, a * 95 / 256);

    /* Footer node readout */
    if (entry_is_system(entry)) {
        const char *kernel = entry_launch_detail(entry, frame->launch_kernel);

        str_copy(foot, kernel[0] ? kernel : "NODE // ACTIVE", sizeof(foot));
    } else {
        str_copy(foot, "FUNC // READY", sizeof(foot));
    }
    kit_text_center(screen, &chud.sub, lcx,
                    (int)(py + ph - kit_s(screen, 32) * scale + chud.sub.ascent),
                    foot, accent, a * 210 / 256);

    /* Active selection lock-on frame (thin 1.5px precision perimeter + corner ticks) */
    if (weight > 0.6f) {
        float pad = kit_s(screen, 10) * scale;
        int sel_a = (int)(a * (weight - 0.6f) / 0.4f);

        draw_round_rect(screen, px - pad, py - pad, pw + 2 * pad, ph + 2 * pad,
                        kit_s(screen, 18) * scale, 1.0f, CHUD_CYAN, sel_a * 115 / 256);
        precision_corners(screen, px - pad, py - pad, pw + 2 * pad, ph + 2 * pad,
                          kit_s(screen, 22) * scale, 2.0f, CHUD_PALE, sel_a);
        draw_line(screen, lcx - kit_s(screen, 16), py - pad, lcx + kit_s(screen, 16), py - pad,
                  2.0f, CHUD_ORANGE, sel_a);
        draw_line(screen, lcx - kit_s(screen, 16), py + ph + pad, lcx + kit_s(screen, 16),
                  py + ph + pad, 2.0f, CHUD_ORANGE, sel_a);
    }
}

static void chud_render(const ThemeContext *context, const ThemeFrame *frame)
{
    Image *screen = context->screen;
    KitFade fade = kit_fade(frame);
    UiHintStyle hints = {&chud.hint, CHUD_CYAN, 0};
    float spacing = kit_s(screen, 390);
    float hint_w = kit_s(screen, 560);
    float hint_h = kit_s(screen, 34);
    float hint_x = (screen->width - hint_w) / 2.0f;
    float hint_y = screen->height - kit_s(screen, 56);
    float tel_w = kit_x(screen, 240);
    float tel_h = kit_s(screen, 68);
    float tel_x = screen->width - kit_x(screen, 30) - tel_w;
    float tel_y = kit_y(screen, 24);
    char clock_buf[24];
    int i;

    kit_draw_backdrop(screen, &chud.backdrop);

    for (i = 0; i < context->entry_count; i++) {
        draw_card(context, frame, i, spacing, fade.alpha);
    }

    if (frame->list > 0.0f) {
        const Entry *entry = &context->entries[frame->selected];

        kit_kernel_list(screen, entry, frame, &chud.sub, &chud.kernels,
                        screen->width / 2.0f - kit_s(screen, 230), screen->height * 0.42f,
                        kit_s(screen, 460), CHUD_PALE, accent_of(entry),
                        (int)(fade.alpha * frame->list));
    }

    /* Top-right frosted telemetry capsule with live clock */
    frosted_capsule(screen, tel_x, tel_y, tel_w, tel_h, kit_s(screen, 10), CHUD_CYAN, fade.alpha);
    str_copy(clock_buf, frame->clock_time, sizeof(clock_buf));
    str_append(clock_buf, " ", sizeof(clock_buf));
    str_append(clock_buf, frame->clock_period, sizeof(clock_buf));
    draw_text(screen, &chud.sub, tel_x + kit_x(screen, 14),
              (int)(tel_y + kit_s(screen, 11) + chud.sub.ascent),
              "UEFI-x64 // TELEMETRY", CHUD_CYAN, fade.alpha * 220 / 256);
    draw_text(screen, &chud.clock, tel_x + kit_x(screen, 14),
              (int)(tel_y + kit_s(screen, 32) + chud.clock.ascent),
              clock_buf, CHUD_PALE, fade.alpha);

    /* Bottom-left & bottom-right minimal frosted telemetry capsules */
    {
        float bw = kit_x(screen, 220);
        float bh = kit_s(screen, 56);
        float by = screen->height - kit_s(screen, 78);
        float lx = kit_x(screen, 30);
        float rx = screen->width - kit_x(screen, 30) - bw;

        frosted_capsule(screen, lx, by, bw, bh, kit_s(screen, 8), CHUD_ORANGE, fade.alpha);
        draw_text(screen, &chud.sub, lx + kit_x(screen, 12),
                  (int)(by + kit_s(screen, 8) + chud.sub.ascent), "KERNEL_SIGNAL", CHUD_ORANGE,
                  fade.alpha * 220 / 256);
        mini_sparkline(screen, lx + kit_x(screen, 12), by + kit_s(screen, 26),
                       bw - kit_x(screen, 24), kit_s(screen, 20), CHUD_ORANGE, fade.alpha * 210 / 256,
                       frame->now, 0);

        frosted_capsule(screen, rx, by, bw, bh, kit_s(screen, 8), CHUD_CYAN, fade.alpha);
        draw_text(screen, &chud.sub, rx + kit_x(screen, 12),
                  (int)(by + kit_s(screen, 8) + chud.sub.ascent), "IO_BANDWIDTH", CHUD_CYAN,
                  fade.alpha * 220 / 256);
        mini_sparkline(screen, rx + kit_x(screen, 12), by + kit_s(screen, 26),
                       bw - kit_x(screen, 24), kit_s(screen, 20), CHUD_CYAN, fade.alpha * 210 / 256,
                       frame->now, 1);
    }

    /* Bottom center frosted key-hint capsule */
    frosted_capsule(screen, hint_x, hint_y, hint_w, hint_h, kit_s(screen, 10), CHUD_CYAN, fade.alpha);
    kit_hints_center(screen, &hints, (int)(hint_y + (hint_h + chud.hint.ascent) * 0.5f - kit_s(screen, 2)),
                     &context->entries[frame->selected], frame, 0, fade.alpha * 220 / 256);

    kit_splash(context, frame, &chud.splash, &chud.sub, &chud.plain, CHUD_PALE, CHUD_CYAN);
    kit_intro_blackout(screen, frame);
}

static const EditColors chud_edit = {0x0e1624, 0x080d16, CHUD_CYAN, CHUD_PALE, 0x7c96b2,
                                     EDIT_FRAME_BRACKETS};

const Theme cyberpunk_hud_theme = {
    .name = "cyberpunk-hud",
    .list_rows = KIT_LIST_ROWS,
    .vertical_navigation = 0,
    .down_opens_list = 1,
    .edit = &chud_edit,
    .load = chud_load,
    .render = chud_render};
