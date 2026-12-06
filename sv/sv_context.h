#pragma once
#include "imgui.h"
#include <functional>
#include <string>
#include <string_view>

namespace SvImGui
{
// Deterministic 64-bit FNV-1a UTF-8 path hash, formatted as 16 lowercase hex
// digits. The application chooses unique stable paths and handles collisions.
std::string HashControlPath(std::string_view stable_path);
// Application-assigned stable hash (e.g. a hex digest of a stable control path).
// Identity must not depend on current labels, visible indices or cell values.
struct ControlContext
{
    std::string hash;
    std::string markdown_command;
};
// Call immediately after ANY submitted widget, including stock/third-party
// widgets and disabled controls. Register each control instance with its own
// hash. Registrations are frame-local; popup targets are copied until dismissed.
// No authoritative application control registry or callback is retained.
void RegisterLastControl(const ControlContext&);
// Custom draw/layout surface: call while its owner window is current.
void RegisterControlRect(const ControlContext&, ImVec2 min, ImVec2 max);
// Call once after registrations, within a host window, before ImGui::Render.
// Menu ownership is independent of that host's ID stack. Innermost/first
// registered hovered control wins when enclosing surfaces overlap it.
void DrawControlContextMenu();
// Call after UI traversal with the application's borrowed feedback callback.
// This function performs no network or destination-specific work. New feedback
// queued recursively is left for the next dispatch; no handler is retained.
void DispatchControlFeedback(const std::function<void(const std::string&)>&);
}
