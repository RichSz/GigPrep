#include "TaskDialog.h"
#include <string>

#define IDC_TD_NAME     101
#define IDC_TD_DURATION 102
#define IDC_TD_BUFFER   103
#define IDC_TD_OK       IDOK
#define IDC_TD_CANCEL   IDCANCEL

struct TaskDlgData {
    Task*     task;
    bool      isEdit;
    HINSTANCE hInst;
};

static HWND makeLabel2(HWND p, const char* t, int x, int y, int w, int h) {
    return CreateWindowA("STATIC", t, WS_CHILD | WS_VISIBLE, x, y, w, h, p, nullptr, nullptr, nullptr);
}
static HWND makeEdit2(HWND p, int id, int x, int y, int w, int h, bool num = false) {
    DWORD style = WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL;
    if (num) style |= ES_NUMBER;
    return CreateWindowA("EDIT", "", style, x, y, w, h, p, (HMENU)(intptr_t)id, nullptr, nullptr);
}

static INT_PTR CALLBACK TaskDlgProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    TaskDlgData* data = (TaskDlgData*)GetWindowLongPtrA(hwnd, GWLP_USERDATA);

    switch (msg) {
    case WM_INITDIALOG: {
        data = (TaskDlgData*)lp;
        SetWindowLongPtrA(hwnd, GWLP_USERDATA, (LONG_PTR)data);

        int y = 10, lx = 10, lw = 120, x = 135, ew = 150, eh = 22, gap = 32;

        makeLabel2(hwnd, "Task Name:", lx, y+3, lw, 18);
        HWND eName = makeEdit2(hwnd, IDC_TD_NAME, x, y, ew, eh);

        y += gap;
        makeLabel2(hwnd, "Duration (minutes):", lx, y+3, lw, 18);
        makeEdit2(hwnd, IDC_TD_DURATION, x, y, 70, eh, true);

        y += gap;
        makeLabel2(hwnd, "Buffer (minutes):", lx, y+3, lw, 18);
        makeEdit2(hwnd, IDC_TD_BUFFER, x, y, 70, eh, true);

        y += gap + 10;
        CreateWindowA("BUTTON", "OK", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
                      x, y, 70, 26, hwnd, (HMENU)IDC_TD_OK, nullptr, nullptr);
        CreateWindowA("BUTTON", "Cancel", WS_CHILD | WS_VISIBLE,
                      x + 80, y, 70, 26, hwnd, (HMENU)IDC_TD_CANCEL, nullptr, nullptr);

        SetWindowTextA(hwnd, data->isEdit ? "Edit Task" : "Add Task");
        SetFocus(eName);

        if (data->isEdit) {
            SetDlgItemTextA(hwnd, IDC_TD_NAME, data->task->name.c_str());
            SetDlgItemInt(hwnd, IDC_TD_DURATION, data->task->durationMinutes, FALSE);
            SetDlgItemInt(hwnd, IDC_TD_BUFFER,   data->task->bufferMinutes,   FALSE);
        }
        return TRUE;
    }
    case WM_COMMAND:
        if (LOWORD(wp) == IDC_TD_OK) {
            char buf[256];
            GetDlgItemTextA(hwnd, IDC_TD_NAME, buf, 256);
            if (!buf[0]) {
                MessageBoxA(hwnd, "Task name is required.", "Error", MB_OK | MB_ICONWARNING);
                return TRUE;
            }
            data->task->name            = buf;
            data->task->durationMinutes = GetDlgItemInt(hwnd, IDC_TD_DURATION, nullptr, FALSE);
            data->task->bufferMinutes   = GetDlgItemInt(hwnd, IDC_TD_BUFFER,   nullptr, FALSE);
            EndDialog(hwnd, IDOK);
        } else if (LOWORD(wp) == IDC_TD_CANCEL) {
            EndDialog(hwnd, IDCANCEL);
        }
        return TRUE;
    case WM_CLOSE:
        EndDialog(hwnd, IDCANCEL);
        return TRUE;
    }
    return FALSE;
}

bool ShowTaskDialog(HWND parent, HINSTANCE hInst, Task& task, bool isEdit) {
    TaskDlgData data{ &task, isEdit, hInst };
    struct DlgTempl { DLGTEMPLATE tmpl; WORD menu, cls, title; } tmpl = {};
    tmpl.tmpl.style = WS_POPUP | WS_CAPTION | WS_SYSMENU | DS_MODALFRAME | DS_CENTER | DS_SETFONT;
    tmpl.tmpl.cx = 175; tmpl.tmpl.cy = 155;
    INT_PTR ret = DialogBoxIndirectParamA(hInst, &tmpl.tmpl, parent, TaskDlgProc, (LPARAM)&data);
    return ret == IDOK;
}
