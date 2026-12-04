#ifndef RENDER_H
#define RENDER_H

#include <windows.h>
#include "game.h"

typedef struct
{
    float pitch;
    float yaw;
    float x;
    float y;
} View;

int render_init(HDC dc, const wchar_t *texture_path);
void render_scene(const Game *game, const View *view, int width, int height);
void render_shutdown(void);

#endif
