/*
 * Cyber — a cyberpunk / ROG-flavoured theme for AnimaBoot.
 *
 * Near-black with a synthwave perspective grid and scanlines, the selected OS
 * locked inside a double hexagon frame with rotating neon arcs, its name
 * rendered with a hard chromatic glitch. ROG red drives the neon core; cyan is
 * the HUD chrome; magenta flags the hazard strip.
 */

#include "animaboot/theme_kit.h"

#include "lib/math.h"
#include "lib/str.h"

#define CY_ROG 0xff1a3c     /* primary neon */
#define CY_CYAN 0x00e5ff    /* HUD chrome */
#define CY_MAGENTA 0xff2d95 /* hazard / secondary */
#define CY_PALE 0xeaf4ff
#define CY_GRID 48.0f
#define CY_NAMES 3

typedef struct {
    Face readout;
    Face title;
    Face list;
    Face names[CY_NAMES];
    Face hint;
    Face clock;
    Face kernels;
    Face splash;
    Image backdrop;
    Image plain;
    Image glow;
} CyberTheme;

static CyberTheme cyber;

static float core_x(const Image *screen)
{
    return screen->width / 2.0f;
}

static float core_y(const Image *screen)
{
    return screen->height * 0.44f;
}

static void hexagon(Image *img, float cx, float cy, float r, float rot, float thickness,
                    UINT32 color, int alpha)
{
    Point p[6];
    int i;

    for (i = 0; i < 6; i++) {
        double a = (MATH_PI / 180.0) * (60.0 * i - 90.0 + rot);

        p[i].x = cx + r * (float)math_cos(a);
        p[i].y = cy + r * (float)math_sin(a);
    }
    for (i = 0; i < 6; i++) {
        draw_line(img, p[i].x, p[i].y, p[(i + 1) % 6].x, p[(i + 1) % 6].y, thickness, color, alpha);
    }
}

/* Short radial ticks at the hexagon vertices. */
static void hex_ticks(Image *img, float cx, float cy, float r, float len, UINT32 color, int alpha)
{
    int i;

    for (i = 0; i < 6; i++) {
        double a = (MATH_PI / 180.0) * (60.0 * i - 90.0);
        float dx = (float)math_cos(a);
        float dy = (float)math_sin(a);

        draw_line(img, cx + dx * r, cy + dy * r, cx + dx * (r + len), cy + dy * (r + len), 2, color,
                  alpha);
    }
}

static void paint_scanlines(Image *bd)
{
    int y;

    for (y = 0; y < bd->height; y += 3) {
        draw_rect(bd, 0, y, bd->width, 1, COLOR_BLACK, 55);
    }
}

/* Faint orthogonal grid above the horizon. */
static void paint_top_grid(Image *bd, const Image *screen, float horizon)
{
    float step = kit_s(screen, CY_GRID);
    float x;
    float y;

    for (x = 0; x < bd->width; x += step) {
        draw_rect(bd, (int)x, 0, 1, (int)horizon, CY_CYAN, 10);
    }
    for (y = 0; y < horizon; y += step) {
        draw_rect(bd, 0, (int)y, bd->width, 1, CY_CYAN, 10);
    }
}

/* Synthwave perspective floor below the horizon. */
static void paint_floor(Image *bd, float horizon)
{
    float w = (float)bd->width;
    float h = (float)bd->height;
    float vx = w / 2.0f;
    float step = (h - horizon) * 0.05f;
    float y = horizon;
    int i;

    for (i = -12; i <= 12; i++) {
        float bx = vx + i * (w * 0.085f);

        draw_line(bd, vx, horizon, bx, h, 1, CY_CYAN, 24);
    }
    while (y < h) {
        draw_line(bd, 0, y, w, y, 1, CY_CYAN, 30);
        step *= 1.34f;
        y += step;
    }
    draw_line(bd, 0, horizon, w, horizon, 2, CY_ROG, 120); /* glowing horizon */
}

static void paint_corner_brackets(Image *bd, const Image *screen)
{
    float m = kit_s(screen, 54);
    float len = kit_s(screen, 50);
    float th = kit_s(screen, 2);
    float w = (float)screen->width;
    float h = (float)screen->height;
    float xs[4] = {m, w - m, m, w - m};
    float ys[4] = {m, m, h - m, h - m};
    float dx[4] = {1, -1, 1, -1};
    float dy[4] = {1, 1, -1, -1};
    int c;

    for (c = 0; c < 4; c++) {
        draw_line(bd, xs[c], ys[c], xs[c] + dx[c] * len, ys[c], th, CY_CYAN, 170);
        draw_line(bd, xs[c], ys[c], xs[c], ys[c] + dy[c] * len, th, CY_CYAN, 170);
        /* diagonal tech accent inside each corner */
        draw_line(bd, xs[c] + dx[c] * kit_s(screen, 12), ys[c] + dy[c] * kit_s(screen, 12),
                  xs[c] + dx[c] * kit_s(screen, 30), ys[c] + dy[c] * kit_s(screen, 30), 1, CY_ROG,
                  150);
    }
}

static void paint_hazard(Image *bd, const Image *screen, float x, float y, float w, float h)
{
    float stripe = kit_s(screen, 14);
    float sx;

    for (sx = x; sx < x + w; sx += stripe * 2) {
        Point tri[4] = {{sx, y + h}, {sx + stripe, y + h}, {sx + stripe + h, y}, {sx + h, y}};

        draw_polygon(bd, tri, 4, CY_MAGENTA, 140);
    }
}

static void build_backdrop(const Image *screen)
{
    Image *bd = &cyber.backdrop;
    float cx = core_x(screen);
    float cy = core_y(screen);
    float horizon = screen->height * 0.76f;

    if (!kit_backdrop(bd, screen, 0x0a0410, 0x1a0618)) {
        return;
    }

    kit_glow(bd, &cyber.glow, cx, cy, kit_s(screen, 1150), kit_s(screen, 1150), 0x3a0812, 130);
    paint_top_grid(bd, screen, horizon);
    paint_floor(bd, horizon);
    paint_scanlines(bd);
    paint_corner_brackets(bd, screen);

    if (image_alloc(&cyber.plain, screen->width, screen->height)) {
        image_copy(&cyber.plain, bd);
    }

    /* Static chrome: faint outer double hexagon + ticks + labels. */
    hexagon(bd, cx, cy, kit_s(screen, 196), 0.0f, kit_s(screen, 1), CY_CYAN, 60);
    hexagon(bd, cx, cy, kit_s(screen, 168), 30.0f, kit_s(screen, 1), CY_CYAN, 45);
    hex_ticks(bd, cx, cy, kit_s(screen, 196), kit_s(screen, 14), CY_CYAN, 90);
    paint_hazard(bd, screen, kit_x(screen, 70), kit_y(screen, 118), kit_s(screen, 250),
                 kit_s(screen, 10));
    draw_text(bd, &cyber.readout, kit_x(screen, 70), (int)(kit_y(screen, 92) + cyber.readout.ascent),
              "// ANIMABOOT // NEON.LINK", CY_CYAN, 160);
}

static void cyber_load(const ThemeContext *context)
{
    const Image *screen = context->screen;

    face_init(&cyber.readout, context->font_mono, kit_s(screen, 16));
    face_init(&cyber.list, context->font_mono, kit_s(screen, 19));
    face_init(&cyber.names[0], context->font_mono, kit_s(screen, 56));
    face_init(&cyber.names[1], context->font_mono, kit_s(screen, 40));
    face_init(&cyber.names[2], context->font_mono, kit_s(screen, 30));
    face_init(&cyber.hint, context->font_mono, kit_s(screen, 15));
    face_init(&cyber.clock, context->font_mono, kit_s(screen, 28));
    face_init(&cyber.kernels, context->font_mono, kit_s(screen, 18));
    face_init(&cyber.splash, context->font_mono, kit_s(screen, 46));
    face_init(&cyber.title, context->font_mono, kit_s(screen, 42));

    kit_glow_sprite(&cyber.glow);
    build_backdrop(screen);
}

/* Hard chromatic-aberration glitch with a horizontal tear. */
static void glitch_name(Image *screen, Face *face, float cx, int baseline, const char *name,
                        float now, int alpha)
{
    float ox = kit_s(screen, 5) + (float)math_sin(now / 38.0) * kit_s(screen, 3);
    float oy = (float)math_sin(now / 23.0) * kit_s(screen, 2);
    int ghost = alpha * 170 / 256;

    kit_text_center(screen, face, cx - ox, (int)(baseline + oy), name, CY_CYAN, ghost);
    kit_text_center(screen, face, cx + ox, (int)(baseline - oy), name, CY_ROG, ghost);
    kit_text_center(screen, face, cx, baseline, name, CY_PALE, alpha);
}

static void draw_targets(const ThemeContext *context, const ThemeFrame *frame, int alpha)
{
    Image *screen = context->screen;
    int i;

    for (i = 0; i < context->entry_count; i++) {
        float weight = kit_weight(frame, i);
        char name[72];

        str_copy(name, "  ", sizeof(name));
        if (weight > 0.5f) {
            str_copy(name, "> ", sizeof(name));
        }
        str_to_upper(name + 2, context->entries[i].title, (int)sizeof(name) - 2);

        kit_text_right(screen, &cyber.list, screen->width - kit_x(screen, 70),
                       (int)(kit_y(screen, 140) + i * kit_s(screen, 44) + cyber.list.ascent), name,
                       weight > 0.5f ? CY_PALE : CY_CYAN, (int)(alpha * (0.4f + 0.6f * weight)));
    }
}

static void readout_line(Image *screen, int row, const char *label, const char *value, int alpha)
{
    char line[96];

    str_copy(line, label, sizeof(line));
    str_append(line, value, sizeof(line));
    draw_text(screen, &cyber.readout, kit_x(screen, 70),
              (int)(kit_y(screen, 150) + row * kit_s(screen, 30) + cyber.readout.ascent), line,
              CY_CYAN, alpha);
}

static void draw_readout(const ThemeContext *context, const ThemeFrame *frame, int index, int alpha)
{
    const Entry *entry = &context->entries[index];
    const char *kernel = entry_launch_detail(entry, frame->launch_kernel);
    char name[64];
    char status[64];

    str_to_upper(name, entry->title, sizeof(name));
    str_copy(status, "MANUAL", sizeof(status));
    if (frame->status[0] != '\0') {
        str_to_upper(status, frame->status, sizeof(status));
    }
    if (kernel[0] == '\0') {
        kernel = "-";
    }

    readout_line(context->screen, 0, "TARGET   ", name, alpha);
    readout_line(context->screen, 1, "KERNEL   ", kernel, alpha);
    readout_line(context->screen, 2, "STATUS   ", frame->launching ? "JACKED-IN" : "ONLINE", alpha);
    readout_line(context->screen, 3, "AUTORUN  ", status, alpha);
}

static void draw_core(const ThemeContext *context, const ThemeFrame *frame, int alpha)
{
    Image *screen = context->screen;
    float visibility;
    int index = kit_nearest(frame, context->entry_count, &visibility);
    const Entry *entry = &context->entries[index];
    float cx = core_x(screen);
    float cy = core_y(screen);
    float spin = frame->now / 1100.0f;
    float pulse = 0.5f + 0.5f * (float)math_sin((double)frame->now / 480.0);
    int shown = (int)(alpha * visibility);
    int content = (int)(shown * (1.0f - frame->list));
    Face *name_face;
    char name[64];

    /* Neon bloom behind the core, kept moderate so the OS logo stays readable. */
    kit_glow(screen, &cyber.glow, cx, cy, kit_s(screen, 440), kit_s(screen, 440), CY_ROG,
             content * (38 + (int)(34 * pulse)) / 256);

    /* Double ROG hexagon: bright inner + rotating outer, both pulsing. */
    hexagon(screen, cx, cy, kit_s(screen, 168), 0.0f, kit_s(screen, 3), CY_ROG,
            (int)(shown * (0.60f + 0.40f * pulse)));
    hexagon(screen, cx, cy, kit_s(screen, 196), spin * 18.0f, kit_s(screen, 2), CY_ROG,
            (int)(shown * (0.30f + 0.30f * pulse)));
    hex_ticks(screen, cx, cy, kit_s(screen, 168), kit_s(screen, 12), CY_ROG, shown);

    /* Rotating neon arcs. */
    draw_arc(screen, cx, cy, kit_s(screen, 150), kit_s(screen, 4), spin + 3.49f, spin + 5.40f,
             CY_ROG, shown);
    draw_arc(screen, cx, cy, kit_s(screen, 150), kit_s(screen, 4), spin + 0.35f, spin + 1.60f,
             CY_CYAN, shown * 180 / 256);

    kit_logo(screen, entry, &cyber.title, cx - kit_s(screen, 72), cy - kit_s(screen, 72),
             kit_s(screen, 144), CY_PALE, content);

    str_to_upper(name, entry->title, sizeof(name));
    name_face = kit_fit(cyber.names, CY_NAMES, name, kit_x(screen, 760));
    /* soft red bloom under the title, then the glitched text */
    kit_glow(screen, &cyber.glow, cx, cy + kit_s(screen, 230), kit_s(screen, 620),
             kit_s(screen, 160), CY_ROG, content * 40 / 256);
    glitch_name(screen, name_face, cx, (int)(cy + kit_s(screen, 230) + cyber.names[0].ascent), name,
                frame->now, shown);

    draw_readout(context, frame, index, alpha);

    kit_kernel_list(screen, entry, frame, &cyber.readout, &cyber.kernels, cx - kit_s(screen, 240),
                    cy - kit_s(screen, 120), kit_s(screen, 480), CY_PALE, CY_ROG, shown);
}

static void cyber_render(const ThemeContext *context, const ThemeFrame *frame)
{
    Image *screen = context->screen;
    KitFade fade = kit_fade(frame);
    UiHintStyle hints = {&cyber.hint, CY_CYAN, 0};
    char clock[24];

    kit_draw_backdrop(screen, &cyber.backdrop);

    draw_targets(context, frame, fade.alpha);
    draw_core(context, frame, fade.alpha);

    kit_hints_center(screen, &hints, (int)(screen->height - kit_s(screen, 46)),
                     &context->entries[frame->selected], frame, 1, fade.alpha * 150 / 256);

    str_copy(clock, frame->clock_time, sizeof(clock));
    str_append(clock, " ", sizeof(clock));
    str_append(clock, frame->clock_period, sizeof(clock));
    kit_text_right(screen, &cyber.clock, screen->width - kit_x(screen, 70),
                   (int)(screen->height - kit_y(screen, 104) + cyber.clock.ascent), clock, CY_CYAN,
                   fade.alpha);

    kit_splash(context, frame, &cyber.splash, &cyber.readout, &cyber.plain, CY_PALE, CY_ROG);
    kit_intro_blackout(screen, frame);
}

static const EditColors cyber_edit = {0x0a0410, 0x05020a, CY_ROG, CY_PALE, 0x8a6a74,
                                      EDIT_FRAME_BRACKETS};

const Theme cyber_theme = {
    .name = "cyber",
    .list_rows = KIT_LIST_ROWS,
    .vertical_navigation = 1,
    .down_opens_list = 0,
    .edit = &cyber_edit,
    .load = cyber_load,
    .render = cyber_render};
