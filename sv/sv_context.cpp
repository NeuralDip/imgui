#include "sv_context.h"
#include "imgui_internal.h"
#include <cstdint>
#include <cstdio>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

namespace SvImGui
{
namespace
{
struct Runtime
{
    ControlContext target;
    int request_frame = -1;
    bool open = false;
    std::vector<std::string> feedback;
};
void Shutdown(ImGuiContext*, ImGuiContextHook* hook)
{
    delete static_cast<Runtime*>(hook->UserData);
}
Runtime& State()
{
    auto* context = ImGui::GetCurrentContext();
    for (auto& hook : context->Hooks)
        if (hook.Type == ImGuiContextHookType_Shutdown && hook.Callback == Shutdown)
            return *static_cast<Runtime*>(hook.UserData);
    auto state = std::make_unique<Runtime>();
    ImGuiContextHook hook;
    hook.Type = ImGuiContextHookType_Shutdown;
    hook.Callback = Shutdown;
    hook.UserData = state.get();
    ImGui::AddContextHook(context, &hook);
    return *state.release();
}
void Register(const ControlContext& control, bool hovered)
{
    if (control.hash.empty() || control.hash.find('\0') != std::string::npos ||
        control.markdown_command.find('\0') != std::string::npos)
        throw std::invalid_argument("Control hash must be nonempty; clipboard text cannot contain NUL");
    if (!hovered || !ImGui::IsMouseReleased(ImGuiMouseButton_Right)) return;
    auto& state = State();
    if (state.request_frame == ImGui::GetFrameCount()) return;
    state.target = control;
    state.request_frame = ImGui::GetFrameCount();
    state.open = true;
}
}
std::string HashControlPath(std::string_view path)
{
    std::uint64_t hash = 14695981039346656037ull;
    for (const unsigned char byte : path)
    {
        hash ^= byte;
        hash *= 1099511628211ull;
    }
    char buffer[17];
    std::snprintf(buffer, sizeof(buffer), "%016llx", static_cast<unsigned long long>(hash));
    return buffer;
}
void RegisterLastControl(const ControlContext& control)
{
    Register(control, ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled));
}
void RegisterControlRect(const ControlContext& control, ImVec2 min, ImVec2 max)
{
    Register(control, ImGui::IsWindowHovered() && ImGui::IsMouseHoveringRect(min, max));
}
void DrawControlContextMenu()
{
    auto& state = State();
    const ImGuiID popup = ImHashStr("SvImGui.ControlContextMenu");
    if (state.open)
    {
        ImGui::OpenPopupEx(popup, ImGuiPopupFlags_None);
        state.open = false;
    }
    if (!ImGui::BeginPopupEx(popup, ImGuiWindowFlags_AlwaysAutoResize |
                            ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoSavedSettings)) return;
    if (ImGui::MenuItem("Send Feedback"))
        state.feedback.push_back(state.target.hash);
    if (ImGui::MenuItem("Copy Hash"))
        ImGui::SetClipboardText(state.target.hash.c_str());
    if (ImGui::MenuItem("Copy .md command"))
        ImGui::SetClipboardText(state.target.markdown_command.c_str());
    ImGui::EndPopup();
}
void DispatchControlFeedback(const std::function<void(const std::string&)>& callback)
{
    auto& state = State();
    auto pending = std::move(state.feedback);
    state.feedback.clear();
    if (callback)
        for (const auto& hash : pending) callback(hash);
}
}
