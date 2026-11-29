#include "sv_demo.h"
#include "sv_markdown.h"
#include "sv_windows.h"
#include "sv_controls.h"
#include <algorithm>
#include <fstream>
#include <iterator>
#include <memory>

namespace SvImGui
{
namespace
{
struct DemoRow
{
    Id id;
    std::string name, category, status;
};

// This is the example APPLICATION, not widget-owned storage. Applications can
// place these models in their own project/document lifetime instead.
struct DemoHost
{
    WindowRegistry windows;
    WindowRuntime window_runtime;
    MarkdownDocument document;
    MarkdownWidgetState markdown_state;
    MarkdownPolicy policy;
    MarkdownServices services;
    MarkdownActionRegistry actions;
    MarkdownImagePolicy image_policy;
    MarkdownId next_id = 1000;
    RichMd::Context* renderer = nullptr;
    ComboState combo;
    Id chosen = 1;
    std::vector<ComboItem> choices = {
        {1, "Alpha"}, {2, "Beta"}, {3, u8"Straße"}, {4, u8"Αθήνα"}, {5, u8"日本語"}
    };
    std::vector<TableColumn> columns = {{101, "Name"}, {102, "Category"}, {103, "Status"}};
    std::vector<DemoRow> rows = {
        {11, "Alpha", "Component", "Open"},
        {12, "Beta", "Component", "Complete"},
        {13, u8"Straße", "Document", "Open"},
        {14, u8"Αθήνα", "Location", "Open"},
        {15, u8"日本語", "Document", "Complete"},
        {16, "Duplicate name", "Document", "Open"},
        {17, "Duplicate name", "Component", "Complete"}
    };
    TableState table;
    std::string message;
    bool persist = true;
    bool layout_loaded = false;
    bool initial_placement_done = false;
};
std::unique_ptr<DemoHost> host;

void SaveDemoState()
{
    if (!host->persist)
        return;
    std::ofstream file("sv_windows.state", std::ios::binary | std::ios::trunc);
    const auto data = SaveWindowState(host->windows);
    if (file && file.write(data.data(), static_cast<std::streamsize>(data.size())))
        host->message = "Window layout saved.";
    else
        host->message = "Could not save window layout.";
}

void LoadDemoState()
{
    if (!host->persist)
        return;
    std::ifstream file("sv_windows.state", std::ios::binary | std::ios::ate);
    if (!file)
        return;
    const auto size = file.tellg();
    if (size < 0 || size > 4 * 1024 * 1024)
    {
        host->message = "Window state file exceeds the demo size limit.";
        return;
    }
    file.seekg(0);
    const std::string data((std::istreambuf_iterator<char>(file)), {});
    std::string error;
    host->layout_loaded = LoadWindowState(host->windows, data, &error);
    host->message = host->layout_loaded ?
        "Window layout loaded." : "Invalid saved layout: " + error;
}

DemoRow* FindRow(Id id)
{
    auto it = std::find_if(host->rows.begin(), host->rows.end(),
                          [id](const DemoRow& row) { return row.id == id; });
    return it == host->rows.end() ? nullptr : &*it;
}
}

void InitializeDemo(bool persist)
{
    IM_ASSERT(!host);
    host = std::make_unique<DemoHost>();
    host->persist = persist;
    host->renderer = RichMd::CreateContext();
    host->services.renderer = host->renderer;
    host->services.actions = &host->actions;
    host->services.images = &host->image_policy;
    host->actions["inspect"] = [](const std::string& id) {
        host->message = "Deferred object action: inspect, opaque ID = " + id;
    };
    InitializeMarkdown(host->document, 1,
        "# SV markdown\n\n"
        "One authoritative UTF-8 document, with **bold**, *italic*, ~~strike~~ and `inline code`.\n\n"
        "- [ ] Duplicate task\n- [X] Duplicate task\n  - [ ] Nested task\n\n"
        "## Links and objects\n\n"
        "[Dear ImGui](https://github.com/ocornut/imgui) and "
        "[inspect object](cmd://inspect?id=object%2F42).\n\n"
        "| Name | Value |\n| --- | --- |\n| UTF-8 | preserved |\n\n"
        "```cpp\n// Plain monospaced code, not markdown syntax highlighting.\nint value = 42;\n```\n\n"
        "---\n\n"
        "> A structured quote stays together across edits.\n",
        [] { return host->next_id++; });
    host->policy.mode = MarkdownMode::Editor;
    WindowPlacement markdown;
    markdown.position = ImVec2(20, 180);
    markdown.size = ImVec2(620, 570);
    host->windows.Register(1, "Markdown", markdown);
    WindowPlacement controls;
    controls.position = ImVec2(660, 180);
    controls.size = ImVec2(580, 570);
    host->windows.Register(2, "Filtered controls", controls);
    host->table.page_size = 5;
    LoadDemoState();
}

void DemoBeforeFrame()
{
    if (host)
        UpdateManagedWindows(host->windows, host->window_runtime);
}

void ShowDemo()
{
    if (!host)
        return;
    ImGui::DockSpaceOverViewport(0, nullptr, ImGuiDockNodeFlags_PassthruCentralNode);
    const ImVec2 origin = ImGui::GetMainViewport()->WorkPos;
    if (!host->initial_placement_done)
    {
        if (!host->layout_loaded)
            for (auto& window : host->windows.windows)
                for (auto* placement : {&window.placement, &window.normal_restore, &window.minimize_restore})
                {
                    placement->position.x += origin.x;
                    placement->position.y += origin.y;
                }
        host->initial_placement_done = true;
    }
    ImGui::SetNextWindowPos(ImVec2(origin.x + 20, origin.y + 20), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(810, 150), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("SV requirements demonstration"))
    {
        int mode = static_cast<int>(host->policy.mode);
        ImGui::RadioButton("Editor", &mode, 0);
        ImGui::SameLine();
        ImGui::RadioButton("Reduced edit", &mode, 1);
        ImGui::SameLine();
        ImGui::RadioButton("Render only", &mode, 2);
        host->policy.mode = static_cast<MarkdownMode>(mode);
        ImGui::Checkbox("Immutable", &host->policy.immutable);
        ImGui::SameLine();
        ImGui::Checkbox("Render-only task exception", &host->policy.renderOnlyTaskToggle);
        ImGui::SameLine();
        ImGui::Checkbox("Syntax highlights", &host->policy.automaticHighlight);
        for (const auto& window : host->windows.windows)
        {
            ImGui::PushID(static_cast<int>(window.id));
            if (ImGui::SmallButton(("Restore / reopen " + window.title).c_str()))
                RequestWindowAction(host->window_runtime, window.id,
                    window.state == WindowState::Closed ? WindowAction::Reopen : WindowAction::Restore);
            ImGui::PopID();
            ImGui::SameLine();
        }
        if (host->persist && ImGui::SmallButton("Save layout"))
            SaveDemoState();
        ImGui::TextWrapped("%s", host->message.empty() ?
            "Dock the panels together to exercise selected-tab window controls." : host->message.c_str());
    }
    ImGui::End();

    if (BeginManagedWindow(host->windows, host->window_runtime, 1))
    {
        MarkdownWidget(host->document, host->markdown_state, host->policy, host->services);
        EndManagedWindow();
    }
    if (BeginManagedWindow(host->windows, host->window_runtime, 2))
    {
        ImGui::TextUnformatted("Combo: arrows highlight; Enter/Tab commit; Escape/outside cancels.");
        FilteredCombo("Candidate", host->chosen, host->choices, host->combo);
        ImGui::Text("Committed stable ID: %llu", static_cast<unsigned long long>(host->chosen));
        ImGui::Separator();
        ImGui::TextWrapped("Filters: red + car - truck, blue (OR alternatives; AND/NOT terms). "
                           "Quote literal operators. Table arrows move cells; Ctrl selects rows; "
                           "Shift extends a range; Enter edits/commits.");
        TableModel model;
        model.rows = [] {
            std::vector<Id> ids;
            for (const auto& row : host->rows)
                ids.push_back(row.id);
            return ids;
        };
        model.text = [](Id id, Id column) -> std::string {
            const auto* row = FindRow(id);
            if (!row) return {};
            return column == 101 ? row->name : column == 102 ? row->category : row->status;
        };
        model.editable = [](Id, Id column) { return column != 102; };
        model.commit = [](Id id, Id column, const std::string& text) {
            auto* row = FindRow(id);
            if (!row || column == 102) return false;
            (column == 101 ? row->name : row->status) = text;
            return true;
        };
        TableOptions options;
        options.size = ImVec2(0, 260);
        DrawTable("Records", model, host->columns, host->table, options);
        ImGui::ColorEdit4("Text selection (context-wide)",
                         &ImGui::GetStyle().Colors[ImGuiCol_TextSelectedBg].x);
        EndManagedWindow();
    }
    DrawMinimizedWindowTrays(host->windows, host->window_runtime);
    // Handlers may mutate application objects, so dispatch after all widget iteration.
    DispatchMarkdownCommands(host->markdown_state.queuedCommands, host->actions);
}

void ShutdownDemo()
{
    if (!host)
        return;
    SaveDemoState();
    DetachManagedWindows(host->window_runtime);
    RichMd::DestroyContext(host->renderer);
    host.reset();
}
}
