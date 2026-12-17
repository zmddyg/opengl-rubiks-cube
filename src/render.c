#include "render.h"
#include <GL/gl.h>

#define TEXTURE_SIZE 64

static GLuint sticker_texture;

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
static const float face_light[FACE_COUNT] = { 1.00f, 0.76f, 0.95f, 0.85f, 0.88f, 0.88f };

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
    float light;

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
        light = face_light[face];
        glColor3f(0.137f * light, 0.168f * light, 0.211f * light);
        draw_square(face, 0.482f, 0.482f, 0);

        if (project(x, y, z, normal[face]) == 1)
        {
            row = project(x, y, z, down[face]) + 1;
            col = project(x, y, z, right[face]) + 1;
            color = game->cube.color[face][row][col];
            glColor3f(palette[color][0] * light, palette[color][1] * light, palette[color][2] * light);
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
    return glGetError() == GL_NO_ERROR;
}

int render_init(HDC dc, const wchar_t *texture_path)
{
    (void)dc;
    return load_texture(texture_path);
}

void render_scene(const Game *game, const View *view, int width, int height)
{
    float aspect = (float)width / (float)height;
    float half_height = 0.365f;
    int x, y, z;

    glViewport(0, 0, width, height);
    glClearColor(0.053f, 0.073f, 0.105f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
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
}

void render_shutdown(void)
{
    if (sticker_texture != 0)
    {
        glDeleteTextures(1, &sticker_texture);
        sticker_texture = 0;
    }
}
