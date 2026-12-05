// Opt-in SV extensions for the requirements in sv_imgui_requirements_v00_0002.csv.
//
// Build from this checkout with the companion ../imgui_rich_md checkout present:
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
//   Upstream ImGui examples/debug UIs and the companion renderer have their own
//   tooltip call sites; those are not rewritten by merely including this header.
//
// See the module headers for detailed contracts and sv_demo.cpp for a host.
#pragma once
#include "sv_markdown.h"
#include "sv_controls.h"
#include "sv_windows.h"
#include "sv_calendar.h"
#include "sv_context.h"
#include "sv_tooltips.h"
