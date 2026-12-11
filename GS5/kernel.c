#include "game.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

#define SCREEN_W 320
#define SCREEN_H 200

static volatile u8 *const framebuffer =
    (volatile u8 *)0xA0000;

static int selected = 0;

/* =====================================
   MEMORY INITIALIZATION
===================================== */

extern char __bss_start;
extern char __bss_end;

static void initialize_memory(void)
{
    for (char *p = &__bss_start;
         p < &__bss_end; p++)
    {
        *p = 0;
    }
}

/* =====================================
   HARDWARE KEYBOARD
===================================== */

static u8 inb(u16 port)
{
    u8 value;

    __asm__ volatile(
        "inb %1, %0"
        : "=a"(value)
        : "Nd"(port)
    );

    return value;
}

int keyboard_read(void)
{
    if (!(inb(0x64) & 1))
        return 0;

    u8 code = inb(0x60);

    /* Ignore key releases */

    if (code & 0x80)
        return 0;

    return code;
}

/* =====================================
   PIXEL DRAWING
===================================== */

void gfx_clear(u8 color)
{
    for (int i = 0; i < 64000; i++)
    {
        framebuffer[i] = color;
    }
}

void gfx_rect(
    int x,
    int y,
    int w,
    int h,
    u8 color
)
{
    if (w <= 0 || h <= 0)
        return;

    if (x < 0)
    {
        w += x;
        x = 0;
    }

    if (y < 0)
    {
        h += y;
        y = 0;
    }

    if (x >= SCREEN_W || y >= SCREEN_H)
        return;

    if (x + w > SCREEN_W)
        w = SCREEN_W - x;

    if (y + h > SCREEN_H)
        h = SCREEN_H - y;

    if (w <= 0 || h <= 0)
        return;

    for (int yy = 0; yy < h; yy++)
    {
        int offset = (y + yy) * SCREEN_W + x;

        for (int xx = 0; xx < w; xx++)
        {
            framebuffer[offset + xx] = color;
        }
    }
}

/* =====================================
   SMALL BITMAP FONT
===================================== */

/*
   Each character uses a 5x7 bitmap.
   This is a minimal starter font.
*/

static const u8 font[][7] =
{
    {14,17,17,31,17,17,17}, // A
    {30,17,17,30,17,17,30}, // B
    {15,16,16,16,16,16,15}, // C
    {30,17,17,17,17,17,30}, // D
    {31,16,16,30,16,16,31}, // E
    {31,16,16,30,16,16,16}, // F
    {15,16,16,23,17,17,15}, // G
    {17,17,17,31,17,17,17}, // H
    {31,4,4,4,4,4,31},       // I
    {7,2,2,2,18,18,12},      // J
    {17,18,20,24,20,18,17},  // K
    {16,16,16,16,16,16,31},  // L
    {17,27,21,21,17,17,17},  // M
    {17,25,21,19,17,17,17},  // N
    {14,17,17,17,17,17,14},  // O
    {30,17,17,30,16,16,16},  // P
    {14,17,17,17,21,18,13},  // Q
    {30,17,17,30,20,18,17},  // R
    {15,16,16,14,1,1,30},    // S
    {31,4,4,4,4,4,4},         // T
    {17,17,17,17,17,17,14},  // U
    {17,17,17,17,17,10,4},   // V
    {17,17,17,21,21,21,10},  // W
    {17,17,10,4,10,17,17},   // X
    {17,17,10,4,4,4,4},       // Y
    {31,1,2,4,8,16,31}       // Z
};

static void draw_char(
    int x,
    int y,
    char c,
    u8 color
)
{
    if (c < 'A' || c > 'Z')
        return;

    const u8 *glyph = font[c - 'A'];

    for (int row = 0; row < 7; row++)
    {
        for (int col = 0; col < 5; col++)
        {
            if (glyph[row] & (1 << (4-col)))
            {
                gfx_rect(
                    x + col,
                    y + row,
                    1, 1,
                    color
                );
            }
        }
    }
}

void gfx_text(
    int x,
    int y,
    const char *str,
    u8 color
)
{
    while (*str)
    {
        draw_char(x, y, *str, color);
        x += 6;
        str++;
    }
}

/* =====================================
   GSTATION STARTUP
===================================== */

static void startup(void)
{
    gfx_clear(0);

    gfx_text(
        125, 85,
        "GSTATION",
        15
    );

    gfx_text(
        145, 105,
        "G OS",
        11
    );

    for (volatile int i = 0; i < 5000000; i++)
    {
        __asm__ volatile("pause");
    }
}

/* =====================================
   HOME SCREEN
===================================== */

static void home(void)
{
    gfx_clear(1);

    gfx_rect(
        0, 0,
        320, 31,
        9
    );

    gfx_text(
        12, 12,
        "GSTATION",
        15
    );

    gfx_text(
        20, 47,
        "WELCOME HOME",
        15
    );

    for (int i = 0; i < 3; i++)
    {
        int x = 22 + i * 100;

        u8 color =
            selected == i ? 11 : 3;

        gfx_rect(
            x, 76,
            88, 75,
            color
        );

        gfx_rect(
            x + 5, 81,
            78, 65,
            1
        );
    }

    gfx_text(
        39, 111,
        "DINO",
        15
    );

    gfx_text(
        137, 111,
        "MAZE",
        15
    );

    gfx_text(
        228, 111,
        "TERMINAL",
        15
    );

    gfx_text(
        29, 177,
        "ARROWS SELECT ENTER OPEN",
        15
    );
}

/* =====================================
   BAREBONES TERMINAL
===================================== */

static void terminal(void)
{
    gfx_clear(0);

    gfx_text(
        10, 12,
        "GSTATION TERMINAL",
        10
    );

    gfx_text(
        10, 35,
        "G OS KERNEL",
        15
    );

    gfx_text(
        10, 65,
        "BARE METAL X86",
        11
    );

    gfx_text(
        10, 95,
        "ESC RETURNS HOME",
        15
    );

    while (keyboard_read() != 1)
    {
        __asm__ volatile("pause");
    }
}

/* =====================================
   APPLICATION LAUNCHER
===================================== */

static void launch(void)
{
    if (selected == 0)
        game_dino();

    if (selected == 1)
        game_maze();

    if (selected == 2)
        terminal();
}

/* =====================================
   C KERNEL ENTRY POINT
===================================== */

void kmain(void)
{
    initialize_memory();

    startup();

    while (1)
    {
        home();

        while (1)
        {
            int key = keyboard_read();

            if (key == 0x4B && selected > 0)
            {
                selected--;
                break;
            }

            if (key == 0x4D && selected < 2)
            {
                selected++;
                break;
            }

            if (key == 0x1C)
            {
                launch();
                break;
            }

            __asm__ volatile("pause");
        }
    }
}