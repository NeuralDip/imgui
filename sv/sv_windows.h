#pragma once
#include "imgui.h"
#include <cstdint>
#include <string>
#include <vector>

namespace SvImGui
{
// Managed windows are entirely opt-in and require the matching imgui.cpp/internal.h hooks.
// One registry/runtime pair per ImGui context. The application owns both and all content;
// neither object owns callbacks, application data, or the ImGui context. Stable nonzero
// 64-bit IDs, not titles, identify windows. Do not change IDs after registration.
// Usage: keep WindowRegistry registry; WindowRuntime runtime; in application state.
// Register(id, title) once. Each frame after backend NewFrame:
// UpdateManagedWindows(registry, runtime); ImGui::NewFrame();
// if (BeginManagedWindow(registry, runtime, id)) { DrawContent(); EndManagedWindow(); }
// DrawMinimizedWindowTrays(registry, runtime); ImGui::Render();
// DetachManagedWindows(runtime) before destroying the context. Host dockspaces must
// be submitted before BeginManagedWindow, just as with stock docking.
enum class WindowState { Normal, Maximized, Minimized, Closed };
enum class WindowAction { Minimize, ToggleMaximize, Restore, Close, Reopen };
struct WindowPlacement
{
    ImVec2 position = ImVec2(80, 80);
    ImVec2 size = ImVec2(420, 300);
    ImGuiID dock_id = 0;
    int tab_order = -1;
    int monitor = 0;
};
struct ManagedWindow
{
    std::uint64_t id = 0;
    std::string title;
    WindowState state = WindowState::Normal;
    WindowState before_minimize = WindowState::Normal;
    WindowPlacement placement;
    WindowPlacement normal_restore;
    WindowPlacement minimize_restore;
    std::uint64_t tray_order = 0;
    bool apply_placement = true;
    bool restore_tab_pending = true;
};
struct WindowDockSlot
{
    ImGuiID id = 0, parent = 0, child0 = 0, child1 = 0;
    ImVec2 position, size, size_ref;
    int split_axis = -1;
    int flags = 0;
};
struct WindowRegistry
{
    std::vector<ManagedWindow> windows;
    std::vector<WindowDockSlot> dock_layout;
    std::uint64_t next_tray_order = 1;
    bool apply_layout = false;
    bool Register(std::uint64_t id, const char* title, WindowPlacement initial = {});
    ManagedWindow* Find(std::uint64_t id);
    const ManagedWindow* Find(std::uint64_t id) const;
    // Call Close and UpdateManagedWindows first if removing a live docked registration.
    bool Unregister(std::uint64_t id);
};
struct WindowRequest { std::uint64_t id; WindowAction action; };
struct WindowRuntime
{
    WindowRuntime() = default;
    WindowRuntime(const WindowRuntime&) = delete;
    WindowRuntime& operator=(const WindowRuntime&) = delete;
    ~WindowRuntime(); // auto-detach while associated context is current and alive
    std::vector<WindowRequest> requests;
    WindowRegistry* registry = nullptr; // non-owning, valid until DetachManagedWindows()
    ImGuiContext* context = nullptr;
};

// Queue actions at any time. Applied before the next NewFrame, never during dock traversal.
void RequestWindowAction(WindowRuntime& runtime, std::uint64_t id, WindowAction action);
// Call BEFORE ImGui::NewFrame, AFTER platform backend NewFrame (for updated monitor work areas).
// Captures previous frame placement/layout, installs context-local hooks, applies queued actions.
void UpdateManagedWindows(WindowRegistry& registry, WindowRuntime& runtime);
// Call before destroying context, or when runtime is destroyed with another context current.
void DetachManagedWindows(WindowRuntime& runtime);
// Unlike ImGui::Begin, false is already balanced: call EndManagedWindow ONLY for true.
// Title bar required; NoTitleBar/NoCollapse are overridden. Managed windows opt out of stock
// ini window settings; use Save/Load below. Do not call ImGui::Begin directly for these IDs.
// Nodes containing managed windows keep their tab strip visible (NoTabBar/HiddenTabBar
// and auto-hide are overridden there so required controls cannot become unreachable).
// "Active monitor" means the monitor containing this managed window, not the
// mouse/foreground OS window. Maximization fills that monitor's OS work area.
// Maximized windows accept docking unless the caller explicitly passes NoDocking.
// Incoming tabs/splits share a work-area-sized floating host. Restoring the maximized
// window restores only that window; dock peers remain in their current layout.
bool BeginManagedWindow(WindowRegistry& registry, WindowRuntime& runtime, std::uint64_t id, ImGuiWindowFlags flags = 0);
void EndManagedWindow();
// One narrow overlay per monitor, first minimized nearest its work-area bottom-left.
// Overflow scrolls vertically; no overlap. Backend monitor WorkPos/WorkSize defines OS
// taskbar exclusion. Without monitor data main viewport WorkPos/Size is the fallback.
// Non-main-monitor OS overlays require ConfigFlags_ViewportsEnable and backend support;
// without it ImGui can only display trays within the main native client area.
void DrawMinimizedWindowTrays(WindowRegistry& registry, WindowRuntime& runtime, float width = 150.0f);

// Versioned numeric-only format, locale independent, bounded transactional parser.
// Only registered nonclosed IDs and their restore data plus referenced dock topology
// are written. No content or title bytes, stale stock ini entries, or raw ini payloads.
// The mutable Save overload refreshes geometry/topology when this registry is attached
// to the current context; const Save serializes the last captured snapshot.
// Load before Update/NewFrame; register application IDs first. Unknown IDs are
// ignored; registered IDs absent from the file become closed. Does not alter content.
// Entire dock trees are restored only when all their node IDs are absent; existing
// host-owned topology wins (no grafting into partially conflicting live trees).
// Up to 10000 records each, 128 hierarchy levels and 8 MiB input; missing or non-leaf
// window dock references fall back to floating. Unknown-only dock roots are discarded.
// Exact restoration assumes the host keeps the dockspace IDs/layout available and does
// not intentionally rebuild/merge reserved nodes while a window is minimized/maximized.
std::string SaveWindowState(const WindowRegistry& registry);
std::string SaveWindowState(WindowRegistry& registry);
bool LoadWindowState(WindowRegistry& registry, const std::string& data, std::string* error = nullptr);
// Useful for host menus and tests: stable internal name, independent of visible title.
std::string ManagedWindowName(const ManagedWindow& window);
}
