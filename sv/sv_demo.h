// Optional example integration; persistent models are held by the demo host.
#pragma once

namespace SvImGui
{
    void InitializeDemo(bool persist = true);
    void DemoBeforeFrame();
    void ShowDemo();
    void ShutdownDemo();
}
