#include "sv/sv_markdown.h"
#include "backends/imgui_impl_null.h"
#include <cstdio>

namespace
{
int failures = 0;
void Check(bool condition, const char* message)
{
    if (!condition)
    {
        std::fprintf(stderr, "FAIL: %s\n", message);
        ++failures;
    }
}
struct Session
{
    ImGuiContext* imgui = nullptr;
    RichMd::Context* renderer = nullptr;
    SvImGui::MarkdownDocument document;
    SvImGui::MarkdownWidgetState state;
    RichMd::RawRenderHooks outer_hooks;
    SvImGui::MarkdownId next_id = 100;
    ImU32 selection_color;
    ImVec2 origin;

    explicit Session(ImU32 color) : selection_color(color)
    {
        imgui = ImGui::CreateContext();
        ImGui::SetCurrentContext(imgui);
        ImGui::GetIO().IniFilename = nullptr;
        ImGui_ImplNull_Init();
        ImGui::GetStyle().Colors[ImGuiCol_TextSelectedBg] = ImGui::ColorConvertU32ToFloat4(color);
        renderer = RichMd::CreateContext();
        RichMd::SetCurrentContext(renderer);
        RichMd::SetRawRenderHooks(&outer_hooks);
        Check(SvImGui::InitializeMarkdown(document, 1, "Selectable text across contexts.",
                                         [this] { return next_id++; }), "initialize context document");
    }
    void Frame(int frame, RichMd::Context* previous)
    {
        ImGui::SetCurrentContext(imgui);
        auto& io = ImGui::GetIO();
        if (frame == 2)
        {
            io.AddMousePosEvent(origin.x + 1, origin.y + 8);
            io.AddMouseButtonEvent(0, true);
        }
        if (frame == 3)
            io.AddMousePosEvent(origin.x + 120, origin.y + 8);
        if (frame == 4)
            io.AddMouseButtonEvent(0, false);
        ImGui_ImplNull_NewFrame();
        ImGui::NewFrame();
        ImGui::SetNextWindowPos(ImVec2(10, 10));
        ImGui::SetNextWindowSize(ImVec2(640, 320));
        ImGui::Begin("Palette context");
        origin = ImGui::GetCursorScreenPos();
        SvImGui::MarkdownServices services;
        services.renderer = renderer;
        SvImGui::MarkdownPolicy policy;
        policy.immutable = true;
        RichMd::SetCurrentContext(previous);
        SvImGui::MarkdownWidget(document, state, policy, services);
        Check(RichMd::GetCurrentContext() == previous, "widget restores previous renderer context");
        RichMd::SetCurrentContext(renderer);
        Check(RichMd::SetRawRenderHooks(&outer_hooks) == &outer_hooks,
              "widget restores borrowed outer hook pointer");
        ImGui::End();
        ImGui::Render();
        ImGui_ImplNullRender_RenderDrawData(ImGui::GetDrawData());
        if (frame >= 5)
        {
            bool found = false;
            const auto* draw = ImGui::GetDrawData();
            for (int list = 0; list < draw->CmdListsCount; ++list)
                for (const auto& vertex : draw->CmdLists[list]->VtxBuffer)
                    found |= vertex.col == selection_color;
            Check(found, "rendered selection uses this ImGui context's TextSelectedBg");
        }
        Check(document.source == "Selectable text across contexts.", "selection cannot mutate document");
    }
    void Destroy()
    {
        ImGui::SetCurrentContext(imgui);
        RichMd::SetCurrentContext(renderer);
        RichMd::SetRawRenderHooks(nullptr);
        RichMd::DestroyContext(renderer);
        ImGui_ImplNull_Shutdown();
        ImGui::DestroyContext(imgui);
        imgui = nullptr;
    }
};
}

int main()
{
    Session first(IM_COL32(17, 199, 43, 255));
    Session second(IM_COL32(199, 17, 149, 255));
    for (int frame = 0; frame < 7; ++frame)
    {
        first.Frame(frame, second.renderer);
        second.Frame(frame, first.renderer);
    }
    first.Destroy();
    second.Destroy();
    if (!failures)
        std::puts("Interleaved context selection and borrowed-hook checks passed");
    return failures ? 1 : 0;
}
