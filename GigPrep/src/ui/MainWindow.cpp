#include "MainWindow.h"
#include "GigDialog.h"
#include "TaskDialog.h"
#include <commctrl.h>
#include <shellapi.h>
#include <sstream>
#include <iomanip>
#include <ctime>
#include <algorithm>

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "shell32.lib")

static const char* CLASS_NAME = "GigPrepMain";

// ---- helper: UUID-ish from time ----
static std::string makeId() {
    char buf[32];
    SYSTEMTIME st; GetLocalTime(&st);
    snprintf(buf, sizeof(buf), "%04d%02d%02d%02d%02d%02d%03d",
             st.wYear, st.wMonth, st.wDay,
             st.wHour, st.wMinute, st.wSecond, st.wMilliseconds);
    return buf;
}

// ---- compute "must start by" string from gig dateTime and task durations ----
static std::string mustStartBy(const std::string& gigDT, int durationMin, int bufferMin) {
    if (gigDT.size() < 16) return "?";
    struct tm t = {};
    std::istringstream ss(gigDT);
    ss >> std::get_time(&t, "%Y-%m-%dT%H:%M");
    if (ss.fail()) return "?";
    time_t gigTime = mktime(&t);
    time_t startTime = gigTime - (durationMin + bufferMin) * 60;
    struct tm out;
    localtime_s(&out, &startTime);
    char buf[32];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M", &out);
    return buf;
}

// ---- MainWindow static helpers ----
MainWindow* MainWindow::fromHwnd(HWND hwnd) {
    return reinterpret_cast<MainWindow*>(GetWindowLongPtrA(hwnd, GWLP_USERDATA));
}

bool MainWindow::registerClass(HINSTANCE hInst) {
    WNDCLASSEXA wc = {};
    wc.cbSize        = sizeof(wc);
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = hInst;
    wc.lpszClassName = CLASS_NAME;
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.hCursor       = LoadCursor(nullptr, IDC_ARROW);
    wc.hIcon         = LoadIcon(nullptr, IDI_APPLICATION);
    return RegisterClassExA(&wc) != 0;
}

HWND MainWindow::create(HINSTANCE hInst, GigStore& store) {
    MainWindow* self = new MainWindow(store);
    self->m_hInst = hInst;
    HWND hwnd = CreateWindowExA(0, CLASS_NAME, "GigPrep",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
        820, 520, nullptr, nullptr, hInst, self);
    if (!hwnd) { delete self; return nullptr; }
    ShowWindow(hwnd, SW_SHOWNORMAL);
    UpdateWindow(hwnd);
    return hwnd;
}

// ---- WndProc ----
LRESULT CALLBACK MainWindow::WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    MainWindow* self = fromHwnd(hwnd);

    switch (msg) {
    case WM_CREATE: {
        auto* cs = reinterpret_cast<CREATESTRUCTA*>(lp);
        self = reinterpret_cast<MainWindow*>(cs->lpCreateParams);
        SetWindowLongPtrA(hwnd, GWLP_USERDATA, (LONG_PTR)self);
        self->onCreate(hwnd, cs->hInstance);
        return 0;
    }
    case WM_SIZE:
        if (self) self->onSize(LOWORD(lp), HIWORD(lp));
        return 0;
    case WM_COMMAND:
        if (!self) return 0;
        switch (LOWORD(wp)) {
        case IDC_BTN_ADDGIG:   self->onAddGig();    break;
        case IDC_BTN_EDITGIG:  self->onEditGig();   break;
        case IDC_BTN_DELGIG:   self->onDeleteGig(); break;
        case IDC_BTN_ADDTASK:  self->onAddTask();   break;
        case IDC_BTN_EDITTASK: self->onEditTask();  break;
        case IDC_BTN_DELTASK:  self->onDeleteTask();break;
        case IDM_TRAY_SHOW:    self->showWindow();  break;
        case IDM_TRAY_EXIT:    DestroyWindow(hwnd); break;
        }
        return 0;
    case WM_NOTIFY: {
        if (!self) return 0;
        auto* nm = reinterpret_cast<NMHDR*>(lp);
        if (nm->idFrom == IDC_GIG_LIST && nm->code == LBN_SELCHANGE)
            self->onGigSelChange();
        if (nm->idFrom == IDC_TASK_LIST && nm->code == NM_DBLCLK)
            self->onTaskDblClick();
        if (nm->idFrom == IDC_GIG_LIST && nm->code == NM_DBLCLK)
            self->onGigDblClick();
        return 0;
    }
    case WM_TRAY:
        if (!self) return 0;
        if (lp == WM_LBUTTONDBLCLK) self->showWindow();
        if (lp == WM_RBUTTONUP)     self->onTrayMenu();
        return 0;
    case WM_TIMER:
        if (wp == IDT_ALERT && self && self->m_alerts)
            self->m_alerts->tick();
        return 0;
    case WM_DESTROY:
        if (self) self->onDestroy();
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

// ---- onCreate ----
void MainWindow::onCreate(HWND hwnd, HINSTANCE hInst) {
    m_hwnd  = hwnd;
    m_hInst = hInst;

    // Left panel: gig list label + listbox + buttons
    CreateWindowA("STATIC", "Gigs", WS_CHILD | WS_VISIBLE | SS_CENTER,
                  5, 5, 190, 18, hwnd, nullptr, hInst, nullptr);

    m_gigList = CreateWindowExA(WS_EX_CLIENTEDGE, "LISTBOX", nullptr,
        WS_CHILD | WS_VISIBLE | LBS_NOTIFY | WS_VSCROLL | LBS_NOINTEGRALHEIGHT,
        5, 25, 190, 380, hwnd, (HMENU)IDC_GIG_LIST, hInst, nullptr);

    m_btnAddGig  = CreateWindowA("BUTTON", "Add",    WS_CHILD|WS_VISIBLE, 5,  415, 58, 26, hwnd, (HMENU)IDC_BTN_ADDGIG,  hInst, nullptr);
    m_btnEditGig = CreateWindowA("BUTTON", "Edit",   WS_CHILD|WS_VISIBLE, 68, 415, 58, 26, hwnd, (HMENU)IDC_BTN_EDITGIG, hInst, nullptr);
    m_btnDelGig  = CreateWindowA("BUTTON", "Delete", WS_CHILD|WS_VISIBLE, 131,415, 58, 26, hwnd, (HMENU)IDC_BTN_DELGIG,  hInst, nullptr);

    // Right panel: task table label + ListView + buttons
    m_gigLabel = CreateWindowA("STATIC", "Select a gig to see tasks",
        WS_CHILD | WS_VISIBLE, 205, 5, 580, 18, hwnd, (HMENU)IDC_GIG_LABEL, hInst, nullptr);

    m_taskList = CreateWindowExA(WS_EX_CLIENTEDGE, WC_LISTVIEWA, nullptr,
        WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SHOWSELALWAYS,
        205, 25, 590, 380, hwnd, (HMENU)IDC_TASK_LIST, hInst, nullptr);

    // columns
    LVCOLUMNA col = {};
    col.mask = LVCF_TEXT | LVCF_WIDTH;
    col.cx = 200; col.pszText = (char*)"Task Name";
    ListView_InsertColumn(m_taskList, 0, &col);
    col.cx = 90;  col.pszText = (char*)"Duration";
    ListView_InsertColumn(m_taskList, 1, &col);
    col.cx = 90;  col.pszText = (char*)"Buffer";
    ListView_InsertColumn(m_taskList, 2, &col);
    col.cx = 175; col.pszText = (char*)"Must Start By";
    ListView_InsertColumn(m_taskList, 3, &col);

    ListView_SetExtendedListViewStyle(m_taskList, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);

    m_btnAddTask  = CreateWindowA("BUTTON", "Add Task",    WS_CHILD|WS_VISIBLE, 205, 415, 90, 26, hwnd, (HMENU)IDC_BTN_ADDTASK,  hInst, nullptr);
    m_btnEditTask = CreateWindowA("BUTTON", "Edit Task",   WS_CHILD|WS_VISIBLE, 300, 415, 90, 26, hwnd, (HMENU)IDC_BTN_EDITTASK, hInst, nullptr);
    m_btnDelTask  = CreateWindowA("BUTTON", "Delete Task", WS_CHILD|WS_VISIBLE, 395, 415, 90, 26, hwnd, (HMENU)IDC_BTN_DELTASK,  hInst, nullptr);

    setupTray(hInst);
    SetTimer(hwnd, IDT_ALERT, 60000, nullptr);
    m_alerts = new AlertManager(m_store, hwnd, m_nid);
    refreshGigList();
}

void MainWindow::setupTray(HINSTANCE hInst) {
    m_nid.cbSize           = sizeof(m_nid);
    m_nid.hWnd             = m_hwnd;
    m_nid.uID              = 1;
    m_nid.uFlags           = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    m_nid.uCallbackMessage = WM_TRAY;
    m_nid.hIcon            = LoadIcon(nullptr, IDI_APPLICATION);
    m_nid.uTimeout         = 5000;
    strncpy_s(m_nid.szTip, "GigPrep", 63);
    Shell_NotifyIconA(NIM_ADD, &m_nid);
}

void MainWindow::onSize(int w, int h) {
    if (!m_gigList) return;
    int lw = 200, bh = 26, by = h - bh - 10;
    SetWindowPos(m_gigList,  nullptr, 5,  25, lw-10,  by-25, SWP_NOZORDER);
    SetWindowPos(m_btnAddGig,  nullptr, 5,   by, 58, bh, SWP_NOZORDER);
    SetWindowPos(m_btnEditGig, nullptr, 68,  by, 58, bh, SWP_NOZORDER);
    SetWindowPos(m_btnDelGig,  nullptr, 131, by, 63, bh, SWP_NOZORDER);

    int rx = lw + 5, rw = w - rx - 5;
    SetWindowPos(m_gigLabel,   nullptr, rx, 5,  rw, 18, SWP_NOZORDER);
    SetWindowPos(m_taskList,   nullptr, rx, 25, rw, by-25, SWP_NOZORDER);
    SetWindowPos(m_btnAddTask,  nullptr, rx,      by, 90, bh, SWP_NOZORDER);
    SetWindowPos(m_btnEditTask, nullptr, rx+95,   by, 90, bh, SWP_NOZORDER);
    SetWindowPos(m_btnDelTask,  nullptr, rx+190,  by, 100,bh, SWP_NOZORDER);
}

// ---- refresh helpers ----
void MainWindow::refreshGigList() {
    SendMessageA(m_gigList, LB_RESETCONTENT, 0, 0);
    for (auto& g : m_store.gigs()) {
        std::string label = g.name;
        if (!g.venue.empty()) label += " @ " + g.venue;
        if (g.dateTime.size() >= 16) label += "  (" + g.dateTime.substr(0,16) + ")";
        SendMessageA(m_gigList, LB_ADDSTRING, 0, (LPARAM)label.c_str());
    }
    refreshTaskList();
}

void MainWindow::refreshTaskList() {
    ListView_DeleteAllItems(m_taskList);
    Gig* g = selectedGig();
    if (!g) {
        SetWindowTextA(m_gigLabel, "Select a gig to see tasks");
        return;
    }
    std::string title = g->name;
    if (!g->venue.empty()) title += " @ " + g->venue;
    if (g->dateTime.size() >= 16) title += "  |  Gig time: " + g->dateTime.substr(0,16);
    SetWindowTextA(m_gigLabel, title.c_str());

    int row = 0;
    // travel row first
    if (g->travelMinutes > 0) {
        LVITEMA item = {};
        item.mask    = LVIF_TEXT;
        item.iItem   = row;
        item.pszText = (char*)"[Travel / Leave]";
        ListView_InsertItem(m_taskList, &item);
        std::string dur = std::to_string(g->travelMinutes) + " min";
        ListView_SetItemText(m_taskList, row, 1, (char*)dur.c_str());
        ListView_SetItemText(m_taskList, row, 2, (char*)"0 min");
        std::string msb = mustStartBy(g->dateTime, g->travelMinutes, 0);
        ListView_SetItemText(m_taskList, row, 3, (char*)msb.c_str());
        row++;
    }
    for (auto& t : g->tasks) {
        LVITEMA item = {};
        item.mask    = LVIF_TEXT;
        item.iItem   = row;
        item.pszText = (char*)t.name.c_str();
        ListView_InsertItem(m_taskList, &item);
        std::string dur = std::to_string(t.durationMinutes) + " min";
        std::string buf = std::to_string(t.bufferMinutes) + " min";
        std::string msb = mustStartBy(g->dateTime, t.durationMinutes, t.bufferMinutes);
        ListView_SetItemText(m_taskList, row, 1, (char*)dur.c_str());
        ListView_SetItemText(m_taskList, row, 2, (char*)buf.c_str());
        ListView_SetItemText(m_taskList, row, 3, (char*)msb.c_str());
        row++;
    }
}

int MainWindow::selectedGigIndex() const {
    return (int)SendMessageA(m_gigList, LB_GETCURSEL, 0, 0);
}

int MainWindow::selectedTaskIndex() const {
    return ListView_GetNextItem(m_taskList, -1, LVNI_SELECTED);
}

Gig* MainWindow::selectedGig() {
    int idx = selectedGigIndex();
    if (idx < 0 || idx >= (int)m_store.gigs().size()) return nullptr;
    return &m_store.gigs()[idx];
}

void MainWindow::onGigSelChange() { refreshTaskList(); }
void MainWindow::onGigDblClick()  { onEditGig(); }
void MainWindow::onTaskDblClick() { onEditTask(); }

// ---- Gig CRUD ----
void MainWindow::onAddGig() {
    Gig g;
    g.id = makeId();
    if (ShowGigDialog(m_hwnd, m_hInst, g, false)) {
        m_store.addGig(g);
        refreshGigList();
        // select the new gig
        int n = (int)m_store.gigs().size() - 1;
        SendMessageA(m_gigList, LB_SETCURSEL, n, 0);
        refreshTaskList();
    }
}

void MainWindow::onEditGig() {
    Gig* g = selectedGig();
    if (!g) { MessageBoxA(m_hwnd, "Select a gig first.", "GigPrep", MB_OK); return; }
    Gig copy = *g;
    if (ShowGigDialog(m_hwnd, m_hInst, copy, true)) {
        m_store.updateGig(copy);
        int sel = selectedGigIndex();
        refreshGigList();
        SendMessageA(m_gigList, LB_SETCURSEL, sel, 0);
        refreshTaskList();
    }
}

void MainWindow::onDeleteGig() {
    Gig* g = selectedGig();
    if (!g) return;
    std::string msg = "Delete gig \"" + g->name + "\"?";
    if (MessageBoxA(m_hwnd, msg.c_str(), "GigPrep", MB_YESNO | MB_ICONQUESTION) == IDYES) {
        m_store.removeGig(g->id);
        refreshGigList();
    }
}

// ---- Task CRUD ----
void MainWindow::onAddTask() {
    Gig* g = selectedGig();
    if (!g) { MessageBoxA(m_hwnd, "Select a gig first.", "GigPrep", MB_OK); return; }
    Task t;
    if (ShowTaskDialog(m_hwnd, m_hInst, t, false)) {
        g->tasks.push_back(t);
        m_store.updateGig(*g);
        refreshTaskList();
    }
}

void MainWindow::onEditTask() {
    Gig* g = selectedGig();
    if (!g) return;
    int idx = selectedTaskIndex();
    // account for travel row offset
    int offset = (g->travelMinutes > 0) ? 1 : 0;
    int taskIdx = idx - offset;
    if (idx < 0) { MessageBoxA(m_hwnd, "Select a task first.", "GigPrep", MB_OK); return; }
    if (idx == 0 && offset == 1) {
        // editing travel — just open gig dialog
        onEditGig(); return;
    }
    if (taskIdx < 0 || taskIdx >= (int)g->tasks.size()) return;
    Task copy = g->tasks[taskIdx];
    if (ShowTaskDialog(m_hwnd, m_hInst, copy, true)) {
        g->tasks[taskIdx] = copy;
        m_store.updateGig(*g);
        refreshTaskList();
    }
}

void MainWindow::onDeleteTask() {
    Gig* g = selectedGig();
    if (!g) return;
    int idx = selectedTaskIndex();
    int offset = (g->travelMinutes > 0) ? 1 : 0;
    int taskIdx = idx - offset;
    if (idx < 0) return;
    if (idx == 0 && offset == 1) {
        if (MessageBoxA(m_hwnd, "Remove travel time from this gig?", "GigPrep", MB_YESNO) == IDYES) {
            g->travelMinutes = 0;
            m_store.updateGig(*g);
            refreshTaskList();
        }
        return;
    }
    if (taskIdx < 0 || taskIdx >= (int)g->tasks.size()) return;
    std::string msg = "Delete task \"" + g->tasks[taskIdx].name + "\"?";
    if (MessageBoxA(m_hwnd, msg.c_str(), "GigPrep", MB_YESNO | MB_ICONQUESTION) == IDYES) {
        g->tasks.erase(g->tasks.begin() + taskIdx);
        m_store.updateGig(*g);
        refreshTaskList();
    }
}

void MainWindow::showWindow() {
    ShowWindow(m_hwnd, SW_RESTORE);
    SetForegroundWindow(m_hwnd);
}

void MainWindow::onTrayMenu() {
    POINT pt; GetCursorPos(&pt);
    HMENU menu = CreatePopupMenu();
    AppendMenuA(menu, MF_STRING, IDM_TRAY_SHOW, "Show GigPrep");
    AppendMenuA(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuA(menu, MF_STRING, IDM_TRAY_EXIT, "Exit");
    SetForegroundWindow(m_hwnd);
    TrackPopupMenu(menu, TPM_RIGHTALIGN | TPM_BOTTOMALIGN, pt.x, pt.y, 0, m_hwnd, nullptr);
    DestroyMenu(menu);
}

void MainWindow::onDestroy() {
    Shell_NotifyIconA(NIM_DELETE, &m_nid);
    KillTimer(m_hwnd, IDT_ALERT);
    delete m_alerts;
}
