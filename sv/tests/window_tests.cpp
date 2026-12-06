#define IMGUI_DEFINE_MATH_OPERATORS
#include "sv/sv_windows.h"
#include "imgui_internal.h"
#include <cmath>
#include <iostream>
#include <string>

namespace
{
int failures = 0;
int checks = 0;
void Check(bool value, const char* message)
{
    ++checks;
    if (!value) { std::cerr << "FAIL: " << message << '\n'; ++failures; }
}
bool Same(ImVec2 a, ImVec2 b) { return a.x == b.x && a.y == b.y; }
void ConfigureContext()
{
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr; io.DisplaySize = ImVec2(1920, 1080); io.DeltaTime = 1.0f / 60;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    unsigned char* pixels; int width, height;
    io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);
    ImGuiPlatformMonitor monitor;
    monitor.MainPos = ImVec2(0, 0); monitor.MainSize = ImVec2(1920, 1080);
    monitor.WorkPos = ImVec2(0, 0); monitor.WorkSize = ImVec2(1920, 1040);
    ImGui::GetPlatformIO().Monitors.push_back(monitor);
}
void Frame(SvImGui::WindowRegistry& registry, SvImGui::WindowRuntime& runtime)
{
    SvImGui::UpdateManagedWindows(registry, runtime);
    ImGui::NewFrame();
    for (const auto& w : registry.windows)
        if (SvImGui::BeginManagedWindow(registry, runtime, w.id))
        {
            ImGui::TextUnformatted("Application-owned content");
            SvImGui::EndManagedWindow();
        }
    SvImGui::DrawMinimizedWindowTrays(registry, runtime);
    ImGui::Render();
}
void Action(SvImGui::WindowRegistry& registry, SvImGui::WindowRuntime& runtime, std::uint64_t id, SvImGui::WindowAction action)
{
    SvImGui::RequestWindowAction(runtime, id, action);
    Frame(registry, runtime);
}
void CurrentMonitorTests()
{
    using namespace SvImGui;
    auto& monitors = ImGui::GetPlatformIO().Monitors;
    ImGuiPlatformMonitor second = monitors[0];
    second.MainPos = ImVec2(1920, 0);
    second.WorkPos = ImVec2(1920, 30);
    second.WorkSize = ImVec2(1600, 970);
    monitors.push_back(second);
    WindowRegistry registry;
    WindowRuntime runtime;
    WindowPlacement placement;
    placement.position = ImVec2(2100, 150);
    placement.monitor = 1;
    registry.Register(901, "Second monitor", placement);
    // Queue before initial presentation so headless single-viewport window
    // clamping cannot move the requested second-monitor placement beforehand.
    ImGui::GetIO().AddMousePosEvent(50, 50);
    Action(registry, runtime, 901, WindowAction::ToggleMaximize);
    Check(Same(registry.Find(901)->placement.position, second.WorkPos) &&
          Same(registry.Find(901)->placement.size, second.WorkSize),
          "maximize targets managed window monitor despite mouse on first monitor");
    DetachManagedWindows(runtime);
    monitors.pop_back();
}

void MaximizedDockingTests()
{
    using namespace SvImGui;
    WindowRegistry registry;
    WindowRuntime runtime;
    registry.Register(101, "Maximized docking target");
    registry.Register(102, "Incoming tab");
    registry.Register(103, "Incoming split");
    auto native = [&](std::uint64_t id) {
        return ImGui::FindWindowByName(ManagedWindowName(*registry.Find(id)).c_str());
    };
    auto frames = [&]() { for (int i = 0; i < 4; ++i) Frame(registry, runtime); };
    frames();
    const WindowPlacement normal = registry.Find(101)->placement;
    Action(registry, runtime, 101, WindowAction::ToggleMaximize);
    Check(!(native(101)->Flags & ImGuiWindowFlags_NoDocking), "maximized window accepts incoming docking");
    ImVec2 drop;
    const bool has_drop = ImGui::DockContextCalcDropPosForDocking(native(101), nullptr, native(102), nullptr,
        ImGuiDir_None, false, &drop);
    Check(has_drop, "maximized window exposes a tab docking target");
    if (!has_drop) { DetachManagedWindows(runtime); return; }
    ImGui::FocusWindow(native(102));
    frames();
    const ImVec2 drag_start = native(102)->Pos + ImVec2(60, ImGui::GetFrameHeight() * 0.5f);
    ImGui::GetIO().AddMousePosEvent(drag_start.x, drag_start.y);
    Frame(registry, runtime);
    ImGui::GetIO().AddMouseButtonEvent(0, true);
    Frame(registry, runtime);
    ImGui::GetIO().AddMousePosEvent(drag_start.x + 20, drag_start.y + 20);
    Frame(registry, runtime);
    ImGui::GetIO().AddMousePosEvent(drop.x, drop.y);
    Frame(registry, runtime); Frame(registry, runtime);
    ImGui::GetIO().AddMouseButtonEvent(0, false);
    Frame(registry, runtime);
    frames();
    auto* node = native(101)->DockNode;
    Check(node && native(102)->DockNode == node, "incoming window remains tabbed with maximized target");
    if (!node) { DetachManagedWindows(runtime); return; }
    ImGuiID tab_slot = node->ID;
    Check(registry.Find(101)->state == WindowState::Maximized && registry.Find(102)->state == WindowState::Normal,
        "incoming docking does not change individual managed states");
    ImGui::FocusWindow(native(102));
    frames();
    Check(native(101)->DockId == tab_slot && native(102)->DockId == tab_slot,
        "maximized host retains docking when incoming tab is selected");
    Check(Same(node->Pos, ImGui::GetPlatformIO().Monitors[0].WorkPos)
        && Same(node->Size, ImGui::GetPlatformIO().Monitors[0].WorkSize), "maximized tab host fills OS work area");

    Action(registry, runtime, 101, WindowAction::Minimize);
    frames();
    Check(registry.Find(102)->state == WindowState::Normal && native(102)->DockId == tab_slot,
        "minimizing maximized target leaves incoming peer open");
    Action(registry, runtime, 101, WindowAction::Restore);
    frames();
    Check(registry.Find(101)->state == WindowState::Maximized && native(101)->DockId == tab_slot
        && native(102)->DockId == tab_slot, "minimized maximized target restores its new docking slot");

    ImGui::DockContextQueueDock(GImGui, native(101), native(101)->DockNode, native(103), ImGuiDir_Right, 0.3f, false);
    frames();
    auto* root = ImGui::DockNodeGetRootNode(native(101)->DockNode);
    Check(native(103)->DockNode && native(103)->DockNode != native(101)->DockNode
        && ImGui::DockNodeGetRootNode(native(103)->DockNode) == root, "maximized host accepts split docking");
    Check(Same(root->Pos, ImGui::GetPlatformIO().Monitors[0].WorkPos)
        && Same(root->Size, ImGui::GetPlatformIO().Monitors[0].WorkSize), "split host retains maximized work-area bounds");
    const std::string saved = SaveWindowState(registry);
    const ImGuiID saved_leaf = native(101)->DockId;
    WindowRegistry loaded;
    loaded.Register(101, "Reloaded target"); loaded.Register(102, "Reloaded tab"); loaded.Register(103, "Reloaded split");
    Check(LoadWindowState(loaded, saved) && loaded.Find(101)->state == WindowState::Maximized
        && loaded.Find(101)->placement.dock_id == saved_leaf, "maximized docking metadata survives serialization");

    ImGuiContext* original = ImGui::GetCurrentContext();
    DetachManagedWindows(runtime);
    ImGui::SetCurrentContext(ImGui::CreateContext());
    ConfigureContext();
    {
        WindowRuntime reloaded_runtime;
        for (int i = 0; i < 5; ++i) Frame(loaded, reloaded_runtime);
        auto* target = ImGui::FindWindowByName(ManagedWindowName(*loaded.Find(101)).c_str());
        auto* peer = ImGui::FindWindowByName(ManagedWindowName(*loaded.Find(102)).c_str());
        Check(target->DockNode && target->DockId == saved_leaf && peer->DockNode == target->DockNode,
            "restart retains incoming tabs on a maximized target");
        if (target->DockNode)
            Check(Same(ImGui::DockNodeGetRootNode(target->DockNode)->Size, ImGui::GetPlatformIO().Monitors[0].WorkSize),
                "restarted maximized split host fills work area");
        DetachManagedWindows(reloaded_runtime);
    }
    ImGui::DestroyContext();
    ImGui::SetCurrentContext(original);
    frames();
    Action(registry, runtime, 101, WindowAction::ToggleMaximize);
    frames();
    Check(registry.Find(101)->state == WindowState::Normal && !native(101)->DockNode
        && Same(registry.Find(101)->placement.position, normal.position)
        && Same(registry.Find(101)->placement.size, normal.size), "restore extracts only target to its pre-maximize placement");
    Check(native(102)->DockNode && native(103)->DockNode
        && ImGui::DockNodeGetRootNode(native(102)->DockNode) == ImGui::DockNodeGetRootNode(native(103)->DockNode),
        "restore preserves incoming peers and their split layout");
    DetachManagedWindows(runtime);
}
}
int main()
{
    using namespace SvImGui;
    ImGui::CreateContext();
    ConfigureContext();
    ImGuiPlatformMonitor monitor = ImGui::GetPlatformIO().Monitors[0];
    {
        WindowRegistry registry;
        WindowRuntime runtime;
        Check(!GImGui->WindowTitleControls, "stock hooks default to null");
        Check(!registry.Register(0, "invalid"), "zero identity rejected");
        Check(registry.Register(0x100000001ULL, "Same title"), "first registration");
        Check(registry.Register(0x200000001ULL, "Same title"), "64-bit differing high bits");
        Check(!registry.Register(0x100000001ULL, "duplicate"), "duplicate rejected");
        const std::uint64_t a = registry.windows[0].id, b = registry.windows[1].id;
        Frame(registry, runtime); Frame(registry, runtime);
        ManagedWindow* first = registry.Find(a);
        ImGuiID stable = ImHashStr(ManagedWindowName(*first).c_str());
        first->title = "Renamed###injected";
        Check(stable == ImHashStr(ManagedWindowName(*first).c_str()), "renaming and ### do not alter identity");
        WindowPlacement normal = first->placement;
        Action(registry, runtime, a, WindowAction::ToggleMaximize);
        Check(first->state == WindowState::Maximized, "maximize state");
        Check(Same(first->placement.position, monitor.WorkPos) && Same(first->placement.size, monitor.WorkSize), "OS taskbar excluded from maximize");
        Check(Same(registry.Find(b)->placement.size, normal.size), "other window not maximized");
        Action(registry, runtime, a, WindowAction::Minimize);
        Check(first->state == WindowState::Minimized && first->before_minimize == WindowState::Maximized, "minimize distinct and retains maximize");
        Check(!ImGui::FindWindowByName(ManagedWindowName(*first).c_str())->Active, "minimized window not submitted");
        Action(registry, runtime, a, WindowAction::Restore);
        Check(first->state == WindowState::Maximized, "restore minimized maximize");
        Action(registry, runtime, a, WindowAction::ToggleMaximize);
        Check(first->state == WindowState::Normal && Same(first->placement.position, normal.position)
            && Same(first->placement.size, normal.size), "normal geometry restored exactly");

        // A shared floating dock slot, including the last hidden tab's reservation.
        ImGuiID dock = ImGui::DockBuilderAddNode(0, ImGuiDockNodeFlags_None);
        ImGui::DockBuilderSetNodePos(dock, ImVec2(40, 40));
        ImGui::DockBuilderSetNodeSize(dock, ImVec2(700, 500));
        for (auto& w : registry.windows)
        {
            w.placement.dock_id = dock; w.apply_placement = true;
            ImGui::DockBuilderDockWindow(ManagedWindowName(w).c_str(), dock);
        }
        ImGui::DockBuilderFinish(dock);
        Frame(registry, runtime); Frame(registry, runtime); Frame(registry, runtime);
        first = registry.Find(a);
        Check(first->placement.dock_id == dock && registry.Find(b)->placement.dock_id == dock, "both share dock slot");
        const int old_order = first->placement.tab_order;
        Action(registry, runtime, a, WindowAction::Minimize);
        Check(first->minimize_restore.dock_id == dock, "minimize retains dock slot metadata");
        Action(registry, runtime, b, WindowAction::Close);
        Check(registry.Find(b)->state == WindowState::Closed, "close distinct state");
        Check(ImGui::DockBuilderGetNode(dock) != nullptr, "closed peer preserves minimized shared slot");
        std::string saved = SaveWindowState(registry);
        Check(saved.find(std::to_string(b) + " ") == std::string::npos, "closed ID not serialized");
        WindowRegistry loaded;
        loaded.Register(a, "Application title"); loaded.Register(b, "Closed title"); loaded.Register(9, "Absent");
        std::string error;
        Check(LoadWindowState(loaded, saved, &error), "roundtrip accepted");
        Check(loaded.Find(a)->state == WindowState::Minimized && loaded.Find(a)->minimize_restore.dock_id == dock, "minimize restore roundtrip");
        Check(loaded.Find(a)->title == "Application title", "serialized state cannot replace application title");
        Check(loaded.Find(b)->state == WindowState::Closed && loaded.Find(9)->state == WindowState::Closed, "absent and closed registrations excluded");
        const std::string unchanged = SaveWindowState(loaded);
        Check(!LoadWindowState(loaded, saved + "trailing", &error), "trailing payload rejected");
        Check(unchanged == SaveWindowState(loaded), "invalid load is transactional");
        Check(!LoadWindowState(loaded, "SVWINDOWS 1 0\nDOCKS 1\n1 1 0 0 0 0 100 100 100 100 -1 0\n", &error), "self-cycle rejected");
        Check(!LoadWindowState(loaded, "SVWINDOWS 1 10001\n", &error), "record bound");
        Check(!LoadWindowState(loaded, "SVWINDOWS 2 0\nDOCKS 0\n", &error), "future schema rejected");
        Action(registry, runtime, a, WindowAction::Restore);
        Frame(registry, runtime);
        Check(first->placement.dock_id == dock, "dock slot restored");
        Check(first->placement.tab_order == old_order || first->placement.tab_order == 0, "remaining tab order restored/clamped after peer closure");
        Action(registry, runtime, a, WindowAction::ToggleMaximize);
        Check(first->normal_restore.dock_id == dock, "maximize keeps dock restoration");
        Action(registry, runtime, a, WindowAction::ToggleMaximize);
        Frame(registry, runtime);
        Check(first->placement.dock_id == dock, "maximize redocks exactly");
        Action(registry, runtime, a, WindowAction::Close);
        Check(first->placement.dock_id == 0, "closed docking ref cleared");
        Check(SaveWindowState(registry) == "SVWINDOWS 1 0\nDOCKS 0\n", "no stale persisted slots");
        Action(registry, runtime, a, WindowAction::Reopen);
        Check(first->state == WindowState::Normal && first->placement.dock_id == 0, "host reopens without closed dock reference");
        Action(registry, runtime, b, WindowAction::Reopen);
        Check(registry.Register(0x300000001ULL, "Third"), "third tab registration");
        const std::uint64_t c = registry.windows.back().id;
        dock = ImGui::DockBuilderAddNode();
        ImGui::DockBuilderSetNodePos(dock, ImVec2(30, 30));
        ImGui::DockBuilderSetNodeSize(dock, ImVec2(900, 600));
        for (std::size_t i = 0; i < registry.windows.size(); ++i)
        {
            auto& w = registry.windows[i];
            w.placement.dock_id = dock; w.placement.tab_order = static_cast<int>(i); w.apply_placement = true;
            ImGui::DockBuilderDockWindow(ManagedWindowName(w).c_str(), dock);
        }
        for (int i = 0; i < 5; ++i) Frame(registry, runtime);
        const int middle_order = registry.Find(b)->placement.tab_order;
        Action(registry, runtime, b, WindowAction::ToggleMaximize);
        Action(registry, runtime, b, WindowAction::ToggleMaximize);
        Frame(registry, runtime); Frame(registry, runtime);
        Check(registry.Find(b)->placement.tab_order == middle_order, "middle tab order restored around existing peers");

        // Exercise actual shared strip buttons with mouse input, not only programmatic actions.
        auto* active = ImGui::FindWindowByName(ManagedWindowName(*registry.Find(b)).c_str());
        ImGui::FocusWindow(active);
        Frame(registry, runtime); Frame(registry, runtime);
        auto* active_node = active->DockNode;
        Check(active_node && active_node->TabBar && active_node->TabBar->SelectedTabId == active->TabId, "selected tab prepared");
        if (active_node && active_node->TabBar)
        {
            float side = GImGui->FontSize, step = side + ImGui::GetStyle().ItemInnerSpacing.x;
            ImVec2 click(active_node->Pos.x + active_node->Size.x - ImGui::GetStyle().FramePadding.x - step * 3 + side / 2,
                active_node->Pos.y + ImGui::GetStyle().FramePadding.y + side / 2);
            ImGui::GetIO().AddMousePosEvent(click.x, click.y);
            Frame(registry, runtime);
            ImGui::GetIO().AddMouseButtonEvent(0, true);
            Frame(registry, runtime);
            ImGui::GetIO().AddMouseButtonEvent(0, false);
            Frame(registry, runtime);
            Check(!runtime.requests.empty() && runtime.requests.back().id == b, "dock strip click queues only selected stable ID");
            Frame(registry, runtime);
            Check(registry.Find(b)->state == WindowState::Minimized && registry.Find(a)->state == WindowState::Normal
                && registry.Find(c)->state == WindowState::Normal, "strip minimize does not hide group");
            Action(registry, runtime, b, WindowAction::Restore);
        }

        // Put one window in a split leaf, and minimize it while the opposite leaf stays visible.
        for (auto& w : registry.windows) { w.placement.dock_id = 0; w.apply_placement = true; }
        Frame(registry, runtime);
        if (ImGui::DockBuilderGetNode(dock)) ImGui::DockBuilderRemoveNode(dock);
        ImGuiID root = ImGui::DockBuilderAddNode();
        ImGui::DockBuilderSetNodePos(root, ImVec2(20, 20));
        ImGui::DockBuilderSetNodeSize(root, ImVec2(1000, 700));
        ImGuiID left = 0, right = 0;
        ImGui::DockBuilderSplitNode(root, ImGuiDir_Left, 0.4f, &left, &right);
        registry.Find(a)->placement.dock_id = left;
        registry.Find(b)->placement.dock_id = right;
        registry.Find(a)->apply_placement = registry.Find(b)->apply_placement = true;
        ImGui::DockBuilderDockWindow(ManagedWindowName(*registry.Find(a)).c_str(), left);
        ImGui::DockBuilderDockWindow(ManagedWindowName(*registry.Find(b)).c_str(), right);
        ImGui::DockBuilderFinish(root);
        for (int i = 0; i < 4; ++i) Frame(registry, runtime);
        ImVec2 split_size = ImGui::DockBuilderGetNode(left)->Size;
        Action(registry, runtime, a, WindowAction::Minimize);
        Frame(registry, runtime);
        Check(ImGui::DockBuilderGetNode(left) && ImGui::DockBuilderGetNode(left)->IsVisible, "minimized split leaf retains visible slot");
        Check(Same(ImGui::DockBuilderGetNode(left)->Size, split_size), "minimize does not resize retained split slot");
        saved = SaveWindowState(registry);
        WindowRegistry unknown;
        Check(LoadWindowState(unknown, saved, &error) && unknown.dock_layout.empty(), "unknown-only topology is discarded");
        // Fresh ImGui context exercises topology creation rather than pre-existing nodes.
        ImGuiContext* original = ImGui::GetCurrentContext();
        DetachManagedWindows(runtime);
        ImGui::SetCurrentContext(ImGui::CreateContext());
        ConfigureContext();
        {
            WindowRegistry restarted;
            WindowRuntime restarted_runtime;
            restarted.Register(a, "Restored A"); restarted.Register(b, "Restored B");
            Check(LoadWindowState(restarted, saved, &error), "restart snapshot parsed");
            Frame(restarted, restarted_runtime); Frame(restarted, restarted_runtime);
            Check(ImGui::DockBuilderGetNode(left) && ImGui::DockBuilderGetNode(right), "restart reconstructs split hierarchy");
            Action(restarted, restarted_runtime, a, WindowAction::Restore);
            Frame(restarted, restarted_runtime);
            Check(restarted.Find(a)->placement.dock_id == left && restarted.Find(b)->placement.dock_id == right, "restart redocks into exact leaves");
            Check(Same(ImGui::DockBuilderGetNode(left)->Size, split_size), "restart preserves split dimensions");
            DetachManagedWindows(restarted_runtime);
        }
        ImGui::DestroyContext();
        ImGui::SetCurrentContext(original);
        Frame(registry, runtime);
        Action(registry, runtime, b, WindowAction::Close);
        Check(ImGui::DockBuilderGetNode(left) && ImGui::DockBuilderGetNode(left)->ParentNode, "closing sibling cannot merge away reserved leaf ID");
        Action(registry, runtime, a, WindowAction::Restore);
        Frame(registry, runtime);
        Check(registry.Find(a)->placement.dock_id == left, "split leaf restores after sibling closure");
        DetachManagedWindows(runtime);
        Check(!GImGui->WindowTitleControls && !GImGui->DockNodeIsReserved, "hooks detach cleanly");
    }
    MaximizedDockingTests();
    CurrentMonitorTests();
    ImGui::DestroyContext();
    if (failures) std::cerr << failures << " checks failed\n";
    else std::cout << "Managed window checks passed (" << checks << " explicit checks)\n";
    return failures ? 1 : 0;
}
