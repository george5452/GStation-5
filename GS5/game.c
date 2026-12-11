#include "game.h"

/* ======================================
   G DINO
====================================== */

void game_dino(void)
{
    int dinoY = 0;
    int velocity = 0;

    int obstacle = 300;
    int score = 0;
    int alive = 1;

    while (1)
    {
        int key = keyboard_read();

        if (key == 1)
            return;

        if (!alive)
        {
            if (key == 0x39)
            {
                alive = 1;
                obstacle = 300;
                score = 0;
                dinoY = 0;
                velocity = 0;
            }
        }
        else
        {
            if (key == 0x39 && dinoY == 0)
                velocity = 12;

            dinoY += velocity;
            velocity--;

            if (dinoY < 0)
            {
                dinoY = 0;
                velocity = 0;
            }

            obstacle -= 3;

            if (obstacle < -20)
            {
                obstacle = 320;
                score++;
            }

            if (obstacle > 65 &&
                obstacle < 95 &&
                dinoY < 25)
            {
                alive = 0;
            }
        }

        gfx_clear(1);

        gfx_text(
            12, 12,
            "G DINO",
            15
        );

        gfx_rect(
            0, 155, 320, 3, 11
        );

        gfx_rect(
            70, 125 - dinoY,
            22, 30, 10
        );

        gfx_rect(
            85, 130 - dinoY,
            3, 3, 0
        );

        gfx_rect(
            obstacle, 130,
            16, 25, 12
        );

        if (!alive)
        {
            gfx_text(
                105, 80,
                "GAME OVER",
                15
            );

            gfx_text(
                73, 100,
                "SPACE TO RESTART",
                14
            );
        }

        gfx_text(
            10, 180,
            "SPACE JUMP  ESC EXIT",
            15
        );

        /* Basic software timing */

        for (volatile int i = 0; i < 400000; i++)
        {
            __asm__ volatile("pause");
        }

        (void)score;
    }
}

/* ======================================
   G MAZE
====================================== */

static const char *maze[] =
{
    "################",
    "#..............#",
    "#.######.#####.#",
    "#.#......#.....#",
    "#.#.######.###.#",
    "#.#........#...#",
    "#.##########.#.#",
    "#............#.#",
    "######.#######.#",
    "#..............#",
    "##############.#",
    "#..............#",
    "################"
};

void game_maze(void)
{
    int px = 1;
    int py = 1;

    while (1)
    {
        gfx_clear(1);

        gfx_text(
            10, 5,
            "G MAZE",
            15
        );

        for (int y = 0; y < 13; y++)
        {
            for (int x = 0; x < 16; x++)
            {
                unsigned char color =
                    maze[y][x] == '#'
                    ? 9 : 3;

                gfx_rect(
                    x * 15 + 35,
                    y * 11 + 30,
                    14, 10,
                    color
                );
            }
        }

        gfx_rect(
            px * 15 + 38,
            py * 11 + 32,
            8, 6,
            14
        );

        gfx_text(
            10, 185,
            "WASD MOVE  ESC EXIT",
            15
        );

        int key = keyboard_read();

        if (key == 1)
            return;

        int nx = px;
        int ny = py;

        if (key == 0x11) ny--;
        if (key == 0x1F) ny++;
        if (key == 0x1E) nx--;
        if (key == 0x20) nx++;

        if (nx >= 0 && nx < 16 &&
            ny >= 0 && ny < 13 &&
            maze[ny][nx] != '#')
        {
            px = nx;
            py = ny;
        }
    }
}