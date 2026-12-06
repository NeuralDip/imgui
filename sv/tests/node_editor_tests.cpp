#include "imgui_node_editor.h"
#include "backends/imgui_impl_null.h"
#include <cstdio>

namespace ed = ax::NodeEditor;
int main()
{
    auto* context = ImGui::CreateContext();
    ImGui::GetIO().IniFilename = nullptr;
    ImGui::GetIO().LogFilename = nullptr;
    ImGui_ImplNull_Init();
    ed::Config config;
    config.SettingsFile = nullptr; // The application owns persistence.
    auto* editor = ed::CreateEditor(&config);
    if (!editor) return 1;
    ed::SetCurrentEditor(editor);
    for (int frame = 0; frame < 5; ++frame)
    {
        ImGui_ImplNull_NewFrame();
        ImGui::NewFrame();
        ImGui::SetNextWindowSize(ImVec2(700, 400));
        ImGui::Begin("Integrated node editor");
        ed::Begin("Canvas", ImVec2(600, 300));
        ed::BeginNode(ed::NodeId(1));
        ImGui::TextUnformatted("Source");
        ed::BeginPin(ed::PinId(11), ed::PinKind::Output);
        ImGui::TextUnformatted("Output");
        ed::EndPin();
        ed::EndNode();
        ed::BeginNode(ed::NodeId(2));
        ImGui::TextUnformatted("Destination");
        ed::BeginPin(ed::PinId(21), ed::PinKind::Input);
        ImGui::TextUnformatted("Input");
        ed::EndPin();
        ed::EndNode();
        if (frame == 0)
        {
            ed::SetNodePosition(ed::NodeId(1), ImVec2(30, 30));
            ed::SetNodePosition(ed::NodeId(2), ImVec2(300, 30));
        }
        ed::Link(ed::LinkId(100), ed::PinId(11), ed::PinId(21));
        ed::End();
        ImGui::End();
        ImGui::Render();
        ImGui_ImplNullRender_RenderDrawData(ImGui::GetDrawData());
    }
    const bool valid = ed::GetNodePosition(ed::NodeId(2)).x > ed::GetNodePosition(ed::NodeId(1)).x;
    ed::SetCurrentEditor(nullptr);
    ed::DestroyEditor(editor);
    ImGui_ImplNull_Shutdown();
    ImGui::DestroyContext(context);
    std::puts(valid ? "Integrated NodeEditor smoke test passed" : "NodeEditor placement failed");
    return valid ? 0 : 1;
}
