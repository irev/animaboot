/*
 * Console — a "SYSTEM BOOT MANAGER" theme for AnimaBoot.
 *
 * A dense sci-fi boot console: a header with a version string and a status
 * badge, a circuit-trace backdrop, telemetry graphs in the corners, and every
 * OS shown as a big neon panel in a carousel. The focused panel lights up in
 * the OS's own accent colour with a circuit-decorated logo, "<NAME> OS" label,
 * a side readout, a kernel line and live status bars. Works for any number of
 * entries; two of them read as a split screen.
 */

#include "animaboot/theme_kit.h"

#include "lib/math.h"
#include "lib/str.h"

#ifndef ANIMABOOT_VERSION
#define ANIMABOOT_VERSION "dev"
#endif

#define CO_CYAN 0x38d6ff
#define CO_ORANGE 0xff8a2c
#define CO_PALE 0xe8f2ff
#define CO_DIM 0x6f88a6
#define CO_PANEL 0x0b1018
#define CO_NAMES 3

typedef struct {
    Face header;
    Face version;
    Face tag;
    Face names[CO_NAMES];
    Face sub;
    Face hint;
    Face clock;
    Face kernels;
    Face splash;
    Image backdrop;
    Image plain;
    Image glow;
} ConsoleTheme;

static ConsoleTheme con;

static UINT32 accent_of(const Entry *entry)
{
    return entry->accent ? entry->accent : CO_CYAN;
}

static void hexagon(Image *img, float cx, float cy, float r, UINT32 color, int alpha)
{
    Point p[6];
    int i;

    for (i = 0; i < 6; i++) {
        double a = (MATH_PI / 180.0) * (60.0 * i - 90.0);

        p[i].x = cx + r * (float)math_cos(a);
        p[i].y = cy + r * (float)math_sin(a);
    }
    for (i = 0; i < 6; i++) {
        draw_line(img, p[i].x, p[i].y, p[(i + 1) % 6].x, p[(i + 1) % 6].y, 1, color, alpha);
    }
}

static void node(Image *img, float x, float y, UINT32 color, int alpha)
{
    draw_rect(img, (int)(x - 2), (int)(y - 2), 4, 4, color, alpha);
}

/* Circuit traces radiating from a point, with end nodes. */
static void circuit_fan(Image *img, float cx, float cy, float r, float len, UINT32 color, int alpha)
{
    int i;
    float dirs[8][2] = {{1, 0},    {-1, 0},    {0, 1},     {0, -1},
                        {0.7f, 0.7f}, {-0.7f, 0.7f}, {0.7f, -0.7f}, {-0.7f, -0.7f}};

    for (i = 0; i < 8; i++) {
        float x0 = cx + dirs[i][0] * r;
        float y0 = cy + dirs[i][1] * r;
        float x1 = cx + dirs[i][0] * (r + len);
        float y1 = cy + dirs[i][1] * (r + len);

        draw_line(img, x0, y0, x1, y1, 1, color, alpha);
        node(img, x1, y1, color, alpha + 60);
    }
}

static void mini_graph(Image *screen, float x, float y, float w, float h, UINT32 color, int alpha,
                       float now, int bars)
{
    int n = 20;
    float step = w / n;
    int k;

    draw_rect(screen, (int)x, (int)(y + h), (int)w, 1, color, alpha / 3);
    for (k = 0; k < n; k++) {
        float a = (float)k * 0.6f + now / 160.0f;
        float v = 0.5f + 0.5f * (float)math_sin(a) * (0.6f + 0.4f * (float)math_sin(a * 0.37f));

        if (bars) {
            draw_rect(screen, (int)(x + k * step), (int)(y + h - v * h),
                      (int)(step - kit_s(screen, 2)), (int)(v * h), color, alpha);
        } else if (k < n - 1) {
            float a2 = (float)(k + 1) * 0.6f + now / 160.0f;
            float v2 = 0.5f + 0.5f * (float)math_sin(a2) * (0.6f + 0.4f * (float)math_sin(a2 * 0.37f));

            draw_line(screen, x + k * step, y + h - v * h, x + (k + 1) * step, y + h - v2 * h, 2,
                      color, alpha);
        }
    }
}

static void paint_backdrop_chrome(Image *bd, const Image *screen)
{
    int i;
    float step = kit_s(screen, 60);

    /* faint grid */
    for (i = 0; i < bd->width; i += (int)step) {
        draw_rect(bd, i, 0, 1, bd->height, CO_CYAN, 7);
    }
    for (i = 0; i < bd->height; i += (int)step) {
        draw_rect(bd, 0, i, bd->width, 1, CO_CYAN, 7);
    }
    /* a few circuit traces with nodes */
    draw_rect(bd, (int)kit_x(screen, 40), (int)kit_y(screen, 150), (int)kit_x(screen, 180), 1,
              CO_CYAN, 24);
    node(bd, kit_x(screen, 220), kit_y(screen, 150), CO_CYAN, 70);
    draw_rect(bd, (int)kit_x(screen, 1060), (int)kit_y(screen, 170), (int)kit_x(screen, 180), 1,
              CO_CYAN, 24);
    node(bd, kit_x(screen, 1060), kit_y(screen, 170), CO_CYAN, 70);
    /* scanlines */
    for (i = 0; i < bd->height; i += 3) {
        draw_rect(bd, 0, i, bd->width, 1, COLOR_BLACK, 46);
    }
    /* corner brackets */
    {
        float m = kit_s(screen, 34);
        float len = kit_s(screen, 30);
        float w = (float)screen->width;
        float h = (float)screen->height;
        float xs[4] = {m, w - m, m, w - m};
        float ys[4] = {m, m, h - m, h - m};
        float dx[4] = {1, -1, 1, -1};
        float dy[4] = {1, 1, -1, -1};
        int c;

        for (c = 0; c < 4; c++) {
            draw_line(bd, xs[c], ys[c], xs[c] + dx[c] * len, ys[c], 2, CO_CYAN, 150);
            draw_line(bd, xs[c], ys[c], xs[c], ys[c] + dy[c] * len, 2, CO_CYAN, 150);
        }
    }
}

static void paint_header(Image *bd, const Image *screen)
{
    float x = kit_x(screen, 50);
    float y = kit_y(screen, 46);
    float tw = text_width(&con.header, "SYSTEM BOOT MANAGER");

    draw_text(bd, &con.header, x, (int)(y + con.header.ascent), "SYSTEM BOOT MANAGER", CO_PALE, 255);
    draw_text(bd, &con.version, x + tw + kit_s(screen, 14),
              (int)(y + con.header.ascent - con.version.ascent * 0.1f),
              "// CYBERNETIC v" ANIMABOOT_VERSION, CO_ORANGE, 230);
    draw_rect(bd, (int)x, (int)kit_y(screen, 90), (int)kit_x(screen, 1180), 1, CO_CYAN, 70);
    draw_rect(bd, (int)x, (int)kit_y(screen, 93), (int)kit_x(screen, 420), 1, CO_ORANGE, 110);

    /* SYS.STATUS badge */
    draw_frame(bd, (int)x, (int)kit_y(screen, 104), (int)kit_x(screen, 240), (int)kit_s(screen, 26),
               1, CO_ORANGE, 160);
    draw_text(bd, &con.tag, x + kit_s(screen, 10),
              (int)(kit_y(screen, 108) + con.tag.ascent), "! SYS.STATUS: NOMINAL", CO_ORANGE, 220);

    /* top-right telemetry ticks */
    {
        int k;

        for (k = 0; k < 3; k++) {
            draw_rect(bd, (int)kit_x(screen, 1000), (int)(kit_y(screen, 50) + k * kit_s(screen, 10)),
                      (int)kit_x(screen, 150 - k * 30), 2, k == 1 ? CO_ORANGE : CO_CYAN, 120);
        }
    }
}

static void build_backdrop(const Image *screen)
{
    Image *bd = &con.backdrop;

    if (!kit_backdrop(bd, screen, 0x070a12, 0x0c1424)) {
        return;
    }

    kit_glow(bd, &con.glow, screen->width / 2.0f, screen->height * 0.52f, kit_s(screen, 1300),
             kit_s(screen, 950), 0x101f36, 120);
    paint_backdrop_chrome(bd, screen);

    if (image_alloc(&con.plain, screen->width, screen->height)) {
        image_copy(&con.plain, bd);
    }

    paint_header(bd, screen);
}

static void console_load(const ThemeContext *context)
{
    const Image *screen = context->screen;

    face_init(&con.header, context->font_bold, kit_s(screen, 30));
    face_init(&con.version, context->font_bold, kit_s(screen, 24));
    face_init(&con.tag, context->font_mono, kit_s(screen, 14));
    face_init(&con.names[0], context->font_bold, kit_s(screen, 32));
    face_init(&con.names[1], context->font_bold, kit_s(screen, 25));
    face_init(&con.names[2], context->font_bold, kit_s(screen, 20));
    face_init(&con.sub, context->font_mono, kit_s(screen, 13));
    face_init(&con.hint, context->font_mono, kit_s(screen, 15));
    face_init(&con.clock, context->font_mono, kit_s(screen, 26));
    face_init(&con.kernels, context->font_mono, kit_s(screen, 18));
    face_init(&con.splash, context->font_bold, kit_s(screen, 44));

    kit_glow_sprite(&con.glow);
    build_backdrop(screen);
}

/* Angular frame with cut top corners and side ticks. */
static void panel_frame(Image *screen, float x, float y, float w, float h, float cut, UINT32 color,
                        int alpha, float th)
{
    draw_line(screen, x + cut, y, x + w - cut, y, th, color, alpha);
    draw_line(screen, x + w - cut, y, x + w, y + cut, th, color, alpha);
    draw_line(screen, x + w, y + cut, x + w, y + h, th, color, alpha);
    draw_line(screen, x + w, y + h, x, y + h, th, color, alpha);
    draw_line(screen, x, y + h, x, y + cut, th, color, alpha);
    draw_line(screen, x, y + cut, x + cut, y, th, color, alpha);
    /* side ticks */
    draw_line(screen, x, y + h * 0.4f, x - cut * 0.4f, y + h * 0.4f, th, color, alpha);
    draw_line(screen, x + w, y + h * 0.6f, x + w + cut * 0.4f, y + h * 0.6f, th, color, alpha);
}

static void status_bar(Image *screen, float x, float y, float w, float fill, UINT32 color,
                       int alpha)
{
    int segs = 14;
    int lit = (int)(fill * segs + 0.5f);
    float sw = w / segs;
    int k;

    for (k = 0; k < segs; k++) {
        draw_rect(screen, (int)(x + k * sw), (int)y, (int)(sw - kit_s(screen, 2)),
                  (int)kit_s(screen, 6), color, k < lit ? alpha : alpha / 6);
    }
}

static void draw_panel(const ThemeContext *context, const ThemeFrame *frame, int i, float spacing,
                       int base_alpha)
{
    Image *screen = context->screen;
    const Entry *entry = &context->entries[i];
    float cx = screen->width / 2.0f;
    float mid = screen->height * 0.55f;
    float weight = clampf(1.0f - absf((float)i - frame->position), 0.0f, 1.0f);
    float scale = 0.86f + 0.14f * weight;
    float pw = kit_s(screen, 430) * scale;
    float ph = kit_s(screen, 450) * scale;
    float px = cx + ((float)i - frame->position) * spacing - pw / 2;
    float py = mid - ph / 2;
    float lcx = px + pw / 2;
    float lcy = py + ph * 0.36f;
    UINT32 accent = accent_of(entry);
    int a = (int)(base_alpha * (0.28f + 0.72f * weight));
    int lsize = (int)(kit_s(screen, 120) * scale);
    float pulse = 0.5f + 0.5f * (float)math_sin((double)frame->now / 600.0);
    char label[80];
    char line[96];
    Face *name_face;

    if (px + pw < 0 || px > screen->width) {
        return;
    }

    draw_rect(screen, (int)px, (int)py, (int)pw, (int)ph, CO_PANEL, (int)(a * 0.74f));
    if (weight > 0.05f) {
        kit_glow(screen, &con.glow, lcx, lcy, pw * 1.3f, ph * 1.0f, accent,
                 (int)(a * weight * 0.26f));
    }
    panel_frame(screen, px, py, pw, ph, kit_s(screen, 20) * scale, accent, a,
                weight > 0.5f ? 2.0f : 1.0f);

    /* header strip: "<NAME> OS // <tag>" */
    draw_rect(screen, (int)px, (int)py, (int)pw, (int)(kit_s(screen, 30) * scale), accent,
              (int)(a * 0.14f));
    str_to_upper(label, entry->title, sizeof(label));
    str_append(label, entry_is_system(entry) ? " OS // CYBER" : " // FUNCTION", sizeof(label));
    name_face = kit_fit(con.names, CO_NAMES, label, pw - kit_s(screen, 24));
    draw_text(screen, name_face, px + kit_s(screen, 14),
              (int)(py + kit_s(screen, 4) * scale + name_face->ascent), label,
              weight > 0.5f ? CO_PALE : CO_DIM, a);

    /* circuit-decorated logo */
    if (weight > 0.1f) {
        hexagon(screen, lcx - lsize * 0.7f, lcy - lsize * 0.5f, kit_s(screen, 16) * scale, accent,
                (int)(a * 0.5f));
        hexagon(screen, lcx + lsize * 0.75f, lcy + lsize * 0.2f, kit_s(screen, 20) * scale, accent,
                (int)(a * 0.5f));
        circuit_fan(screen, lcx, lcy, lsize * 0.62f, kit_s(screen, 34) * scale, accent,
                    (int)(a * 0.45f));
    }
    kit_glow(screen, &con.glow, lcx, lcy, lsize * 1.7f, lsize * 1.7f, accent,
             (int)(a * weight * (0.2f + 0.2f * pulse)));
    kit_logo(screen, entry, &con.names[0], lcx - lsize / 2, lcy - lsize / 2, lsize, CO_PALE, a);

    /* kernel / subsystem line */
    if (entry_is_system(entry)) {
        const char *kernel = entry_launch_detail(entry, frame->launch_kernel);

        str_copy(line, "KERNEL: ", sizeof(line));
        str_append(line, kernel[0] ? kernel : "NEURAL ARCH", sizeof(line));
        str_append(line, " // ACTIVE", sizeof(line));
    } else {
        str_copy(line, "// SYSTEM FUNCTION // READY", sizeof(line));
    }
    draw_text(screen, &con.sub, px + kit_s(screen, 14),
              (int)(py + ph * 0.60f + con.sub.ascent), line, accent, a);

    /* telemetry + status bars */
    mini_graph(screen, px + kit_s(screen, 14), py + ph * 0.66f, pw - kit_s(screen, 28),
               kit_s(screen, 38) * scale, accent, (int)(a * (0.4f + 0.6f * weight)), frame->now, 0);
    status_bar(screen, px + kit_s(screen, 14), py + ph * 0.82f, pw - kit_s(screen, 28),
               0.55f + 0.4f * weight, accent, a);
    status_bar(screen, px + kit_s(screen, 14), py + ph * 0.87f, pw - kit_s(screen, 28),
               0.35f + 0.5f * weight, CO_CYAN, (int)(a * 0.7f));

    if (weight > 0.7f) {
        draw_rect(screen, (int)px, (int)(py + ph - kit_s(screen, 4)), (int)pw, (int)kit_s(screen, 4),
                  accent, a);
        draw_text(screen, &con.sub, px + kit_s(screen, 14),
                  (int)(py + ph * 0.93f + con.sub.ascent),
                  frame->launching ? "> INITIALIZING..." : "> ACTIVE SELECT", accent, a);
    }
}

static void draw_chevrons(Image *screen, int count, const ThemeFrame *frame, int alpha)
{
    float mid = screen->height * 0.55f;
    float now = frame->now;
    int i;

    for (i = 0; i < 3; i++) {
        int pulse = (int)(alpha * (0.3f + 0.3f * (float)math_sin(now / 200.0 - i)));
        float lx = kit_x(screen, 30 + i * 16);
        float rx = screen->width - kit_x(screen, 30 + i * 16);

        if (frame->selected > 0) {
            draw_line(screen, lx + kit_s(screen, 10), mid - kit_s(screen, 10), lx, mid, 3, CO_CYAN,
                      pulse);
            draw_line(screen, lx, mid, lx + kit_s(screen, 10), mid + kit_s(screen, 10), 3, CO_CYAN,
                      pulse);
        }
        if (frame->selected < count - 1) {
            draw_line(screen, rx - kit_s(screen, 10), mid - kit_s(screen, 10), rx, mid, 3, CO_CYAN,
                      pulse);
            draw_line(screen, rx, mid, rx - kit_s(screen, 10), mid + kit_s(screen, 10), 3, CO_CYAN,
                      pulse);
        }
    }
}

static void console_render(const ThemeContext *context, const ThemeFrame *frame)
{
    Image *screen = context->screen;
    KitFade fade = kit_fade(frame);
    UiHintStyle hints = {&con.hint, CO_CYAN, 0};
    float spacing = kit_s(screen, 470);
    char clock[24];
    int i;

    kit_draw_backdrop(screen, &con.backdrop);

    for (i = 0; i < context->entry_count; i++) {
        draw_panel(context, frame, i, spacing, fade.alpha);
    }
    draw_chevrons(screen, context->entry_count, frame, fade.alpha);

    if (frame->list > 0.0f) {
        const Entry *entry = &context->entries[frame->selected];

        kit_kernel_list(screen, entry, frame, &con.sub, &con.kernels,
                        screen->width / 2.0f - kit_s(screen, 230), screen->height * 0.42f,
                        kit_s(screen, 460), CO_PALE, accent_of(entry),
                        (int)(fade.alpha * frame->list));
    }

    /* corner telemetry */
    mini_graph(screen, kit_x(screen, 50), kit_y(screen, 700), kit_x(screen, 160), kit_s(screen, 40),
               CO_ORANGE, fade.alpha * 150 / 256, frame->now, 0);
    mini_graph(screen, screen->width - kit_x(screen, 210), kit_y(screen, 700), kit_x(screen, 160),
               kit_s(screen, 40), CO_CYAN, fade.alpha * 150 / 256, frame->now, 1);
    draw_text(screen, &con.sub, screen->width - kit_x(screen, 210),
              (int)(kit_y(screen, 686) + con.sub.ascent), "CPU LOAD", CO_CYAN, fade.alpha * 180 / 256);

    /* footer: initialize prompt + real hints */
    {
        const char *prompt = ">> PRESS ENTER TO INITIALIZE SYSTEM BOOT // ACTIVE SELECT";
        float w = text_width(&con.sub, prompt);

        draw_text(screen, &con.sub, screen->width / 2.0f - w / 2,
                  (int)(screen->height - kit_s(screen, 70) + con.sub.ascent), prompt, CO_ORANGE,
                  fade.alpha * (180 + (int)(60 * math_sin(frame->now / 400.0))) / 256);
    }
    kit_hints_center(screen, &hints, (int)(screen->height - kit_s(screen, 38)),
                     &context->entries[frame->selected], frame, 0, fade.alpha * 160 / 256);

    str_copy(clock, frame->clock_time, sizeof(clock));
    str_append(clock, " ", sizeof(clock));
    str_append(clock, frame->clock_period, sizeof(clock));
    kit_text_right(screen, &con.clock, screen->width - kit_x(screen, 50),
                   (int)(kit_y(screen, 50) + con.clock.ascent), clock, CO_CYAN, fade.alpha);

    kit_splash(context, frame, &con.splash, &con.sub, &con.plain, CO_PALE, CO_CYAN);
    kit_intro_blackout(screen, frame);
}

static const EditColors console_edit = {0x0b1018, 0x060a10, CO_CYAN, CO_PALE, 0x6f8098,
                                         EDIT_FRAME_BRACKETS};

const Theme console_theme = {
    .name = "console",
    .list_rows = KIT_LIST_ROWS,
    .vertical_navigation = 0,
    .down_opens_list = 1,
    .edit = &console_edit,
    .load = console_load,
    .render = console_render};
