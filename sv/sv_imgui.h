// Opt-in SV extensions for the requirements in sv_imgui_requirements_v00_0003.csv.
//
// Build entirely from this checkout; initialize the non-ImGui md4c submodule:
//   git submodule update --init --recursive
//   cmake -S . -B build-sv -G "Visual Studio 18 2026" -A x64
//   cmake --build build-sv --config Debug
//   ctest --test-dir build-sv -C Debug --output-on-failure
//   build-sv/Debug/sv_imgui_demo.exe
//
// Link target sv_imgui from CMake. The library requires C++17. Existing stock
// ImGui programs/widgets are unchanged unless these APIs are called.
//
// Ownership:
// - Keep documents, action registries, image policies, window registries, table
//   values and their lifetimes in the application. Widget state holds transient
//   drafts/navigation/projections, not another committed dataset.
// - Assign stable nonzero IDs independently of labels and visible positions.
// - Give each markdown renderer a dedicated application-created RichMd context.
//   Use MarkdownWidget, which routes through RenderRaw and the bounded services,
//   rather than bypassing its policies with RichMd::Render/RenderFile.
// - Dispatch markdown commands after widget traversal.
// - Call UpdateManagedWindows after backend NewFrame and before ImGui::NewFrame.
//   BeginManagedWindow(false) is ALREADY balanced, unlike stock ImGui::Begin.
//   Call EndManagedWindow only when BeginManagedWindow returns true.
// - DetachManagedWindows before destroying the registry/runtime/ImGui context.
//   SaveWindowState/LoadWindowState exchange application-persisted layout bytes.
// - TextFilter is separate from ImGuiTextFilter. Quote or backslash-escape
//   operators when matching literal "+", "-" or "," characters.
// - CalendarModel borrows application objects; create returns an object and
//   insert writes it into the application's model. Calendar UI state uses the
//   context's ini settings. InitializeCalendarSettings may be called before NewFrame.
// - Tables: retain TableUndoHistory (or equivalent >=50-entry committed history)
//   in the application and supply TableModel::undo. Record successful mutations
//   in the application's commit path; drafts must not enter committed history.
// - Context menus: assign HashControlPath(stable_path) or an application hash,
//   then call RegisterLastControl after each participating widget, or
//   RegisterControlRect for custom draw/layout surfaces. This is opt-in for stock,
//   SV and third-party widgets alike; no unregistered controls are intercepted.
//   DrawControlContextMenu once per frame in a consistent host window after
//   registrations, then DispatchControlFeedback after all UI traversal.
// - Use sv_tooltips.h for tooltip wording/templates in integrated controls.
//   Core ImGui, its demo/debug UI, SV and the integrated renderer share it.
// - RichMd sources live in extensions/imgui_rich_md. NodeEditor sources live
//   in extensions/node_editor and expose imgui_node_editor.h through sv_imgui.
//   Both link the same imgui target; non-ImGui md4c remains external/md4c.
// - Release CTest includes a headless calendar CPU budget (default 33.333 ms);
//   override SV_IMGUI_CALENDAR_MAX_MS for a designated test environment.
//   This regression gate does not certify renderer-inclusive reference FPS.
//
// See the module headers for detailed contracts and sv_demo.cpp for a host.
#pragma once
#include "sv_markdown.h"
#include "sv_controls.h"
#include "sv_windows.h"
#include "sv_calendar.h"
#include "sv_context.h"
#include "sv_tooltips.h"
#include "imgui_node_editor.h"
