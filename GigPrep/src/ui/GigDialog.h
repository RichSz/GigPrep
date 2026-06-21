#pragma once
#include <windows.h>
#include <string>
#include "../models/Gig.h"

// Opens a modal dialog to add or edit a gig.
// Returns true if user confirmed, filling out `gig`.
bool ShowGigDialog(HWND parent, HINSTANCE hInst, Gig& gig, bool isEdit);
