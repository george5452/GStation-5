#ifndef GSTATION_GAME_H
#define GSTATION_GAME_H

void game_dino(void);
void game_maze(void);

void gfx_clear(unsigned char color);

void gfx_rect(
    int x,
    int y,
    int w,
    int h,
    unsigned char color
);

void gfx_text(
    int x,
    int y,
    const char *text,
    unsigned char color
);

int keyboard_read(void);

#endif