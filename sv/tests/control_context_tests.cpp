#include "sv/sv_context.h"
#include "sv/sv_tooltips.h"
#include "imgui_internal.h"
#include "backends/imgui_impl_null.h"
#include <cstdio>
#include <cstring>
#include <stdexcept>

namespace
{
int failures = 0;
#define CHECK(x) do { if (!(x)) { ++failures; std::fprintf(stderr, "%d: %s\n", __LINE__, #x); } } while (false)
struct Session
{
    ImGuiContext* context = ImGui::CreateContext();
    ImVec2 button, entries[3];
    SvImGui::ControlContext control{u8"cafe42-日本語", u8"[猫](cmd://inspect?id=42)"};
    std::string clipboard, feedback;
    bool disabled = false, custom = false;
    Session()
    {
        ImGui::SetCurrentContext(context);
        ImGui::GetIO().IniFilename = nullptr;
        ImGui::GetIO().LogFilename = nullptr;
        ImGui_ImplNull_Init();
        auto& platform = ImGui::GetPlatformIO();
        platform.Platform_ClipboardUserData = this;
        platform.Platform_SetClipboardTextFn = [](ImGuiContext* ctx, const char* text) {
            static_cast<Session*>(ctx->PlatformIO.Platform_ClipboardUserData)->clipboard = text;
        };
        platform.Platform_GetClipboardTextFn = [](ImGuiContext* ctx) {
            return static_cast<Session*>(ctx->PlatformIO.Platform_ClipboardUserData)->clipboard.c_str();
        };
    }
    ~Session()
    {
        ImGui::SetCurrentContext(context);
        ImGui_ImplNull_Shutdown();
        ImGui::DestroyContext(context);
    }
    void Frame()
    {
        ImGui::SetCurrentContext(context);
        ImGui_ImplNull_NewFrame();
        ImGui::NewFrame();
        ImGui::SetNextWindowPos(ImVec2(10, 10));
        ImGui::SetNextWindowSize(ImVec2(500, 400));
        ImGui::Begin("Context test", nullptr, ImGuiWindowFlags_NoSavedSettings);
        ImGui::BeginDisabled(disabled);
        ImGui::Button("Stock widget", ImVec2(180, 40));
        const auto min = ImGui::GetItemRectMin(), max = ImGui::GetItemRectMax();
        button = ImVec2(min.x + 30, min.y + 20);
        if (custom) SvImGui::RegisterControlRect(control, min, max);
        else SvImGui::RegisterLastControl(control);
        ImGui::EndDisabled();
        // Enclosing surface must not replace a registered child target.
        SvImGui::RegisterControlRect({"parent", "parent command"}, min, max);
        SvImGui::DrawControlContextMenu();
        ImGui::End();
        ImGui::Render();
        ImGui_ImplNullRender_RenderDrawData(ImGui::GetDrawData());
        for (auto* w : context->Windows)
            if (w->Active && (w->Flags & ImGuiWindowFlags_Popup))
                for (int i = 0; i < 3; ++i)
                    entries[i] = ImVec2(w->Pos.x + 40,
                        w->Pos.y + w->WindowPadding.y +
                        (ImGui::GetTextLineHeightWithSpacing()) * (i + .5f));
    }
    void Click(ImVec2 pos, int mouse)
    {
        ImGui::SetCurrentContext(context);
        ImGui::GetIO().AddMousePosEvent(pos.x, pos.y); Frame();
        ImGui::GetIO().AddMouseButtonEvent(mouse, true); Frame();
        ImGui::GetIO().AddMouseButtonEvent(mouse, false); Frame();
        Frame();
    }
    bool Popup() const
    {
        for (auto* w : context->Windows)
            if (w->Active && !w->Hidden && (w->Flags & ImGuiWindowFlags_Popup)) return true;
        return false;
    }
};
}
int main()
{
    CHECK(SvImGui::HashControlPath("hello") == "a430d84680aabd0b");
    CHECK(SvImGui::HashControlPath("one") != SvImGui::HashControlPath("two"));
    Session session;
    session.Frame(); session.Frame();
    session.Click(session.button, 1);
    CHECK(session.Popup());
    session.Click(session.entries[1], 0);
    CHECK(session.clipboard == session.control.hash);
    session.Click(session.button, 1);
    session.Click(session.entries[2], 0);
    CHECK(session.clipboard == session.control.markdown_command);
    session.Click(session.button, 1);
    session.Click(session.entries[0], 0);
    CHECK(session.feedback.empty()); // Never invoke callbacks during traversal.
    {
        Session other;
        other.Frame();
        SvImGui::DispatchControlFeedback([&](const std::string&) { ++failures; });
    }
    ImGui::SetCurrentContext(session.context);
    SvImGui::DispatchControlFeedback([&](const std::string& id) { session.feedback = id; });
    CHECK(session.feedback == session.control.hash);
    SvImGui::DispatchControlFeedback([&](const std::string&) { ++failures; });
    session.disabled = true;
    session.Frame();
    session.Click(session.button, 1);
    CHECK(session.Popup());
    session.Click(session.entries[1], 0);
    CHECK(session.clipboard == session.control.hash);
    session.disabled = false;
    session.custom = true;
    session.Frame();
    session.Click(session.button, 1);
    CHECK(session.Popup());
    session.Click(session.entries[2], 0);
    CHECK(session.clipboard == session.control.markdown_command);
    CHECK(SvImGui::Tooltips::Quarter("Project", "100% {project}\r\nhidden") == "Project: 100% {project}");
    CHECK(SvImGui::Tooltips::Object("Label", "Details") == "Label\nDetails");
    CHECK(SvImGui::Tooltips::Object("Label", "Label") == "Label");
    std::printf("Control context: %d failures\n", failures);
    return failures ? 1 : 0;
}
