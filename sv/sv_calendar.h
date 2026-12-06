#pragma once
#include "imgui.h"
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace SvImGui
{
// Proleptic Gregorian civil days since 1970-01-01. Supported years: 1..9999.
using CalendarDay = std::int32_t;
struct CalendarDate { int year, month, day; };
CalendarDay CalendarDayFromDate(int year, int month, int day);
CalendarDate CalendarDateFromDay(CalendarDay day);
int CalendarWeekday(CalendarDay day); // Sunday == 0.

enum class CalendarView { Week, Month, Quarter };
enum class CalendarWeekMode { Rolling, FixedSunday };
struct CalendarTimeZone
{
    int utc_offset_minutes = 0;
    // Optional named-zone/DST service, borrowed only during a call. Returns the
    // local civil day for UTC epoch seconds; overrides the fixed offset.
    std::function<CalendarDay(std::int64_t)> local_day;
    CalendarDay Day(std::int64_t utc_seconds) const;
};
struct CalendarObject
{
    std::string id; // Unique, opaque UTF-8 ID; independent of label/date/position.
    std::int64_t utc_seconds = 0;
    ImU32 color = IM_COL32(80, 140, 220, 255);
    std::string label, tooltip;
    int priority = 0; // Lower values first; ties preserve enumeration order.
    // Application-owned note metadata used by Quarter's plain-text summary.
    // Empty values are allowed; content is summarized up to the first CR or LF.
    std::string project_name, content;
};
struct CalendarModel
{
    // Enumerate borrowed application objects. Pointers must remain valid until
    // widget traversal finishes. Empty-ID objects need stable addresses for
    // session-scoped UI identity. No authoritative objects are retained.
    std::function<std::vector<const CalendarObject*>()> objects;
    std::function<void(const std::string&)> object_click;
    std::function<std::optional<CalendarObject>(CalendarDay)> create;
    // Automatically called for a returned creation, after traversal. Insert into
    // the application's model under this civil day (visible next frame). The
    // application sets its timestamp consistent with that date/time zone.
    std::function<void(CalendarDay, CalendarObject)> insert;
};
struct CalendarOptions
{
    ImVec2 size = ImVec2(0, 0); // Remaining content region; minimum layout enforced.
    CalendarView initial_view = CalendarView::Month;
    std::optional<CalendarDay> initial_anchor; // default: Today in the active zone.
    CalendarWeekMode week_mode = CalendarWeekMode::FixedSunday;
    int quarter_weeks = 13; // Exactly 12 or 13.
    CalendarTimeZone time_zone;
    // Optional clock for deterministic hosts/tests. Default: system UTC clock.
    std::function<std::int64_t()> now;
    // false (default): creation is requested by a left click or a right click on empty space of a day.
    // true: only a LEFT DOUBLE click on empty space of a day requests it (single clicks do nothing).
    bool create_on_double_click = false;
};
struct CalendarUiState
{
    CalendarView view = CalendarView::Month;
    CalendarDay anchor = 0;
    std::map<CalendarDay, float> scroll;
    float grid_scroll_x = 0, grid_scroll_y = 0;
};
struct CalendarPeriod { CalendarDay first; int days; };
CalendarPeriod CalendarVisiblePeriod(const CalendarUiState&, const CalendarOptions&);
struct CalendarLayout
{
    int columns, rows;
    float content_width;
};
// Pure layout calculation for a visible period (7, 28, or 84/91 days).
// Readable default column footprints, including table spacing: 130 px for
// Week/Month and 52 px for Quarter. At least seven columns are retained, with
// horizontal scrolling below that width. Week always has seven columns.
// Month/Quarter add chronological row-major columns, never dates, as width grows.
// available_width is the grid's finite, nonnegative inner width.
CalendarLayout CalculateCalendarLayout(CalendarView, int days, float available_width);
struct CalendarDayItems
{
    CalendarDay day;
    std::vector<std::size_t> indices; // Derived indices into THIS enumeration only.
};
std::vector<CalendarDayItems> BuildCalendarDays(const std::vector<const CalendarObject*>&,
                                               CalendarPeriod, const CalendarTimeZone&,
                                               bool order_by_priority = true);

// Call before LoadIniSettings* if loading manually before the first widget.
// Otherwise registered automatically on first use, replaying calendar sections
// from ImGui's retained ini buffer if NewFrame already loaded the settings.
void InitializeCalendarSettings();
// Context/widget-owned state, keyed by the current ImGui ID stack + label.
// Valid until context destruction. Optional access for host navigation/testing.
CalendarUiState& GetCalendarUiState(const char* label, const CalendarOptions& = {});
// Embeddable widget, not a managed window. Exactly Week/Month/Quarter; no date
// selection. Chrome follows the current theme, object colors are app-provided.
// Object clicks are queued as IDs and dispatched after traversal; empty-space
// left click/background right click requests creation. create/insert must either
// both be present or both absent. All calendar entry points that mutate/render
// are guarded during callback dispatch, including nested calls from callbacks.
// Exceptions propagate after ImGui stacks are balanced and the guard is reset.
// Returns true if an object was automatically inserted. Callbacks are not retained.
bool CalendarWidget(const char* label, const CalendarModel&, const CalendarOptions& = {});
}