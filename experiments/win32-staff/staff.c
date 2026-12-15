/* Isolated Win32 compatibility experiment, not the Ursus rendering engine. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

static const char window_class[] = "UrsusCompatibilityExperiment";

static LRESULT CALLBACK window_proc(HWND window, UINT message,
                                    WPARAM wparam, LPARAM lparam)
{
    PAINTSTRUCT paint;
    HDC dc;
    RECT client;
    int i;
    int right;

    switch (message) {
    case WM_PAINT:
        dc = BeginPaint(window, &paint);
        GetClientRect(window, &client);
        right = client.right - 32;
        if (right > 32) {
            for (i = 0; i < 5; ++i) {
                MoveToEx(dc, 32, 40 + i * 10, NULL);
                LineTo(dc, right, 40 + i * 10);
            }
        }
        EndPaint(window, &paint);
        return 0;

    case WM_SIZE:
        InvalidateRect(window, NULL, TRUE);
        return 0;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(window, message, wparam, lparam);
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous,
                   LPSTR command_line, int show_command)
{
    WNDCLASSA wc;
    HWND window;
    MSG message;
    BOOL result;

    (void)previous;
    (void)command_line;
    ZeroMemory(&wc, sizeof(wc));
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = window_proc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = window_class;
    if (!RegisterClassA(&wc))
        return 1;

    window = CreateWindowExA(0, window_class, "Ursus - compatibility experiment",
                             WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
                             640, 240, NULL, NULL, instance, NULL);
    if (!window)
        return 1;

    ShowWindow(window, show_command);
    UpdateWindow(window);
    while ((result = GetMessageA(&message, NULL, 0, 0)) > 0) {
        TranslateMessage(&message);
        DispatchMessageA(&message);
    }
    if (result < 0)
        return 1;
    return (int)message.wParam;
}
