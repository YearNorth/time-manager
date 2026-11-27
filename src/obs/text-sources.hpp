// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
// The two sources the operator adds to scenes: "TimeManager" (a timer) and "TimeManager message"
// (the message to the speaker). Each one draws a private OBS text source, as QuickOverlay does:
// FreeType on macOS, GDI+ on Windows, with the font chosen in the source's properties.
#pragma once

namespace timemanager::textsources {

constexpr const char *timerId = "time_manager_timer";
constexpr const char *messageId = "time_manager_message";

void registerSources();

} // namespace timemanager::textsources
