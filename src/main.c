#include <windows.h>
#include <GL/gl.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <wchar.h>
#include "game.h"
#include "render.h"

#define SCENE_TIMER 1

static Game game;
static View view;
static HDC scene_dc;
static HGLRC scene_context;
static int client_width, client_height;
static int scene_ready;

static void reset_view(void)
{
    view.pitch = 26.0f;
    view.yaw = -33.0f;
    view.x = 0.0f;
    view.y = 0.0f;
}

static float clamp(float value, float low, float high)
{
    if (value < low)
        return low;
    if (value > high)
        return high;
    return value;
}

static void change_view(WPARAM key)
{
    float dx = 0.0f, dy = 0.0f;

    switch (key)
    {
        case VK_LEFT:  dx = -1.0f; break;
        case VK_RIGHT: dx =  1.0f; break;
        case VK_UP:    dy =  1.0f; break;
        case VK_DOWN:  dy = -1.0f; break;
    }

    if (GetKeyState(VK_CONTROL) & 0x8000)
    {
        view.x = clamp(view.x + 0.18f * dx, -1.1f, 1.1f);
        view.y = clamp(view.y + 0.18f * dy, -1.1f, 1.1f);
    }
    else
    {
        view.pitch = clamp(view.pitch + 7.0f * dy, -82.0f, 82.0f);
        view.yaw += 7.0f * dx;
        if (view.yaw > 180.0f)
            view.yaw -= 360.0f;
        if (view.yaw < -180.0f)
            view.yaw += 360.0f;
    }
}

static int key_to_face(WPARAM key)
{
    switch (key)
    {
        case 'U': return U;
        case 'D': return D;
        case 'F': return F;
        case 'B': return B;
        case 'L': return L;
        case 'R': return R;
        default:  return -1;
    }
}

static void handle_key(HWND window, WPARAM key, LPARAM flags)
{
    int face, direction;
    uint32_t now = GetTickCount();

    if (key == VK_LEFT || key == VK_RIGHT || key == VK_UP || key == VK_DOWN)
    {
        change_view(key);
        InvalidateRect(window, NULL, FALSE);
        return;
    }

    /* 允许按住方向键看魔方，面键长按只转一次。 */
    if (flags & (1L << 30))
        return;

    switch (key)
    {
        case VK_ESCAPE: DestroyWindow(window); return;
        case VK_HOME:   reset_view(); break;
        case VK_SPACE:  game_scramble(&game, now); break;
        case 'T':       game_practice(&game, now); break;
        case 'H':       game_hint(&game); break;
        case 'P':       game_play_solution(&game, now); break;
        case 'Z':       game_undo(&game, now); break;
        case 'N':       game_reset(&game); break;
        default:
            face = key_to_face(key);
            if (face < 0)
                return;
            direction = CLOCKWISE;
            if (GetKeyState(VK_SHIFT) & 0x8000)
                direction = COUNTERCLOCKWISE;
            game_turn(&game, face, direction, now);
            break;
    }
    InvalidateRect(window, NULL, FALSE);
}

static int find_texture(wchar_t path[], DWORD capacity)
{
    const wchar_t file[] = L"assets\\sticker.bmp";
    wchar_t *last;
    DWORD length;

    length = GetModuleFileNameW(NULL, path, capacity);
    if (length == 0 || length >= capacity)
        return 0;

    last = wcsrchr(path, L'\\');
    if (last == NULL || (size_t)(last + 1 - path) + sizeof file / sizeof *file > capacity)
        return 0;

    memcpy(last + 1, file, sizeof file);
    return 1;
}

static const wchar_t *start_scene(HWND window)
{
    PIXELFORMATDESCRIPTOR format = { 0 };
    int index;
    wchar_t texture_path[1024];

    scene_dc = GetDC(window);
    if (scene_dc == NULL)
        return L"Could not open the window drawing surface.";

    format.nSize = sizeof format;
    format.nVersion = 1;
    format.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    format.iPixelType = PFD_TYPE_RGBA;
    format.cColorBits = 32;
    format.cDepthBits = 24;
    format.iLayerType = PFD_MAIN_PLANE;

    index = ChoosePixelFormat(scene_dc, &format);
    if (index == 0 || !SetPixelFormat(scene_dc, index, &format))
        return L"Could not set up an OpenGL pixel format.";

    scene_context = wglCreateContext(scene_dc);
    if (scene_context == NULL || !wglMakeCurrent(scene_dc, scene_context))
        return L"Could not start the OpenGL context.";

    if (!find_texture(texture_path, sizeof texture_path / sizeof *texture_path) ||
        !render_init(scene_dc, texture_path))
        return L"Could not load the scene. Keep assets\\sticker.bmp beside cube.exe in its assets folder.";

    game_reset(&game);
    reset_view();
    if (!SetTimer(window, SCENE_TIMER, 16, NULL))
        return L"Could not start the animation timer.";

    scene_ready = 1;
    return NULL;
}

static void stop_scene(HWND window)
{
    scene_ready = 0;
    KillTimer(window, SCENE_TIMER);
    if (scene_context != NULL)
    {
        if (wglGetCurrentContext() == scene_context)
        {
            render_shutdown();
            wglMakeCurrent(NULL, NULL);
        }
        wglDeleteContext(scene_context);
        scene_context = NULL;
    }
    if (scene_dc != NULL)
    {
        ReleaseDC(window, scene_dc);
        scene_dc = NULL;
    }
}

static LRESULT CALLBACK window_proc(HWND window, UINT message, WPARAM w_param, LPARAM l_param)
{
    PAINTSTRUCT paint;
    MINMAXINFO *size;
    const wchar_t *error;

    switch (message)
    {
        case WM_CREATE:
            error = start_scene(window);
            if (error != NULL)
            {
                MessageBoxW(window, error, L"3x3 Cube", MB_OK | MB_ICONERROR);
                stop_scene(window);
                return -1;
            }
            return 0;
        case WM_GETMINMAXINFO:
            size = (MINMAXINFO *)l_param;
            size->ptMinTrackSize.x = 850;
            size->ptMinTrackSize.y = 575;
            return 0;
        case WM_SIZE:
            client_width = LOWORD(l_param);
            client_height = HIWORD(l_param);
            return 0;
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT:
            BeginPaint(window, &paint);
            if (scene_ready && client_width > 0 && client_height > 0)
            {
                render_scene(&game, &view, client_width, client_height);
                SwapBuffers(scene_dc);
            }
            EndPaint(window, &paint);
            return 0;
        case WM_TIMER:
            if (w_param == SCENE_TIMER && game_update(&game, GetTickCount()))
                InvalidateRect(window, NULL, FALSE);
            return 0;
        case WM_KEYDOWN:
            handle_key(window, w_param, l_param);
            return 0;
        case WM_DESTROY:
            stop_scene(window);
            PostQuitMessage(0);
            return 0;
    }

    return DefWindowProcW(window, message, w_param, l_param);
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous, LPSTR command_line, int show)
{
    WNDCLASSW window_class = { 0 };
    RECT area = { 0, 0, 1024, 650 };
    HWND window;
    MSG message;
    int result;

    (void)previous;
    (void)command_line;
    srand((unsigned int)time(NULL));
    SetProcessDPIAware();

    window_class.style = CS_OWNDC | CS_HREDRAW | CS_VREDRAW;
    window_class.lpfnWndProc = window_proc;
    window_class.hInstance = instance;
    window_class.hCursor = LoadCursorW(NULL, MAKEINTRESOURCEW(32512));
    window_class.lpszClassName = L"CubeCourseworkWindow";
    if (!RegisterClassW(&window_class))
        return 1;

    AdjustWindowRect(&area, WS_OVERLAPPEDWINDOW, FALSE);
    window = CreateWindowExW(0, window_class.lpszClassName, L"3x3 Cube",
                            WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
                            area.right - area.left, area.bottom - area.top,
                            NULL, NULL, instance, NULL);
    if (window == NULL)
        return 1;

    ShowWindow(window, show);
    UpdateWindow(window);
    while ((result = GetMessageW(&message, NULL, 0, 0)) > 0)
    {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    if (result < 0)
        return 1;
    return (int)message.wParam;
}
