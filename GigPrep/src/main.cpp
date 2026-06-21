#include <windows.h>
#include <commctrl.h>
#include "../src/storage/GigStore.h"
#include "../src/ui/MainWindow.h"

#pragma comment(lib, "comctl32.lib")

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int) {
    INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_LISTVIEW_CLASSES | ICC_WIN95_CLASSES };
    InitCommonControlsEx(&icc);

    GigStore store;

    if (!MainWindow::registerClass(hInst)) {
        MessageBoxA(nullptr, "Failed to register window class.", "GigPrep", MB_OK | MB_ICONERROR);
        return 1;
    }

    HWND hwnd = MainWindow::create(hInst, store);
    if (!hwnd) {
        MessageBoxA(nullptr, "Failed to create main window.", "GigPrep", MB_OK | MB_ICONERROR);
        return 1;
    }

    MSG msg;
    while (GetMessageA(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return (int)msg.wParam;
}
