#include "frame_diag.h"

#if FRAME_DIAG_ENABLED

#include <timer.h>
#include <libpad.h>
#include "gfx.h"

#define FRAME_DIAG_EMA_SHIFT 3
#define FRAME_DIAG_BAR_WIDTH 84

static const char *stage_names[FRAME_DIAG_STAGE_COUNT] = {
    "SIM", "WORLD", "FX", "UI", "GS", "FLIP"
};

static u32 stage_average_us[FRAME_DIAG_STAGE_COUNT];
static u32 stage_start_ticks[FRAME_DIAG_STAGE_COUNT];
static u32 frame_start_ticks;
static u32 frame_average_us;
static u32 previous_buttons;
static int overlay_enabled = 1;
static int frame_active;
static int stage_active[FRAME_DIAG_STAGE_COUNT];

/* Standard EE COP0 Count runs at 294.912 MHz.
   1,000,000 / 294,912,000 = 125 / 36,864.
   A fixed-point reciprocal avoids a 64-bit division at every checkpoint. */
static u32 ticks_to_us(u32 ticks)
{
    return (u32)(((u64)ticks * 14563556u) >> 32);
}

static void smooth_sample(u32 *average, u32 sample)
{
    if (*average == 0) {
        *average = sample ? sample : 1;
    } else {
        s32 delta = (s32)sample - (s32)*average;
        *average = (u32)((s32)*average + (delta / (1 << FRAME_DIAG_EMA_SHIFT)));
    }
}

static void reset_samples(void)
{
    for (int i = 0; i < FRAME_DIAG_STAGE_COUNT; ++i) {
        stage_average_us[i] = 0;
        stage_start_ticks[i] = 0;
        stage_active[i] = 0;
    }
    frame_average_us = 0;
    frame_start_ticks = 0;
    frame_active = 0;
}

void frame_diag_init(void)
{
    reset_samples();
    previous_buttons = 0;
    overlay_enabled = 1;
}

void frame_diag_input(u32 buttons)
{
    u32 pressed = buttons & ~previous_buttons;
    previous_buttons = buttons;

    /* L3 is not assigned to a gameplay action; it toggles the profiler. */
    if (pressed & PAD_L3) {
        overlay_enabled = !overlay_enabled;
        if (overlay_enabled) reset_samples();
    }
}

void frame_diag_begin_frame(void)
{
    frame_active = overlay_enabled;
    for (int i = 0; i < FRAME_DIAG_STAGE_COUNT; ++i)
        stage_active[i] = 0;
    if (frame_active) frame_start_ticks = cpu_ticks();
}

void frame_diag_stage_begin(FrameDiagStage stage)
{
    if (!overlay_enabled || !frame_active ||
        stage < 0 || stage >= FRAME_DIAG_STAGE_COUNT)
        return;
    stage_start_ticks[stage] = cpu_ticks();
    stage_active[stage] = 1;
}

void frame_diag_stage_end(FrameDiagStage stage)
{
    u32 elapsed;

    if (!overlay_enabled || !frame_active ||
        stage < 0 || stage >= FRAME_DIAG_STAGE_COUNT || !stage_active[stage])
        return;
    elapsed = cpu_ticks() - stage_start_ticks[stage];
    stage_active[stage] = 0;
    smooth_sample(&stage_average_us[stage], ticks_to_us(elapsed));
}

void frame_diag_draw(GSGLOBAL *g)
{
    u32 total_us, fps;
    const u64 white = col(235, 245, 245);
    const u64 muted = col(165, 190, 205);
    const u64 green = col(100, 220, 170);
    const u64 gold = col(255, 205, 80);
    const u64 red = col(255, 105, 90);

    if (!overlay_enabled || !g) return;

    total_us = frame_average_us;
    fps = total_us ? 1000000u / total_us : 0;

    /* Compact panel in the upper-right corner; drawn after the regular UI. */
    rect(g, 402, 68, 234, 101, col(17, 30, 43));
    rect(g, 402, 68, 234, 15, col(37, 76, 88));
    label(g, 408, 70, "FRAME", 1, Z_HUD, white);
    number(g, 452, 70, (int)(total_us / 1000u), 1, gold);
    label(g, 475, 70, "ms", 1, Z_HUD, muted);
    label(g, 510, 70, "FPS", 1, Z_HUD, white);
    number(g, 545, 70, (int)fps, 1, green);
    label(g, 596, 70, "L3", 1, Z_HUD, muted);

    for (int i = 0; i < FRAME_DIAG_STAGE_COUNT; ++i) {
        int y = 87 + i * 12;
        u32 value = stage_average_us[i];
        u32 percent = total_us ? (value * 100u) / total_us : 0;
        int bar = total_us ? (int)((value * FRAME_DIAG_BAR_WIDTH) / total_us) : 0;
        u64 stage_color = percent >= 40 ? red : percent >= 25 ? gold : green;

        if (bar > FRAME_DIAG_BAR_WIDTH) bar = FRAME_DIAG_BAR_WIDTH;
        label(g, 408, y, stage_names[i], 1, Z_HUD, white);
        number(g, 466, y, (int)value, 1, muted);
        label(g, 522, y, "us", 1, Z_HUD, muted);
        rect(g, 545, y + 4, FRAME_DIAG_BAR_WIDTH, 3, col(47, 65, 76));
        if (bar > 0) rect(g, 545, y + 4, bar, 3, stage_color);
    }
}

void frame_diag_end_frame(void)
{
    u32 elapsed;

    if (!frame_active) return;
    if (overlay_enabled) {
        elapsed = cpu_ticks() - frame_start_ticks;
        smooth_sample(&frame_average_us, ticks_to_us(elapsed));
    }
    frame_active = 0;
}

#endif
