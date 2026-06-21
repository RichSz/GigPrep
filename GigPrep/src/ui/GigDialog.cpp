#include "GigDialog.h"
#include <commctrl.h>
#include <string>
#include <sstream>
#include <iomanip>

#define IDC_GD_NAME    101
#define IDC_GD_VENUE   102
#define IDC_GD_DATE    103
#define IDC_GD_TIME    104
#define IDC_GD_TRAVEL  105
#define IDC_GD_OK      IDOK
#define IDC_GD_CANCEL  IDCANCEL

struct GigDlgData {
    Gig*      gig;
    bool      isEdit;
    HINSTANCE hInst;
};

static HWND makeLabel(HWND parent, const char* text, int x, int y, int w, int h) {
    return CreateWindowA("STATIC", text, WS_CHILD | WS_VISIBLE,
                         x, y, w, h, parent, nullptr, nullptr, nullptr);
}
static HWND makeEdit(HWND parent, int id, int x, int y, int w, int h, bool numeric = false) {
    DWORD style = WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL;
    if (numeric) style |= ES_NUMBER;
    return CreateWindowA("EDIT", "", style, x, y, w, h, parent, (HMENU)(intptr_t)id, nullptr, nullptr);
}

static INT_PTR CALLBACK GigDlgProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    GigDlgData* data = (GigDlgData*)GetWindowLongPtrA(hwnd, GWLP_USERDATA);

    switch (msg) {
    case WM_INITDIALOG: {
        data = (GigDlgData*)lp;
        SetWindowLongPtrA(hwnd, GWLP_USERDATA, (LONG_PTR)data);

        int y = 10, x = 110, lx = 10, lw = 95, ew = 200, eh = 22, gap = 32;

        makeLabel(hwnd, "Gig Name:", lx, y+3, lw, 18);
        HWND eName = makeEdit(hwnd, IDC_GD_NAME, x, y, ew, eh);

        y += gap;
        makeLabel(hwnd, "Venue:", lx, y+3, lw, 18);
        makeEdit(hwnd, IDC_GD_VENUE, x, y, ew, eh);

        y += gap;
        makeLabel(hwnd, "Date (YYYY-MM-DD):", lx, y+3, lw, 18);
        makeEdit(hwnd, IDC_GD_DATE, x, y, 100, eh);

        y += gap;
        makeLabel(hwnd, "Time (HH:MM):", lx, y+3, lw, 18);
        makeEdit(hwnd, IDC_GD_TIME, x, y, 70, eh);

        y += gap;
        makeLabel(hwnd, "Travel (minutes):", lx, y+3, lw, 18);
        makeEdit(hwnd, IDC_GD_TRAVEL, x, y, 60, eh, true);

        y += gap + 10;
        CreateWindowA("BUTTON", "OK", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
                      x, y, 80, 26, hwnd, (HMENU)IDC_GD_OK, nullptr, nullptr);
        CreateWindowA("BUTTON", "Cancel", WS_CHILD | WS_VISIBLE,
                      x + 90, y, 80, 26, hwnd, (HMENU)IDC_GD_CANCEL, nullptr, nullptr);

        SetWindowTextA(hwnd, data->isEdit ? "Edit Gig" : "Add Gig");
        SetFocus(eName);

        if (data->isEdit) {
            SetDlgItemTextA(hwnd, IDC_GD_NAME,  data->gig->name.c_str());
            SetDlgItemTextA(hwnd, IDC_GD_VENUE, data->gig->venue.c_str());
            // split dateTime "YYYY-MM-DDTHH:MM"
            std::string dt = data->gig->dateTime;
            if (dt.size() >= 16) {
                SetDlgItemTextA(hwnd, IDC_GD_DATE, dt.substr(0, 10).c_str());
                SetDlgItemTextA(hwnd, IDC_GD_TIME, dt.substr(11, 5).c_str());
            }
            SetDlgItemInt(hwnd, IDC_GD_TRAVEL, data->gig->travelMinutes, FALSE);
        }
        return TRUE;
    }
    case WM_COMMAND:
        if (LOWORD(wp) == IDC_GD_OK) {
            char buf[256];
            GetDlgItemTextA(hwnd, IDC_GD_NAME, buf, 256);
            std::string name = buf;
            if (name.empty()) {
                MessageBoxA(hwnd, "Gig name is required.", "Error", MB_OK | MB_ICONWARNING);
                return TRUE;
            }
            GetDlgItemTextA(hwnd, IDC_GD_VENUE, buf, 256);
            data->gig->venue = buf;
            data->gig->name  = name;

            char dateBuf[32], timeBuf[16];
            GetDlgItemTextA(hwnd, IDC_GD_DATE, dateBuf, 32);
            GetDlgItemTextA(hwnd, IDC_GD_TIME, timeBuf, 16);
            data->gig->dateTime = std::string(dateBuf) + "T" + std::string(timeBuf);
            data->gig->travelMinutes = GetDlgItemInt(hwnd, IDC_GD_TRAVEL, nullptr, FALSE);
            EndDialog(hwnd, IDOK);
        } else if (LOWORD(wp) == IDC_GD_CANCEL) {
            EndDialog(hwnd, IDCANCEL);
        }
        return TRUE;
    case WM_CLOSE:
        EndDialog(hwnd, IDCANCEL);
        return TRUE;
    }
    return FALSE;
}

bool ShowGigDialog(HWND parent, HINSTANCE hInst, Gig& gig, bool isEdit) {
    GigDlgData data{ &gig, isEdit, hInst };

    // create a dynamic dialog template
    struct DlgTempl {
        DLGTEMPLATE tmpl;
        WORD menu, cls, title;
    } tmpl = {};
    tmpl.tmpl.style = WS_POPUP | WS_CAPTION | WS_SYSMENU | DS_MODALFRAME | DS_CENTER | DS_SETFONT;
    tmpl.tmpl.cx = 200; tmpl.tmpl.cy = 215;

    INT_PTR ret = DialogBoxIndirectParamA(hInst,
        &tmpl.tmpl, parent, GigDlgProc, (LPARAM)&data);
    return ret == IDOK;
}
