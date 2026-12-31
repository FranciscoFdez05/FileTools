#pragma once
#include "common.h"

// Window to review what gets blacked out of an image or PDF: opens with the sensitive data found by OCR marked,
// lets the user remove or draw areas, and saves a copy.
void OpenRedactWindow(const fs::path& file);
bool RedactWindowsOpen();
