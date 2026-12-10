#define IMGUI_DEFINE_MATH_OPERATORS
#include "sv_windows.h"
#include "sv_tooltips.h"
#include "imgui_internal.h"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <limits>
#include <locale>
#include <set>
#include <sstream>
#include <unordered_map>

namespace SvImGui
{
namespace
{
bool ValidPlacement(const WindowPlacement& p)
{
    return std::isfinite(p.position.x) && std::isfinite(p.position.y)
        && std::isfinite(p.size.x) && std::isfinite(p.size.y)
        && std::abs(p.position.x) <= 10000000 && std::abs(p.position.y) <= 10000000
        && p.size.x > 0 && p.size.y > 0 && p.size.x <= 10000000 && p.size.y <= 10000000
        && p.tab_order >= -1 && p.tab_order <= 32767 && p.monitor >= 0 && p.monitor <= 65535;
}
int MonitorFor(const WindowPlacement& p)
{
    const auto& monitors = ImGui::GetPlatformIO().Monitors;
    ImVec2 center = p.position + p.size * 0.5f;
    float best = std::numeric_limits<float>::max();
    int selected = 0;
    for (int i = 0; i < monitors.Size; ++i)
    {
        ImRect r(monitors[i].MainPos, monitors[i].MainPos + monitors[i].MainSize);
        ImVec2 closest = ImClamp(center, r.Min, r.Max);
        float d = ImLengthSqr(center - closest);
        if (d < best) { best = d; selected = i; }
    }
    return selected;
}
ImRect WorkArea(int monitor)
{
    const auto& m = ImGui::GetPlatformIO().Monitors;
    if (monitor >= 0 && monitor < m.Size && m[monitor].WorkSize.x > 0 && m[monitor].WorkSize.y > 0)
        return ImRect(m[monitor].WorkPos, m[monitor].WorkPos + m[monitor].WorkSize);
    const ImGuiViewport* v = ImGui::GetMainViewport();
    return ImRect(v->WorkPos, v->WorkPos + v->WorkSize);
}
ImGuiWindow* Native(const ManagedWindow& w)
{
    return ImGui::FindWindowByName(ManagedWindowName(w).c_str());
}
// A docked window whose dock tree lives on another monitor is restored on the MAIN monitor: its dock host window adopts the
// viewport of its first window, and a brand new window starts in the main viewport (stock ImGui avoids this because the ini
// settings of a window carry ViewportId / ViewportPos; managed windows opt out of the ini, see BeginManagedWindow). So for the
// frame that creates the window we hand it one-shot settings that name a viewport placed where the dock tree was saved.
// Windows of the same dock tree get the same ViewportId and therefore end up in the same platform window.
// Returns true when settings were seeded (the caller then drops NoSavedSettings for that one Begin).
bool SeedRestoreViewport(const ManagedWindow& w)
{
    ImGuiContext& g = *GImGui;
    if (!(g.IO.ConfigFlags & ImGuiConfigFlags_ViewportsEnable) || !w.placement.dock_id || Native(w))
        return false;
    ImGuiDockNode* node = ImGui::DockBuilderGetNode(w.placement.dock_id);
    if (!node)
        return false;
    ImGuiDockNode* root = ImGui::DockNodeGetRootNode(node);
    if (!root || root->IsDockSpace())
        return false; // application dockspaces are laid out by the host, inside the main viewport
    const ImGuiViewport* main = ImGui::GetMainViewport();
    const ImRect main_rect(main->Pos, main->Pos + main->Size);
    const ImVec2 center = root->Pos + root->Size * 0.5f;
    if (main_rect.Contains(center))
        return false; // the tree is on the main monitor: nothing to do
    if (std::abs(root->Pos.x) > 30000.0f || std::abs(root->Pos.y) > 30000.0f || std::abs(w.placement.position.x) > 30000.0f)
        return false; // does not fit the 16 bit settings fields
    const std::string name = ManagedWindowName(w);
    ImGuiWindowSettings* s = ImGui::FindWindowSettingsByID(ImHashStr(name.c_str()));
    if (!s)
        s = ImGui::CreateNewWindowSettings(name.c_str());
    const ImGuiID root_id = root->ID;
    s->ViewportPos = ImVec2ih(root->Pos);
    s->ViewportId = ImHashData(&root_id, sizeof(root_id), 0x5356) | 1u;
    s->Pos = ImVec2ih(w.placement.position - root->Pos);
    s->Size = ImVec2ih(w.placement.size);
    s->DockId = 0;       // the dock slot is applied by SetNextWindowDockID
    s->DockOrder = -1;
    s->Collapsed = false;
    s->IsChild = false;
    s->WantApply = true;
    s->WantDelete = false;
    return true;
}
ManagedWindow* Registered(WindowRegistry& registry, ImGuiWindow* native)
{
    if (!native) return nullptr;
    for (auto& w : registry.windows)
        if (ImHashStr(ManagedWindowName(w).c_str()) == native->ID)
            return &w;
    return nullptr;
}
void Capture(ManagedWindow& w)
{
    if (w.state == WindowState::Closed || w.state == WindowState::Minimized || w.apply_placement)
        return;
    if (ImGuiWindow* native = Native(w))
    {
        w.placement.position = native->Pos;
        w.placement.size = native->SizeFull;
        w.placement.dock_id = native->DockId;
        w.placement.tab_order = native->DockOrder;
        if (native->DockNode && native->DockNode->TabBar)
            if (auto* tab = ImGui::TabBarFindTabByID(native->DockNode->TabBar, native->TabId))
                w.placement.tab_order = ImGui::TabBarGetTabOrder(native->DockNode->TabBar, tab);
        w.placement.monitor = MonitorFor(w.placement);
    }
}
bool Reserved(ImGuiContext*, ImGuiID id, void* user)
{
    auto* runtime = static_cast<WindowRuntime*>(user);
    if (!runtime || !runtime->registry) return false;
    for (const auto& w : runtime->registry->windows)
    {
        if (w.state == WindowState::Closed) continue;
        ImGuiID reserved_ids[] = {
            w.state == WindowState::Minimized ? w.minimize_restore.dock_id : 0,
            (w.state == WindowState::Maximized || (w.state == WindowState::Minimized && w.before_minimize == WindowState::Maximized))
                ? w.normal_restore.dock_id : 0 };
        for (ImGuiID reserved : reserved_ids)
        {
            if (reserved && reserved == id) return true;
            for (auto* n = ImGui::DockBuilderGetNode(reserved); n; n = n->ParentNode)
                if (n->ID == id) return true;
        }
    }
    return false;
}
float TitleControls(ImGuiContext* ctx, ImGuiWindow* native, const ImRect& rect, bool draw, void* user)
{
    auto& runtime = *static_cast<WindowRuntime*>(user);
    ManagedWindow* w = runtime.registry ? Registered(*runtime.registry, native) : nullptr;
    if (!w || w->state == WindowState::Closed || w->state == WindowState::Minimized)
        return 0;
    float side = ctx->FontSize;
    float step = side + ctx->Style.ItemInnerSpacing.x;
    float width = step * 3.0f;
    if (!draw) return width;
    // The core calls this in the dock host/current window, not necessarily the target.
    ImGuiWindow* host = ctx->CurrentWindow;
    host->DrawList->PushClipRect(rect.Min, rect.Max, false);
    const char* labels[] = { "_", w->state == WindowState::Maximized ? "][": "[]", "x" };
    const WindowAction actions[] = { WindowAction::Minimize, WindowAction::ToggleMaximize, WindowAction::Close };
    for (int i = 0; i < 3; ++i)
    {
        ImVec2 pos(rect.Max.x - ctx->Style.FramePadding.x - width + step * i, rect.Min.y + ctx->Style.FramePadding.y);
        ImRect bb(pos, pos + ImVec2(side, side));
        ImGuiID id = ImHashData(&i, sizeof(i), ImHashStr("#SV_CONTROL", 0, native->ID));
        ImGui::KeepAliveID(id);
        bool hovered = false, held = false;
        if (ImGui::ButtonBehavior(bb, id, &hovered, &held, ImGuiButtonFlags_PressedOnClickRelease))
            RequestWindowAction(runtime, w->id, actions[i]);
        if (hovered || held)
            host->DrawList->AddRectFilled(bb.Min, bb.Max, ImGui::GetColorU32(held ? ImGuiCol_ButtonActive : ImGuiCol_ButtonHovered), 2.0f);
        ImVec2 text = ImGui::CalcTextSize(labels[i]);
        host->DrawList->AddText(pos + (ImVec2(side, side) - text) * 0.5f, ImGui::GetColorU32(ImGuiCol_Text), labels[i]);
        if (hovered)
            ImGui::SetTooltip(Tooltips::Core::TextFormat, i == 0 ? Tooltips::Minimize : i == 1 ? (w->state == WindowState::Maximized ? Tooltips::Restore : Tooltips::Maximize) : Tooltips::Close);
    }
    host->DrawList->PopClipRect();
    return width;
}
void CaptureLayout(WindowRegistry& registry)
{
    std::set<ImGuiID> roots;
    for (const auto& w : registry.windows)
    {
        if (w.state == WindowState::Closed) continue;
        ImGuiID ids[] = { w.placement.dock_id, w.normal_restore.dock_id, w.minimize_restore.dock_id };
        for (ImGuiID id : ids)
            if (auto* node = ImGui::DockBuilderGetNode(id))
                roots.insert(ImGui::DockNodeGetRootNode(node)->ID);
    }
    std::vector<WindowDockSlot> result;
    const auto& nodes = GImGui->DockContext.Nodes.Data;
    for (const auto& entry : nodes)
    {
        auto* n = static_cast<ImGuiDockNode*>(entry.val_p);
        if (!n || !roots.count(ImGui::DockNodeGetRootNode(n)->ID)) continue;
        WindowDockSlot s;
        s.id = n->ID; s.parent = n->ParentNode ? n->ParentNode->ID : 0;
        s.child0 = n->ChildNodes[0] ? n->ChildNodes[0]->ID : 0;
        s.child1 = n->ChildNodes[1] ? n->ChildNodes[1]->ID : 0;
        s.position = n->Pos; s.size = n->Size; s.size_ref = n->SizeRef;
        s.split_axis = n->SplitAxis; s.flags = n->LocalFlags & ImGuiDockNodeFlags_SavedFlagsMask_;
        result.push_back(s);
    }
    registry.dock_layout = std::move(result);
}
void UpdateMaximizedDockHosts(const WindowRegistry& registry)
{
    std::set<ImGuiID> updated;
    for (const auto& w : registry.windows)
    {
        if (w.state != WindowState::Maximized) continue;
        auto* native = Native(w);
        auto* node = native ? native->DockNode : nullptr;
        if (!node && w.apply_placement)
            node = ImGui::DockBuilderGetNode(w.placement.dock_id);
        if (!node) continue;
        auto* root = ImGui::DockNodeGetRootNode(node);
        // Explicit application dockspaces own their geometry. Only automatic
        // floating hosts inherit the maximized window's work-area placement.
        if (root->IsDockSpace() || !updated.insert(root->ID).second) continue;
        const ImRect work = WorkArea(w.placement.monitor);
        ImGui::DockBuilderSetNodePos(root->ID, work.Min);
        ImGui::DockBuilderSetNodeSize(root->ID, work.GetSize());
    }
}
void ApplyLayout(WindowRegistry& registry)
{
    // Restore entire absent trees only. Grafting a serialized child onto an existing
    // host tree could alias a live node owned by a different parent.
    std::unordered_map<ImGuiID, const WindowDockSlot*> slots;
    for (const auto& s : registry.dock_layout) slots[s.id] = &s;
    auto root_of = [&](ImGuiID id)
    {
        while (slots.count(id) && slots[id]->parent) id = slots[id]->parent;
        return id;
    };
    std::set<ImGuiID> occupied_roots;
    for (const auto& s : registry.dock_layout)
        if (ImGui::DockBuilderGetNode(s.id)) occupied_roots.insert(root_of(s.id));
    std::set<ImGuiID> added;
    for (const auto& s : registry.dock_layout)
        if (!occupied_roots.count(root_of(s.id)))
        {
            ImGui::DockBuilderAddNode(s.id, s.flags & ~ImGuiDockNodeFlags_DockSpace);
            auto* n = ImGui::DockBuilderGetNode(s.id);
            n->SetLocalFlags(s.flags);
            n->Pos = s.position; n->Size = s.size; n->SizeRef = s.size_ref;
            n->SplitAxis = static_cast<ImGuiAxis>(s.split_axis);
            added.insert(s.id);
        }
    for (const auto& s : registry.dock_layout)
        if (added.count(s.id))
        {
            auto* n = ImGui::DockBuilderGetNode(s.id);
            auto* parent = ImGui::DockBuilderGetNode(s.parent);
            n->ParentNode = parent;
            n->ChildNodes[0] = ImGui::DockBuilderGetNode(s.child0);
            n->ChildNodes[1] = ImGui::DockBuilderGetNode(s.child1);
        }
    registry.apply_layout = false;
}
void ClearDockReference(ManagedWindow& w, bool preserve)
{
    if (auto* n = Native(w))
    {
        ImGui::DockContextProcessUndockWindow(GImGui, n, !preserve);
        if (auto* settings = ImGui::FindWindowSettingsByID(n->ID))
        {
            settings->DockId = 0;
            settings->WantDelete = true;
        }
    }
}
void ApplyAction(WindowRegistry& registry, ManagedWindow& w, WindowAction action)
{
    if (action == WindowAction::Close)
    {
        ImGuiID old[] = { w.placement.dock_id, w.normal_restore.dock_id, w.minimize_restore.dock_id };
        w.state = WindowState::Closed;
        ClearDockReference(w, false);
        w.placement.dock_id = w.normal_restore.dock_id = w.minimize_restore.dock_id = 0;
        for (ImGuiID id : old)
            if (auto* node = ImGui::DockBuilderGetNode(id))
                if (node->IsLeafNode() && node->Windows.empty() && !node->IsCentralNode() && !node->IsDockSpace()
                    && !Reserved(GImGui, id, GImGui->WindowTitleControlsUserData)
                    && !(node->ParentNode && Reserved(GImGui, node->ParentNode->ID, GImGui->WindowTitleControlsUserData)))
                    ImGui::DockBuilderRemoveNode(id);
        return;
    }
    if (action == WindowAction::Reopen)
    {
        if (w.state == WindowState::Closed) { w.state = WindowState::Normal; w.apply_placement = true; }
        return;
    }
    if (w.state == WindowState::Closed) return;
    if (action == WindowAction::Minimize)
    {
        if (w.state == WindowState::Minimized) return;
        w.before_minimize = w.state;
        w.minimize_restore = w.placement;
        w.state = WindowState::Minimized; // reserve before undocking
        w.tray_order = registry.next_tray_order++;
        ClearDockReference(w, true);
        return;
    }
    if (action == WindowAction::Restore && w.state == WindowState::Minimized)
    {
        w.state = w.before_minimize;
        w.placement = w.minimize_restore;
        w.apply_placement = true;
        return;
    }
    if (action == WindowAction::ToggleMaximize && w.state == WindowState::Minimized)
    {
        w.state = w.before_minimize;
        w.placement = w.minimize_restore;
    }
    if (w.state == WindowState::Minimized) return;
    if (w.state == WindowState::Maximized)
    {
        // Other windows may have joined the maximized host. Restore only this
        // window, leaving its new dock peers and the original restore slot intact.
        ClearDockReference(w, false);
        w.state = WindowState::Normal;
        w.placement = w.normal_restore;
        w.apply_placement = true;
    }
    else if (action == WindowAction::ToggleMaximize)
    {
        w.normal_restore = w.placement;
        w.state = WindowState::Maximized;
        ClearDockReference(w, true);
        ImRect work = WorkArea(w.placement.monitor);
        w.placement.position = work.Min;
        w.placement.size = work.GetSize();
        w.placement.dock_id = 0;
        w.apply_placement = true;
    }
}
void WritePlacement(std::ostream& o, const WindowPlacement& p)
{
    o << p.position.x << ' ' << p.position.y << ' ' << p.size.x << ' ' << p.size.y << ' '
      << p.dock_id << ' ' << p.tab_order << ' ' << p.monitor << ' ';
}
bool ReadPlacement(std::istream& in, WindowPlacement& p)
{
    return bool(in >> p.position.x >> p.position.y >> p.size.x >> p.size.y >> p.dock_id >> p.tab_order >> p.monitor)
        && ValidPlacement(p);
}
}
bool WindowRegistry::Register(std::uint64_t id, const char* title, WindowPlacement initial)
{
    if (!id || !title || Find(id) || !ValidPlacement(initial)) return false;
    ManagedWindow w;
    w.id = id; w.title = title; w.placement = w.normal_restore = w.minimize_restore = initial;
    windows.push_back(std::move(w));
    return true;
}
ManagedWindow* WindowRegistry::Find(std::uint64_t id)
{
    for (auto& w : windows) if (w.id == id) return &w;
    return nullptr;
}
const ManagedWindow* WindowRegistry::Find(std::uint64_t id) const
{
    for (const auto& w : windows) if (w.id == id) return &w;
    return nullptr;
}
bool WindowRegistry::Unregister(std::uint64_t id)
{
    auto i = std::find_if(windows.begin(), windows.end(), [id](const ManagedWindow& w) { return w.id == id; });
    if (i == windows.end()) return false;
    windows.erase(i);
    return true;
}
std::string ManagedWindowName(const ManagedWindow& window)
{
    std::ostringstream name;
    name.imbue(std::locale::classic());
    // Strip user-provided ### suffix: labels can never override the stable identity.
    name << window.title.substr(0, window.title.find("##")) << "###SV_Window_" << std::hex << window.id;
    return name.str();
}
WindowRuntime::~WindowRuntime()
{
    if (ImGui::GetCurrentContext() == context) DetachManagedWindows(*this);
}
void RequestWindowAction(WindowRuntime& runtime, std::uint64_t id, WindowAction action)
{
    runtime.requests.push_back({ id, action });
}
void DetachManagedWindows(WindowRuntime& runtime)
{
    if (runtime.context && runtime.context->WindowTitleControlsUserData == &runtime)
    {
        runtime.context->WindowTitleControls = nullptr;
        runtime.context->DockNodeIsReserved = nullptr;
        runtime.context->WindowTitleControlsUserData = nullptr;
    }
    runtime.context = nullptr;
    runtime.registry = nullptr;
}
void UpdateManagedWindows(WindowRegistry& registry, WindowRuntime& runtime)
{
    IM_ASSERT(ImGui::GetCurrentContext() && !GImGui->WithinFrameScope);
    IM_ASSERT(!runtime.context || runtime.context == GImGui);
    IM_ASSERT(!GImGui->WindowTitleControlsUserData || GImGui->WindowTitleControlsUserData == &runtime);
    // NewFrame normally loads stock ini data lazily. Its docking ReadInit clears
    // all nodes, including a managed tree applied here just before that frame.
    // Finish stock initialization first; managed snapshots then restore last.
    if (!GImGui->SettingsLoaded)
    {
        if (GImGui->IO.IniFilename)
            ImGui::LoadIniSettingsFromDisk(GImGui->IO.IniFilename);
        // A missing/empty file (or disabled ini) does not set SettingsLoaded.
        if (!GImGui->SettingsLoaded)
            ImGui::LoadIniSettingsFromMemory("");
    }
    runtime.context = GImGui; runtime.registry = &registry;
    GImGui->WindowTitleControls = TitleControls;
    GImGui->DockNodeIsReserved = Reserved;
    GImGui->WindowTitleControlsUserData = &runtime;
    if (registry.apply_layout) ApplyLayout(registry);
    for (const auto& w : registry.windows)
        if (auto* settings = ImGui::FindWindowSettingsByID(ImHashStr(ManagedWindowName(w).c_str())))
        {
            settings->DockId = 0;
            settings->WantDelete = true;
        }
    // Loading a snapshot can hide/close a window which is still attached in the live context.
    for (auto& w : registry.windows)
        if (auto* native = Native(w))
            if (w.state == WindowState::Closed || w.state == WindowState::Minimized
                || (w.state == WindowState::Maximized && w.apply_placement && native->DockId != w.placement.dock_id))
                if (native->DockNode || (w.state == WindowState::Closed && native->DockId))
                    ClearDockReference(w, w.state != WindowState::Closed);
    for (auto& w : registry.windows) Capture(w);
    CaptureLayout(registry);
    std::vector<WindowRequest> requests;
    requests.swap(runtime.requests);
    for (const auto& request : requests)
        if (auto* w = registry.Find(request.id)) ApplyAction(registry, *w, request.action);
    // Must run before NewFrame builds automatic dock hosts and their split layout.
    UpdateMaximizedDockHosts(registry);
    CaptureLayout(registry);
}
bool BeginManagedWindow(WindowRegistry& registry, WindowRuntime& runtime, std::uint64_t id, ImGuiWindowFlags flags)
{
    IM_ASSERT(runtime.registry == &registry && runtime.context == GImGui);
    if (!GImGui || runtime.registry != &registry || runtime.context != GImGui) return false;
    ManagedWindow* w = registry.Find(id);
    if (!w || w->state == WindowState::Minimized || w->state == WindowState::Closed)
        return false;
    if (w->state == WindowState::Maximized)
    {
        auto* native = Native(*w);
        const bool docked = (native && native->DockNode) || (w->apply_placement && w->placement.dock_id);
        if (!docked)
        {
            const ImRect work = WorkArea(w->placement.monitor);
            w->placement.position = work.Min; w->placement.size = work.GetSize();
            ImGui::SetNextWindowPos(work.Min);
            ImGui::SetNextWindowSize(work.GetSize());
        }
        if (w->apply_placement)
        {
            w->restore_tab_pending = true;
            ImGui::SetNextWindowDockID(w->placement.dock_id);
            if (w->placement.dock_id) GImGui->NextWindowData.PosUndock = false;
            if (native) native->DockOrder = static_cast<short>(w->placement.tab_order);
        }
        flags &= ~ImGuiWindowFlags_AlwaysAutoResize;
        flags |= ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize;
    }
    else if (w->apply_placement)
    {
        w->restore_tab_pending = true;
        ImGui::SetNextWindowPos(w->placement.position);
        ImGui::SetNextWindowSize(w->placement.size);
        ImGui::SetNextWindowDockID(w->placement.dock_id);
        if (w->placement.dock_id) GImGui->NextWindowData.PosUndock = false;
        if (auto* n = Native(*w)) n->DockOrder = static_cast<short>(w->placement.tab_order);
    }
    ImGui::SetNextWindowCollapsed(false);
    // First frame of a window restored into a dock tree on another monitor: let ImGui read the viewport seed (see above)
    const bool seeded = w->apply_placement && SeedRestoreViewport(*w);
    bool visible = ImGui::Begin(ManagedWindowName(*w).c_str(), nullptr,
        (flags & ~ImGuiWindowFlags_NoTitleBar) | ImGuiWindowFlags_NoCollapse | (seeded ? 0 : ImGuiWindowFlags_NoSavedSettings));
    ImGuiWindow* native = ImGui::GetCurrentWindow();
    if (w->restore_tab_pending)
        native->DockOrder = static_cast<short>(w->placement.tab_order);
    if (w->restore_tab_pending && native->DockNode && native->DockNode->TabBar)
    {
        auto* bar = native->DockNode->TabBar;
        if (auto* tab = ImGui::TabBarFindTabByID(bar, native->TabId))
        {
            int current = ImGui::TabBarGetTabOrder(bar, tab);
            int target = ImClamp(w->placement.tab_order, 0, bar->Tabs.Size - 1);
            if (w->placement.tab_order >= 0 && current != target)
            {
                ImGuiTabItem copy = *tab;
                bar->Tabs.erase(bar->Tabs.Data + current);
                bar->Tabs.insert(bar->Tabs.Data + target, copy);
            }
            bar->NextSelectedTabId = native->TabId;
            w->restore_tab_pending = false;
        }
    }
    w->apply_placement = false;
    Capture(*w);
    if (!visible) ImGui::End();
    return visible;
}
void EndManagedWindow() { ImGui::End(); }
void DrawMinimizedWindowTrays(WindowRegistry& registry, WindowRuntime& runtime, float width)
{
    if (!std::isfinite(width) || width <= 0) return;
    const int monitors = ImMax(1, ImGui::GetPlatformIO().Monitors.Size);
    for (int monitor = 0; monitor < monitors; ++monitor)
    {
        std::vector<ManagedWindow*> items;
        for (auto& w : registry.windows)
            if (w.state == WindowState::Minimized && ImClamp(w.minimize_restore.monitor, 0, monitors - 1) == monitor)
                items.push_back(&w);
        if (items.empty()) continue;
        std::stable_sort(items.begin(), items.end(), [](const ManagedWindow* a, const ManagedWindow* b) { return a->tray_order > b->tray_order; });
        ImRect work = WorkArea(monitor);
        float height = ImMin(work.GetHeight(), ImGui::GetFrameHeightWithSpacing() * items.size() + ImGui::GetStyle().WindowPadding.y * 2);
        ImGui::SetNextWindowPos(ImVec2(work.Min.x, work.Max.y - height));
        ImGui::SetNextWindowSize(ImVec2(ImMin(width, work.GetWidth()), height));
        std::string name = "##SV_MinimizedTray_" + std::to_string(monitor);
        if (ImGui::Begin(name.c_str(), nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove
            | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoFocusOnAppearing))
            for (auto* w : items)
            {
                std::string label = w->title + "###Tray_" + std::to_string(w->id);
                if (ImGui::Button(label.c_str(), ImVec2(-1, 0)))
                    RequestWindowAction(runtime, w->id, WindowAction::Restore);
            }
        ImGui::End();
    }
}
std::string SaveWindowState(WindowRegistry& registry)
{
    if (GImGui && GImGui->WindowTitleControls == TitleControls && GImGui->WindowTitleControlsUserData)
    {
        auto* runtime = static_cast<WindowRuntime*>(GImGui->WindowTitleControlsUserData);
        if (runtime->registry == &registry && !registry.apply_layout)
        {
            for (auto& w : registry.windows) Capture(w);
            CaptureLayout(registry);
        }
    }
    return SaveWindowState(static_cast<const WindowRegistry&>(registry));
}
std::string SaveWindowState(const WindowRegistry& registry)
{
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out << std::setprecision(std::numeric_limits<float>::max_digits10);
    std::size_t count = 0;
    for (const auto& w : registry.windows) if (w.state != WindowState::Closed) ++count;
    out << "SVWINDOWS 1 " << count << '\n';
    std::set<ImGuiID> needed;
    for (const auto& w : registry.windows)
    {
        if (w.state == WindowState::Closed) continue;
        out << w.id << ' ' << int(w.state) << ' ' << int(w.before_minimize) << ' ' << w.tray_order << ' ';
        WritePlacement(out, w.placement); WritePlacement(out, w.normal_restore); WritePlacement(out, w.minimize_restore);
        out << '\n';
        if (w.placement.dock_id) needed.insert(w.placement.dock_id);
        if (w.state == WindowState::Maximized || (w.state == WindowState::Minimized && w.before_minimize == WindowState::Maximized))
            if (w.normal_restore.dock_id) needed.insert(w.normal_restore.dock_id);
        if (w.state == WindowState::Minimized && w.minimize_restore.dock_id) needed.insert(w.minimize_restore.dock_id);
    }
    // Preserve required ancestors and structural siblings, never unrelated window references.
    bool changed = true;
    while (changed)
    {
        changed = false;
        for (const auto& s : registry.dock_layout)
            if (needed.count(s.id) || (s.parent && needed.count(s.parent)))
            {
                if (s.parent) changed |= needed.insert(s.parent).second;
                if (s.child0) changed |= needed.insert(s.child0).second;
                if (s.child1) changed |= needed.insert(s.child1).second;
            }
    }
    count = 0;
    for (const auto& s : registry.dock_layout) if (needed.count(s.id)) ++count;
    out << "DOCKS " << count << '\n';
    for (const auto& s : registry.dock_layout)
        if (needed.count(s.id))
            out << s.id << ' ' << s.parent << ' ' << s.child0 << ' ' << s.child1 << ' ' << s.position.x << ' ' << s.position.y
                << ' ' << s.size.x << ' ' << s.size.y << ' ' << s.size_ref.x << ' ' << s.size_ref.y
                << ' ' << s.split_axis << ' ' << s.flags << '\n';
    return out.str();
}
bool LoadWindowState(WindowRegistry& registry, const std::string& data, std::string* error)
{
    auto fail = [&](const char* reason) { if (error) *error = reason; return false; };
    if (data.size() > 8 * 1024 * 1024) return fail("Window state exceeds 8 MiB");
    std::istringstream in(data);
    in.imbue(std::locale::classic());
    std::string magic;
    int version;
    std::size_t count;
    if (!(in >> magic >> version >> count) || magic != "SVWINDOWS" || version != 1 || count > 10000)
        return fail("Invalid window state header");
    std::vector<ManagedWindow> loaded;
    std::set<std::uint64_t> ids;
    std::uint64_t next = 1;
    for (std::size_t i = 0; i < count; ++i)
    {
        ManagedWindow w;
        int state, before;
        if (!(in >> w.id >> state >> before >> w.tray_order) || !w.id || !ids.insert(w.id).second
            || state < 0 || state > 2 || before < 0 || before > 1 || w.tray_order == UINT64_MAX
            || !ReadPlacement(in, w.placement) || !ReadPlacement(in, w.normal_restore) || !ReadPlacement(in, w.minimize_restore))
            return fail("Invalid or duplicate window record");
        w.state = static_cast<WindowState>(state); w.before_minimize = static_cast<WindowState>(before);
        next = (std::max)(next, w.tray_order + 1);
        loaded.push_back(w);
    }
    if (!(in >> magic >> count) || magic != "DOCKS" || count > 10000) return fail("Invalid dock header");
    std::vector<WindowDockSlot> slots;
    std::unordered_map<ImGuiID, std::size_t> indices;
    for (std::size_t i = 0; i < count; ++i)
    {
        WindowDockSlot s;
        if (!(in >> s.id >> s.parent >> s.child0 >> s.child1 >> s.position.x >> s.position.y
            >> s.size.x >> s.size.y >> s.size_ref.x >> s.size_ref.y >> s.split_axis >> s.flags)
            || !s.id || indices.count(s.id) || s.id == s.parent || s.id == s.child0 || s.id == s.child1
            || bool(s.child0) != bool(s.child1) || (s.child0 && s.child0 == s.child1)
            || s.split_axis < -1 || s.split_axis > 1 || (bool(s.child0) != (s.split_axis != -1))
            || ((s.flags & ImGuiDockNodeFlags_DockSpace) && s.parent)
            || ((s.flags & ImGuiDockNodeFlags_CentralNode) && s.child0)
            || (s.flags & ~ImGuiDockNodeFlags_SavedFlagsMask_))
            return fail("Invalid dock record");
        WindowPlacement p; p.position = s.position; p.size = s.size;
        if (!ValidPlacement(p) || !std::isfinite(s.size_ref.x) || !std::isfinite(s.size_ref.y)
            || s.size_ref.x < 0 || s.size_ref.y < 0 || s.size_ref.x > 10000000 || s.size_ref.y > 10000000)
            return fail("Invalid dock geometry");
        indices[s.id] = slots.size(); slots.push_back(s);
    }
    std::set<ImGuiID> roots_with_central;
    for (const auto& s : slots)
    {
        if ((s.parent && !indices.count(s.parent)) || (s.child0 && (!indices.count(s.child0) || !indices.count(s.child1))))
            return fail("Dangling dock reference");
        if (s.child0 && (slots[indices[s.child0]].parent != s.id || slots[indices[s.child1]].parent != s.id))
            return fail("Inconsistent dock hierarchy");
        if (s.parent)
        {
            const auto& parent = slots[indices[s.parent]];
            if (parent.child0 != s.id && parent.child1 != s.id) return fail("Inconsistent dock parent");
        }
        std::set<ImGuiID> ancestors;
        ImGuiID id = s.id;
        while (id)
        {
            if (!ancestors.insert(id).second) return fail("Cyclic dock hierarchy");
            if (ancestors.size() > 128) return fail("Dock hierarchy exceeds 128 levels");
            id = slots[indices[id]].parent;
        }
        if (s.flags & ImGuiDockNodeFlags_CentralNode)
        {
            ImGuiID root = s.id;
            while (slots[indices[root]].parent) root = slots[indices[root]].parent;
            if (!roots_with_central.insert(root).second) return fail("Multiple central nodes in dock tree");
        }
    }
    in >> std::ws;
    if (!in.eof()) return fail("Trailing window state data");
    // Unknown application IDs cannot resurrect an unknown-only dock tree. Structural
    // siblings within a used root remain necessary to retain split geometry.
    std::set<ImGuiID> used_roots;
    for (auto& w : loaded)
    {
        WindowPlacement* placements[] = { &w.placement, &w.normal_restore, &w.minimize_restore };
        for (auto* p : placements)
        {
            if (!p->dock_id) continue;
            if (!indices.count(p->dock_id) || slots[indices[p->dock_id]].child0)
            {
                p->dock_id = 0; // Missing/non-leaf host slot: safe floating fallback.
                continue;
            }
            if (!registry.Find(w.id)) continue;
            ImGuiID root = p->dock_id;
            while (slots[indices[root]].parent) root = slots[indices[root]].parent;
            used_roots.insert(root);
        }
    }
    std::vector<WindowDockSlot> filtered_slots;
    for (const auto& s : slots)
    {
        ImGuiID root = s.id;
        while (slots[indices[root]].parent) root = slots[indices[root]].parent;
        if (used_roots.count(root)) filtered_slots.push_back(s);
    }
    // No changes to live state until the complete file is validated.
    for (auto& w : registry.windows)
    {
        auto record = std::find_if(loaded.begin(), loaded.end(), [&](const ManagedWindow& r) { return r.id == w.id; });
        if (record == loaded.end())
        {
            w.state = WindowState::Closed;
            w.placement.dock_id = w.normal_restore.dock_id = w.minimize_restore.dock_id = 0;
            continue;
        }
        std::string title = w.title;
        w = *record;
        w.title = std::move(title);
        w.apply_placement = true;
    }
    registry.next_tray_order = next;
    registry.dock_layout = std::move(filtered_slots);
    registry.apply_layout = true;
    if (error) error->clear();
    return true;
}
}