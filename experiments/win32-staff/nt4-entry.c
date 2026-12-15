/* Experimental CRT-free startup. This is not a compatibility guarantee. */
#include <windows.h>

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int);

void __cdecl ursus_entry(void)
{
    int result = WinMain(GetModuleHandleA(NULL), NULL, GetCommandLineA(),
                         SW_SHOWNORMAL);
    ExitProcess((UINT)result);
}
