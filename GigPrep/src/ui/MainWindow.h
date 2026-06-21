#pragma once
#include <windows.h>
#include <commctrl.h>
#include "../storage/GigStore.h"
#include "../alerts/AlertManager.h"

#define IDC_GIG_LIST    1001
#define IDC_TASK_LIST   1002
#define IDC_BTN_ADDGIG  1010
#define IDC_BTN_EDITGIG 1011
#define IDC_BTN_DELGIG  1012
#define IDC_BTN_ADDTASK 1020
#define IDC_BTN_EDITTASK 1021
#define IDC_BTN_DELTASK 1022
#define IDC_GIG_LABEL   1030
#define IDM_TRAY_SHOW   2001
#define IDM_TRAY_EXIT   2002
#define WM_TRAY         (WM_USER + 1)
#define IDT_ALERT       3001

class MainWindow {
public:
    static bool registerClass(HINSTANCE hInst);
    static HWND create(HINSTANCE hInst, GigStore& store);

private:
    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    static MainWindow* fromHwnd(HWND hwnd);

    void onCreate(HWND hwnd, HINSTANCE hInst);
    void onSize(int w, int h);
    void onGigSelChange();
    void onAddGig();
    void onEditGig();
    void onDeleteGig();
    void onAddTask();
    void onEditTask();
    void onDeleteTask();
    void onTaskDblClick();
    void onGigDblClick();
    void onTrayMenu();
    void onDestroy();

    void refreshGigList();
    void refreshTaskList();
    int  selectedGigIndex() const;
    int  selectedTaskIndex() const;
    Gig* selectedGig();

    void setupTray(HINSTANCE hInst);
    void showWindow();

    HWND m_hwnd       = nullptr;
    HWND m_gigList    = nullptr;
    HWND m_taskList   = nullptr;
    HWND m_btnAddGig  = nullptr;
    HWND m_btnEditGig = nullptr;
    HWND m_btnDelGig  = nullptr;
    HWND m_btnAddTask = nullptr;
    HWND m_btnEditTask= nullptr;
    HWND m_btnDelTask = nullptr;
    HWND m_gigLabel   = nullptr;

    NOTIFYICONDATA  m_nid  = {};
    GigStore&       m_store;
    AlertManager*   m_alerts = nullptr;
    HINSTANCE       m_hInst  = nullptr;

    explicit MainWindow(GigStore& store) : m_store(store) {}
};
