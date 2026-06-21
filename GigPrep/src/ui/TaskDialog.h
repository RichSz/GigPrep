#pragma once
#include <windows.h>
#include "../models/Task.h"

// Opens a modal dialog to add or edit a task.
// Returns true if user confirmed.
bool ShowTaskDialog(HWND parent, HINSTANCE hInst, Task& task, bool isEdit);
