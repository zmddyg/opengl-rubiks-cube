#include "render.h"
#include <GL/gl.h>
#include <stdio.h>
#include <string.h>

#define TEXTURE_SIZE 64

#define PANEL_WIDTH 292

static GLuint sticker_texture;
static GLuint small_font, title_font;

/* 每个面都从外面看。三张表依次记录朝外、向右、向下的方向。 */
static const int normal[FACE_COUNT][3] = {
    { 0, 1, 0 }, { 0, -1, 0 }, { 0, 0, 1 }, { 0, 0, -1 }, { -1, 0, 0 }, { 1, 0, 0 }
};
static const int right[FACE_COUNT][3] = {
    { 1, 0, 0 }, { 1, 0, 0 }, { 1, 0, 0 }, { -1, 0, 0 }, { 0, 0, 1 }, { 0, 0, -1 }
};
static const int down[FACE_COUNT][3] = {
    { 0, 0, 1 }, { 0, 0, -1 }, { 0, -1, 0 }, { 0, -1, 0 }, { 0, -1, 0 }, { 0, -1, 0 }
};
static const float palette[COLOR_COUNT][3] = {
    { 0.97f, 0.98f, 0.95f }, { 1.00f, 0.84f, 0.19f }, { 0.27f, 0.82f, 0.49f },
    { 0.26f, 0.57f, 0.99f }, { 1.00f, 0.54f, 0.22f }, { 0.96f, 0.28f, 0.33f }
};

static int project(int x, int y, int z, const int direction[3])
{
    return x * direction[0] + y * direction[1] + z * direction[2];
}

static void draw_square(int face, float distance, float half, int textured)
{
    static const int corner[4][2] = { { -1, -1 }, { -1, 1 }, { 1, 1 }, { 1, -1 } };
    float h, v;
    int i;

    glBegin(GL_QUADS);
    glNormal3f((float)normal[face][0], (float)normal[face][1], (float)normal[face][2]);
    for (i = 0; i < 4; i++)
    {
        h = half * (float)corner[i][0];
        v = half * (float)corner[i][1];
        if (textured)
            glTexCoord2f((corner[i][0] + 1) * 0.5f, (1 - corner[i][1]) * 0.5f);
        glVertex3f(distance * normal[face][0] + h * right[face][0] + v * down[face][0],
                   distance * normal[face][1] + h * right[face][1] + v * down[face][1],
                   distance * normal[face][2] + h * right[face][2] + v * down[face][2]);
    }
    glEnd();
}

static void draw_cubie(const Game *game, int x, int y, int z)
{
    int face, row, col, color;

    glPushMatrix();
    if (game->kind != MOVE_NONE)
    {
        face = game->move.face;
        /* 投影为 1 的九个小方块属于要转的那一层。先绕原点转，再移到小方块位置。 */
        /* Game counts clockwise as positive; OpenGL uses the right-hand rule. */
        if (project(x, y, z, normal[face]) == 1)
            glRotatef(-game->angle, (float)normal[face][0], (float)normal[face][1], (float)normal[face][2]);
    }
    glTranslatef((float)x, (float)y, (float)z);

    for (face = 0; face < FACE_COUNT; face++)
    {
        glColor3f(0.137f, 0.168f, 0.211f);
        draw_square(face, 0.482f, 0.482f, 0);

        if (project(x, y, z, normal[face]) == 1)
        {
            row = project(x, y, z, down[face]) + 1;
            col = project(x, y, z, right[face]) + 1;
            color = game->cube.color[face][row][col];
            glColor3fv(palette[color]);
            glEnable(GL_TEXTURE_2D);
            draw_square(face, 0.485f, 0.420f, 1);
            glDisable(GL_TEXTURE_2D);
        }
    }
    glPopMatrix();
}

static int load_texture(const wchar_t *path)
{
    HBITMAP bmp;
    BITMAP info;
    const unsigned char *pixels;
    unsigned char rgb[TEXTURE_SIZE][TEXTURE_SIZE][3];
    int row, col, offset;

    bmp = (HBITMAP)LoadImageW(NULL, path, IMAGE_BITMAP, 0, 0,
                             LR_LOADFROMFILE | LR_CREATEDIBSECTION);
    if (bmp == NULL)
        return 0;
    if (GetObjectW(bmp, sizeof info, &info) != sizeof info ||
        info.bmWidth != TEXTURE_SIZE || info.bmHeight != TEXTURE_SIZE ||
        info.bmBitsPixel != 24 || info.bmWidthBytes < TEXTURE_SIZE * 3 ||
        info.bmBits == NULL)
    {
        DeleteObject(bmp);
        return 0;
    }

    pixels = (const unsigned char *)info.bmBits;
    for (row = 0; row < TEXTURE_SIZE; row++)
        for (col = 0; col < TEXTURE_SIZE; col++)
        {
            /* BMP 一格是 B、G、R 三个字节，OpenGL 这里要 R、G、B。 */
            offset = row * info.bmWidthBytes + col * 3;
            rgb[row][col][0] = pixels[offset + 2];
            rgb[row][col][1] = pixels[offset + 1];
            rgb[row][col][2] = pixels[offset];
        }
    DeleteObject(bmp);

    glGenTextures(1, &sticker_texture);
    if (sticker_texture == 0)
        return 0;
    glBindTexture(GL_TEXTURE_2D, sticker_texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, TEXTURE_SIZE, TEXTURE_SIZE,
                 0, GL_RGB, GL_UNSIGNED_BYTE, rgb);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    return glGetError() == GL_NO_ERROR;
}

static GLuint make_font(HDC dc, int height, int weight)
{
    HFONT font;
    HGDIOBJ old_font;
    GLuint lists;

    font = CreateFontA(-height, 0, 0, 0, weight, FALSE, FALSE, FALSE,
                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                       DEFAULT_QUALITY, DEFAULT_PITCH, "Segoe UI");
    if (font == NULL)
        return 0;
    old_font = SelectObject(dc, font);
    if (old_font == NULL || old_font == HGDI_ERROR)
    {
        DeleteObject(font);
        return 0;
    }

    lists = glGenLists(128);
    if (lists != 0 && !wglUseFontBitmapsA(dc, 32, 95, lists + 32))
    {
        glDeleteLists(lists, 128);
        lists = 0;
    }

    SelectObject(dc, old_font);
    DeleteObject(font);
    return lists;
}

int render_init(HDC dc, const wchar_t *texture_path)
{
    static const GLfloat ambient[] = { 0.72f, 0.72f, 0.72f, 1.0f };
    static const GLfloat diffuse[] = { 0.33f, 0.33f, 0.33f, 1.0f };
    static const GLfloat direction[] = { -0.32f, 0.62f, 1.0f, 0.0f };

    if (!load_texture(texture_path))
        return 0;

    /* 灯的方向固定，转动小方块时由 OpenGL 根据转过的法线重新算亮度。 */
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, diffuse);
    glLightfv(GL_LIGHT0, GL_POSITION, direction);
    glEnable(GL_LIGHT0);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    glEnable(GL_COLOR_MATERIAL);

    small_font = make_font(dc, 17, FW_NORMAL);
    title_font = make_font(dc, 34, FW_SEMIBOLD);
    return small_font != 0 && title_font != 0;
}

static void draw_text(GLuint font, float x, float y, const char *text)
{
    glRasterPos2f(x, y);
    glListBase(font);
    glCallLists((GLsizei)strlen(text), GL_UNSIGNED_BYTE, text);
}

static void fill_rect(float x, float y, float width, float height)
{
    glBegin(GL_QUADS);
    glVertex2f(x, y);
    glVertex2f(x + width, y);
    glVertex2f(x + width, y + height);
    glVertex2f(x, y + height);
    glEnd();
}

static void screen_coordinates(int width, int height)
{
    glViewport(0, 0, width, height);
    glDisable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0.0, width, height, 0.0, -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

static void draw_background(int width, int height)
{
    screen_coordinates(width, height);
    glBegin(GL_QUADS);
    glColor3f(0.087f, 0.115f, 0.160f);
    glVertex2i(0, 0);
    glVertex2i(width, 0);
    glColor3f(0.044f, 0.061f, 0.091f);
    glVertex2i(width, height);
    glVertex2i(0, height);
    glEnd();
}

static void draw_key(float x, float y, float width, const char *key)
{
    glColor3f(0.151f, 0.196f, 0.252f);
    fill_rect(x, y, width, 25.0f);
    glColor3f(0.87f, 0.92f, 0.96f);
    draw_text(small_font, x + 8.0f, y + 18.0f, key);
}

static void draw_control(float x, float y, const char *key, const char *meaning)
{
    draw_key(x, y, 110.0f, key);
    glColor3f(0.72f, 0.79f, 0.85f);
    draw_text(small_font, x + 124.0f, y + 18.0f, meaning);
}

static void draw_training_note(const Game *game, float left, float y)
{
    static const char face_letter[] = "UDFBLR";
    char note[48];

    glColor3f(0.43f, 0.90f, 0.72f);
    if (game->kind == MOVE_SOLUTION)
        snprintf(note, sizeof note, "Step %d/%d   %c%s", game->solution_next, game->solution_count,
                 face_letter[game->move.face], game->move.direction == COUNTERCLOCKWISE ? "'" : "");
    else if (game->hint_steps > 0)
        snprintf(note, sizeof note, "Hint  %c%s   %d remaining", face_letter[game->hint_move.face],
                 game->hint_move.direction == COUNTERCLOCKWISE ? "'" : "", game->hint_steps);
    else if (game->hint_steps == SOLVER_NO_PATH)
    {
        glColor3f(0.99f, 0.76f, 0.43f);
        snprintf(note, sizeof note, "No path within %d turns", SOLVER_MAX_TURNS);
    }
    else if (game->hint_steps == SOLVER_NO_MEMORY)
    {
        glColor3f(0.99f, 0.76f, 0.43f);
        draw_text(small_font, left, y, "Search unavailable");
        return;
    }
    else
        return;

    draw_text(small_font, left, y, note);
}

static void draw_panel(const Game *game, int width, int height, int stage_width)
{
    static const char *keys[FACE_COUNT] = { "F", "B", "U", "D", "L", "R" };
    float left = (float)stage_width + 24.0f;
    char moves[24];
    int i;

    screen_coordinates(width, height);
    glColor3f(0.069f, 0.091f, 0.125f);
    fill_rect((float)stage_width, 0.0f, (float)(width - stage_width), (float)height);
    glColor3f(0.174f, 0.221f, 0.274f);
    fill_rect((float)stage_width, 0.0f, 1.0f, (float)height);
    fill_rect(left, 117.0f, 244.0f, 1.0f);
    fill_rect(left, 205.0f, 244.0f, 1.0f);
    fill_rect(left, 382.0f, 244.0f, 1.0f);

    glColor3f(0.94f, 0.97f, 0.99f);
    draw_text(title_font, left, 52.0f, "3x3 Cube");
    glColor3f(0.43f, 0.90f, 0.72f);
    if (game->kind == MOVE_SCRAMBLE)
        draw_text(small_font, left, 81.0f, "Scrambling");
    else if (game->kind == MOVE_SOLUTION)
        draw_text(small_font, left, 81.0f, "Playing solution");
    else if (game->kind != MOVE_NONE)
        draw_text(small_font, left, 81.0f, "Turning");
    else if (cube_is_solved(&game->cube))
        draw_text(small_font, left, 81.0f, "Solved");
    else
        draw_text(small_font, left, 81.0f, "In play");
    draw_training_note(game, left, 105.0f);

    snprintf(moves, sizeof moves, "Moves  %u", game->steps);
    glColor3f(0.72f, 0.79f, 0.85f);
    draw_text(small_font, left + 138.0f, 81.0f, moves);
    draw_text(small_font, left, 138.0f, "TURN A LAYER");
    for (i = 0; i < FACE_COUNT; i++)
        draw_key(left + 38.0f * i, 148.0f, 30.0f, keys[i]);
    glColor3f(0.72f, 0.79f, 0.85f);
    draw_text(small_font, left, 192.0f, "Shift + face   Counterclockwise");

    draw_text(small_font, left, 225.0f, "PLAY");
    draw_control(left, 235.0f, "Space", "Scramble (18)");
    draw_control(left, 263.0f, "T", "Practice (6)");
    draw_control(left, 291.0f, "H", "Next move");
    draw_control(left, 319.0f, "P", "Play solution");
    draw_control(left, 347.0f, "Z / N", "Undo / reset");

    draw_text(small_font, left, 402.0f, "VIEW");
    draw_control(left, 411.0f, "Arrows", "Orbit");
    draw_control(left, 439.0f, "Ctrl + arrows", "Pan");
    draw_control(left, 467.0f, "Home", "Reset view");
    draw_text(small_font, left, 515.0f, "Esc   Quit");
}

void render_scene(const Game *game, const View *view, int width, int height)
{
    int stage_width = width - PANEL_WIDTH;
    float aspect, half_height = 0.365f;
    int x, y, z;

    if (stage_width < 1)
        return;
    aspect = (float)stage_width / (float)height;
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    draw_background(width, height);
    glViewport(0, 0, stage_width, height);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glBindTexture(GL_TEXTURE_2D, sticker_texture);

    if (aspect < 1.0f)
        half_height /= aspect;
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glFrustum(-aspect * half_height, aspect * half_height, -half_height, half_height, 1.0, 32.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glTranslatef(view->x, view->y, -8.6f);
    glRotatef(view->pitch, 1.0f, 0.0f, 0.0f);
    glRotatef(view->yaw, 0.0f, 1.0f, 0.0f);
    for (x = -1; x <= 1; x++)
        for (y = -1; y <= 1; y++)
            for (z = -1; z <= 1; z++)
                draw_cubie(game, x, y, z);

    glDisable(GL_LIGHTING);
    draw_panel(game, width, height, stage_width);
}

void render_shutdown(void)
{
    if (sticker_texture != 0)
    {
        glDeleteTextures(1, &sticker_texture);
        sticker_texture = 0;
    }
    if (small_font != 0)
    {
        glDeleteLists(small_font, 128);
        small_font = 0;
    }
    if (title_font != 0)
    {
        glDeleteLists(title_font, 128);
        title_font = 0;
    }
}
