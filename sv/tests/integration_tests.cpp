#include "imgui.h"
#include "backends/imgui_impl_null.h"
#include "sv/sv_demo.h"
#include "sv/sv_markdown.h"
#include <cstdio>

int main()
{
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::GetIO().IniFilename = nullptr;
    ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    ImGui_ImplNullPlatform_Init();
    ImGui_ImplNullRender_Init();
    SvImGui::InitializeDemo(false);
    SvImGui::MarkdownDocument document;
    SvImGui::MarkdownWidgetState state;
    SvImGui::MarkdownId next_id = 500;
    const std::string source =
        "## Secondary context\r\n\r\n- [ ] Duplicate\r\n- [X] Duplicate\r\n\r\n"
        "| A | B |\r\n| --- | --- |\r\n| 1 | 2 |\r\n\r\n"
        "<span data-md-color='#FF8800'>Color</span>\r\n\r\n"
        "![Blocked remote image](https://example.invalid/image.png)\r\n\r\n"
        "```text\r\n**not markdown**\r\n```\r\n";
    if (!SvImGui::InitializeMarkdown(document, 42, source, [&] { return next_id++; }))
        return 1;
    auto* secondary_renderer = RichMd::CreateContext();
    SvImGui::MarkdownServices services;
    services.renderer = secondary_renderer;
    SvImGui::MarkdownImagePolicy images;
    services.images = &images; // Empty roots deny every asset.
    int image_calls = 0;
    services.image = [&](const SvImGui::MarkdownImageAsset&)
        -> std::optional<RichMd::MarkdownImage> { ++image_calls; return std::nullopt; };
    for (int frame = 0; frame < 30; ++frame)
    {
        ImGui_ImplNullPlatform_NewFrame();
        ImGui_ImplNullRender_NewFrame();
        SvImGui::DemoBeforeFrame();
        ImGui::NewFrame();
        SvImGui::ShowDemo();
        ImGui::SetNextWindowPos(ImVec2(30, 30), ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(600, 600), ImGuiCond_Always);
        ImGui::Begin("Secondary renderer");
        SvImGui::MarkdownPolicy policy;
        policy.mode = static_cast<SvImGui::MarkdownMode>(frame % 3);
        policy.immutable = frame % 2 != 0;
        SvImGui::MarkdownWidget(document, state, policy, services);
        ImGui::End();
        ImGui::Render();
        if (!ImGui::GetDrawData() || !ImGui::GetDrawData()->Valid)
        {
            std::fprintf(stderr, "Missing draw data at frame %d\n", frame);
            return 1;
        }
    }
    if (document.source != source || image_calls != 0)
    {
        std::fprintf(stderr, "Render-only frames mutated source or bypassed image policy\n");
        return 1;
    }
    RichMd::DestroyContext(secondary_renderer);
    SvImGui::ShutdownDemo();
    ImGui_ImplNullRender_Shutdown();
    ImGui_ImplNullPlatform_Shutdown();
    ImGui::DestroyContext();
    std::puts("SV host integration: 30 frames passed");
    return 0;
}
