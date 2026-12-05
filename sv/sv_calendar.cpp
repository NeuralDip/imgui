#include "sv_calendar.h"
#include "imgui_internal.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string_view>
#include <unordered_set>
#include <utility>

namespace SvImGui
{
namespace
{
std::int64_t FloorDiv(std::int64_t a, std::int64_t b)
{
    return a / b - (a % b < 0 ? 1 : 0);
}
// Gregorian era decomposition, independent of libc time_t, locale, and DST.
CalendarDay CivilDay(int y, int m, int d)
{
    y -= m <= 2;
    const int era = static_cast<int>(FloorDiv(y, 400));
    const unsigned yo = static_cast<unsigned>(y - era * 400);
    const unsigned mp = static_cast<unsigned>(m + (m > 2 ? -3 : 9));
    const unsigned doy = (153 * mp + 2) / 5 + static_cast<unsigned>(d) - 1;
    return static_cast<CalendarDay>(era * 146097 + yo * 365 + yo / 4 - yo / 100 + doy - 719468);
}
CalendarDay CheckedDay(std::int64_t day)
{
    if (day < CivilDay(1, 1, 1) || day > CivilDay(9999, 12, 31))
        throw std::out_of_range("Calendar date must be in years 1..9999");
    return static_cast<CalendarDay>(day);
}
void ValidateOptions(const CalendarOptions& options)
{
    if (options.quarter_weeks != 12 && options.quarter_weeks != 13)
        throw std::invalid_argument("Calendar quarter_weeks must be 12 or 13");
    if (options.week_mode != CalendarWeekMode::Rolling &&
        options.week_mode != CalendarWeekMode::FixedSunday)
        throw std::invalid_argument("Invalid calendar week mode");
}
void ValidateView(CalendarView view)
{
    if (view != CalendarView::Week && view != CalendarView::Month && view != CalendarView::Quarter)
        throw std::invalid_argument("Invalid calendar view");
}
struct Entry { CalendarUiState ui; bool initialized = false; };
struct Runtime
{
    std::map<ImGuiID, Entry> entries;
    bool dispatching = false;
};
constexpr const char* SettingsType = "SvCalendar";
void Shutdown(ImGuiContext*, ImGuiContextHook* hook)
{
    delete static_cast<Runtime*>(hook->UserData);
}
void* ReadOpen(ImGuiContext*, ImGuiSettingsHandler* handler, const char* name)
{
    unsigned id = 0;
    char extra = 0;
    if (std::sscanf(name, "%X%c", &id, &extra) != 1 || !id)
        return nullptr;
    auto& entry = static_cast<Runtime*>(handler->UserData)->entries[id];
    entry = Entry{};
    return &entry;
}
void ReadLine(ImGuiContext*, ImGuiSettingsHandler*, void* ptr, const char* line)
{
    auto& entry = *static_cast<Entry*>(ptr);
    int view = 0, day = 0;
    float scroll = 0, x = 0, y = 0;
    if (std::sscanf(line, "State=%d,%d", &view, &day) == 2 &&
        view >= 0 && view <= 2 && day >= CivilDay(1, 1, 1) && day <= CivilDay(9999, 12, 31))
    {
        entry.ui.view = static_cast<CalendarView>(view);
        entry.ui.anchor = day;
        entry.initialized = true;
    }
    else if (std::sscanf(line, "Grid=%f,%f", &x, &y) == 2 &&
             std::isfinite(x) && std::isfinite(y) && x >= 0 && y >= 0)
    {
        entry.ui.grid_scroll_x = x;
        entry.ui.grid_scroll_y = y;
    }
    else if (std::sscanf(line, "Scroll=%d,%f", &day, &scroll) == 2 &&
             day >= CivilDay(1, 1, 1) && day <= CivilDay(9999, 12, 31) &&
             std::isfinite(scroll) && scroll >= 0)
        entry.ui.scroll[day] = scroll;
}
void WriteAll(ImGuiContext*, ImGuiSettingsHandler* handler, ImGuiTextBuffer* out)
{
    for (const auto& pair : static_cast<Runtime*>(handler->UserData)->entries)
    {
        const auto& entry = pair.second;
        if (!entry.initialized)
            continue;
        out->appendf("[%s][%08X]\nState=%d,%d\n", SettingsType, pair.first,
                     static_cast<int>(entry.ui.view), entry.ui.anchor);
        out->appendf("Grid=%.9g,%.9g\n", entry.ui.grid_scroll_x, entry.ui.grid_scroll_y);
        for (const auto& scroll : entry.ui.scroll)
            if (scroll.second > 0)
                out->appendf("Scroll=%d,%.9g\n", scroll.first, scroll.second);
        out->append("\n");
    }
}
Runtime& GetRuntime()
{
    if (auto* handler = ImGui::FindSettingsHandler(SettingsType))
        return *static_cast<Runtime*>(handler->UserData);
    auto runtime = std::make_unique<Runtime>();
    ImGuiSettingsHandler handler;
    handler.TypeName = SettingsType;
    handler.TypeHash = ImHashStr(SettingsType);
    handler.UserData = runtime.get();
    handler.ReadOpenFn = ReadOpen;
    handler.ReadLineFn = ReadLine;
    handler.WriteAllFn = WriteAll;
    ImGui::AddSettingsHandler(&handler);
    ImGuiContextHook hook;
    hook.Type = ImGuiContextHookType_Shutdown;
    hook.Callback = Shutdown;
    hook.UserData = runtime.get();
    ImGui::AddContextHook(ImGui::GetCurrentContext(), &hook);
    // NewFrame may have loaded ini data before this optional widget was used.
    // Replay only our own sections, never other modules' settings handlers.
    if (GImGui->SettingsLoaded)
    {
        std::istringstream input(GImGui->SettingsIniData.c_str());
        std::string line;
        void* entry = nullptr;
        const std::string prefix = std::string("[") + SettingsType + "][";
        while (std::getline(input, line))
        {
            if (!line.empty() && line.back() == '\r')
                line.pop_back();
            if (!line.empty() && line.front() == '[')
            {
                entry = nullptr;
                if (line.compare(0, prefix.size(), prefix) == 0 && line.back() == ']')
                {
                    const auto name = line.substr(prefix.size(), line.size() - prefix.size() - 1);
                    entry = ReadOpen(GImGui, &handler, name.c_str());
                }
            }
            else if (entry)
                ReadLine(GImGui, &handler, entry, line.c_str());
        }
    }
    return *runtime.release();
}
CalendarDay Today(const CalendarOptions& options)
{
    const auto utc = options.now ? options.now() :
        std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();
    return options.time_zone.Day(utc);
}
std::string ObjectId(const CalendarObject& object)
{
    if (!object.id.empty())
        return object.id;
    // Prefix is UI-only; it cannot collide with an application's ImGui ID because
    // the two identity namespaces are pushed independently below.
    char buffer[2 + sizeof(void*) * 2 + 32];
    std::snprintf(buffer, sizeof(buffer), "session:%p", static_cast<const void*>(&object));
    return buffer;
}
void DrawDayTitle(CalendarDay day, bool quarter)
{
    const auto date = CalendarDateFromDay(day);
    if (quarter)
        ImGui::Text("%d", date.day);
    else
    {
        static const char* weekdays[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
        ImGui::Text("%s %04d-%02d-%02d", weekdays[CalendarWeekday(day)], date.year, date.month, date.day);
    }
}
}

CalendarDay CalendarDayFromDate(int year, int month, int day)
{
    if (year < 1 || year > 9999 || month < 1 || month > 12 || day < 1 || day > 31)
        throw std::invalid_argument("Invalid Gregorian calendar date");
    const CalendarDay result = CivilDay(year, month, day);
    const auto roundtrip = CalendarDateFromDay(result);
    if (roundtrip.year != year || roundtrip.month != month || roundtrip.day != day)
        throw std::invalid_argument("Invalid Gregorian calendar date");
    return result;
}
CalendarDate CalendarDateFromDay(CalendarDay day)
{
    CheckedDay(day);
    const std::int64_t z = static_cast<std::int64_t>(day) + 719468;
    const auto era = FloorDiv(z, 146097);
    const auto doe = static_cast<unsigned>(z - era * 146097);
    const auto yo = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    int year = static_cast<int>(yo + era * 400);
    const auto doy = doe - (365 * yo + yo / 4 - yo / 100);
    const auto mp = (5 * doy + 2) / 153;
    const int d = static_cast<int>(doy - (153 * mp + 2) / 5 + 1);
    const int m = static_cast<int>(mp) + (mp < 10 ? 3 : -9);
    year += m <= 2;
    return {year, m, d};
}
int CalendarWeekday(CalendarDay day)
{
    CheckedDay(day);
    return static_cast<int>((static_cast<std::int64_t>(day) + 4) % 7 + 7) % 7;
}
CalendarDay CalendarTimeZone::Day(std::int64_t utc_seconds) const
{
    if (local_day)
        return CheckedDay(local_day(utc_seconds));
    if (utc_offset_minutes < -24 * 60 || utc_offset_minutes > 24 * 60)
        throw std::invalid_argument("Invalid calendar UTC offset");
    // Split before addition to avoid signed overflow at extreme epoch values.
    const auto days = FloorDiv(utc_seconds, 86400);
    const auto seconds = utc_seconds % 86400 + (utc_seconds % 86400 < 0 ? 86400 : 0);
    return CheckedDay(days + FloorDiv(seconds + utc_offset_minutes * 60, 86400));
}
CalendarPeriod CalendarVisiblePeriod(const CalendarUiState& state, const CalendarOptions& options)
{
    ValidateOptions(options);
    ValidateView(state.view);
    CheckedDay(state.anchor);
    int count = state.view == CalendarView::Week ? 7 :
                state.view == CalendarView::Month ? 28 : options.quarter_weeks * 7;
    auto first = state.anchor;
    if (state.view == CalendarView::Week && options.week_mode == CalendarWeekMode::FixedSunday)
        first -= CalendarWeekday(first);
    // Clamp whole periods at the supported civil-date boundaries.
    first = std::max(first, CivilDay(1, 1, 1));
    first = std::min(first, static_cast<CalendarDay>(CivilDay(9999, 12, 31) - count + 1));
    return {first, count};
}
std::vector<CalendarDayItems> BuildCalendarDays(const std::vector<const CalendarObject*>& objects,
                                               CalendarPeriod period, const CalendarTimeZone& zone,
                                               bool order_by_priority)
{
    if (period.days < 1 || period.days > 91)
        throw std::invalid_argument("Calendar period must contain 1..91 days");
    CheckedDay(period.first);
    CheckedDay(static_cast<std::int64_t>(period.first) + period.days - 1);
    std::vector<CalendarDayItems> result;
    for (int i = 0; i < period.days; ++i)
        result.push_back({static_cast<CalendarDay>(period.first + i), {}});
    std::unordered_set<std::string_view> ids;
    std::unordered_set<const CalendarObject*> addresses;
    ids.reserve(objects.size());
    addresses.reserve(objects.size());
    for (std::size_t i = 0; i < objects.size(); ++i)
    {
        const auto* object = objects[i];
        if (!object || !addresses.insert(object).second ||
            (!object->id.empty() && !ids.insert(object->id).second))
            throw std::invalid_argument("Calendar objects require distinct identities and non-null pointers");
        const auto day = zone.Day(object->utc_seconds);
        const auto offset = static_cast<std::int64_t>(day) - period.first;
        if (offset >= 0 && offset < period.days)
            result[static_cast<std::size_t>(offset)].indices.push_back(i);
    }
    if (order_by_priority)
        for (auto& day : result)
            std::stable_sort(day.indices.begin(), day.indices.end(),
                [&](std::size_t a, std::size_t b) { return objects[a]->priority < objects[b]->priority; });
    return result;
}
void InitializeCalendarSettings()
{
    GetRuntime();
}
CalendarUiState& GetCalendarUiState(const char* label, const CalendarOptions& options)
{
    auto& runtime = GetRuntime();
    if (runtime.dispatching)
        throw std::logic_error("Calendar state is suspended during callback dispatch");
    ValidateOptions(options);
    ValidateView(options.initial_view);
    auto& entry = runtime.entries[ImGui::GetID(label)];
    if (!entry.initialized)
    {
        entry.ui.view = options.initial_view;
        entry.ui.anchor = options.initial_anchor ? CheckedDay(*options.initial_anchor) : Today(options);
        entry.initialized = true;
        ImGui::MarkIniSettingsDirty();
    }
    return entry.ui;
}
bool CalendarWidget(const char* label, const CalendarModel& model, const CalendarOptions& options)
{
    auto& runtime = GetRuntime();
    if (runtime.dispatching)
        return false;
    if (!model.objects || static_cast<bool>(model.create) != static_cast<bool>(model.insert))
        throw std::invalid_argument("Calendar requires objects and paired create/insert callbacks");
    auto& state = GetCalendarUiState(label, options);
    if (ImGui::GetCurrentWindow()->SkipItems)
        return false;
    // Compute all application-dependent data before opening ImGui scopes.
    const auto objects = model.objects();
    const auto today = Today(options);
    auto period = CalendarVisiblePeriod(state, options);
    auto days = BuildCalendarDays(objects, period, options.time_zone, state.view != CalendarView::Quarter);
    // Copy callback wrappers before traversal: callbacks may replace their model.
    const auto click = model.object_click;
    const auto create = model.create;
    const auto insert = model.insert;
    std::vector<std::string> clicked;
    std::optional<CalendarDay> create_day;
    const auto old_view = state.view;
    const auto old_anchor = state.anchor;
    ImGui::PushID(label);
    if (ImGui::Button("Previous"))
        state.anchor = static_cast<CalendarDay>(std::max<std::int64_t>(
            CivilDay(1, 1, 1), static_cast<std::int64_t>(state.anchor) - period.days));
    ImGui::SameLine();
    if (ImGui::Button("Next"))
        state.anchor = static_cast<CalendarDay>(std::min<std::int64_t>(
            CivilDay(9999, 12, 31), static_cast<std::int64_t>(state.anchor) + period.days));
    ImGui::SameLine();
    if (ImGui::Button("Today"))
        state.anchor = today;
    ImGui::SameLine();
    int view = static_cast<int>(state.view);
    ImGui::SetNextItemWidth(105);
    ImGui::Combo("View", &view, "Week\0Month\0Quarter\0");
    state.view = static_cast<CalendarView>(view);
    // Rebuild the projection next frame after navigation, before rendering cells.
    // This avoids invoking application time-zone services inside open UI scopes.
    if (state.view != old_view || state.anchor != old_anchor)
        ImGui::MarkIniSettingsDirty();
    const auto first_date = CalendarDateFromDay(period.first);
    const auto last_date = CalendarDateFromDay(period.first + period.days - 1);
    ImGui::Text("%04d-%02d-%02d - %04d-%02d-%02d", first_date.year, first_date.month,
                first_date.day, last_date.year, last_date.month, last_date.day);
    // This frame consistently renders the view used to build the projection.
    const bool quarter = old_view == CalendarView::Quarter;
    const bool month = old_view == CalendarView::Month;
    const int rows = period.days / 7;
    const float line = ImGui::GetTextLineHeightWithSpacing();
    const float box_height = month ? line : line * 1.5f;
    const auto padding = ImGui::GetStyle().WindowPadding;
    const auto spacing = ImGui::GetStyle().ItemSpacing;
    const float min_height = quarter ? line * 2 + padding.y * 2 :
        line + (month ? 4 : 2) * (box_height + spacing.y) + padding.y * 4;
    const float height = options.size.y > 0 ? options.size.y : ImGui::GetContentRegionAvail().y;
    const float cell_height = std::max(min_height, (height - spacing.y * (rows - 1)) / rows);
    const float width = std::max(options.size.x > 0 ? options.size.x : ImGui::GetContentRegionAvail().x,
                                 7 * (quarter ? 52.f : 130.f));
    if (ImGui::BeginChild("grid", ImVec2(options.size.x, std::max(80.f, height)), ImGuiChildFlags_None,
                          ImGuiWindowFlags_HorizontalScrollbar))
    {
        if (ImGui::IsWindowAppearing())
        {
            ImGui::SetScrollX(state.grid_scroll_x);
            ImGui::SetScrollY(state.grid_scroll_y);
        }
        else if (state.grid_scroll_x != ImGui::GetScrollX() || state.grid_scroll_y != ImGui::GetScrollY())
        {
            state.grid_scroll_x = ImGui::GetScrollX();
            state.grid_scroll_y = ImGui::GetScrollY();
            ImGui::MarkIniSettingsDirty();
        }
        if (ImGui::BeginTable("days", 7, ImGuiTableFlags_SizingFixedSame, ImVec2(width, 0)))
        {
            for (int i = 0; i < 7; ++i)
                ImGui::TableSetupColumn("day", ImGuiTableColumnFlags_WidthFixed, width / 7 - spacing.x);
            for (const auto& day : days)
            {
                ImGui::TableNextColumn();
                ImGui::PushID(day.day);
                const auto cell_start = ImGui::GetCursorScreenPos();
                const float cell_width = ImGui::GetContentRegionAvail().x;
                bool object_hovered = false;
                if (ImGui::BeginChild("cell", ImVec2(0, cell_height), ImGuiChildFlags_Borders,
                                     ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse))
                {
                    if (day.day == today)
                        ImGui::GetWindowDrawList()->AddRectFilled(
                            ImGui::GetWindowPos(),
                            ImVec2(ImGui::GetWindowPos().x + ImGui::GetWindowSize().x,
                                   ImGui::GetWindowPos().y + line + padding.y * 2),
                            ImGui::GetColorU32(ImGuiCol_Header));
                    DrawDayTitle(day.day, quarter);
                    if (quarter)
                    {
                        if (!day.indices.empty())
                            ImGui::Text("%zu", day.indices.size());
                    }
                    else
                    {
                        const float content_height = month ?
                            4 * (box_height + spacing.y) - spacing.y + padding.y * 2 :
                            std::max(line, ImGui::GetContentRegionAvail().y);
                        const auto scroll = state.scroll.find(day.day);
                        if (ImGui::BeginChild("objects", ImVec2(0, content_height),
                                              ImGuiChildFlags_AlwaysUseWindowPadding))
                        {
                            ImGuiListClipper clipper;
                            clipper.Begin(static_cast<int>(day.indices.size()), box_height + spacing.y);
                            while (clipper.Step())
                                for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i)
                                {
                                    const auto& object = *objects[day.indices[static_cast<std::size_t>(i)]];
                                    const auto id = ObjectId(object);
                                    ImGui::PushID(object.id.empty() ? 0 : 1);
                                    ImGui::PushOverrideID(ImHashData(id.data(), id.size(),
                                        ImGui::GetCurrentWindow()->IDStack.back()));
                                    const auto pos = ImGui::GetCursorScreenPos();
                                    const ImVec2 size(std::max(1.f, ImGui::GetContentRegionAvail().x), box_height);
                                    if (ImGui::InvisibleButton("object", size))
                                        clicked.push_back(id);
                                    const bool hovered = ImGui::IsItemHovered();
                                    object_hovered |= hovered;
                                    auto* draw = ImGui::GetWindowDrawList();
                                    draw->AddRectFilled(pos, ImVec2(pos.x + size.x, pos.y + size.y),
                                                        object.color, ImGui::GetStyle().FrameRounding);
                                    if (hovered)
                                        draw->AddRect(pos, ImVec2(pos.x + size.x, pos.y + size.y),
                                                      ImGui::GetColorU32(ImGuiCol_Border));
                                    if (!month)
                                    {
                                        draw->PushClipRect(pos, ImVec2(pos.x + size.x, pos.y + size.y), true);
                                        draw->AddText(ImVec2(pos.x + 3, pos.y + (box_height - line) * .5f),
                                                      ImGui::GetColorU32(ImGuiCol_Text), object.label.c_str());
                                        draw->PopClipRect();
                                    }
                                    if (ImGui::BeginItemTooltip())
                                    {
                                        // No format interpretation, markdown, or multiple tooltip sources.
                                        if (month && !object.label.empty())
                                            ImGui::TextUnformatted(object.label.c_str());
                                        if (!object.tooltip.empty() && (!month || object.tooltip != object.label))
                                            ImGui::TextUnformatted(object.tooltip.c_str());
                                        else if (!month)
                                            ImGui::TextUnformatted(object.label.c_str());
                                        ImGui::EndTooltip();
                                    }
                                    ImGui::PopID();
                                    ImGui::PopID();
                                }
                        }
                        const bool appearing = ImGui::IsWindowAppearing();
                        if (appearing && scroll != state.scroll.end())
                            ImGui::SetScrollY(scroll->second);
                        const float current_scroll = ImGui::GetScrollY();
                        const float previous_scroll = scroll == state.scroll.end() ? 0 : scroll->second;
                        if (!appearing && current_scroll != previous_scroll)
                        {
                            if (current_scroll > 0)
                                state.scroll[day.day] = current_scroll;
                            else
                                state.scroll.erase(day.day);
                            ImGui::MarkIniSettingsDirty();
                        }
                        ImGui::EndChild();
                    }
                    const auto mouse = ImGui::GetIO().MousePos;
                    // Require the cell/descendant window to be hovered: popups,
                    // overlapping windows and scrollbar clicks must not create.
                    if (!object_hovered && ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows) &&
                        mouse.x >= cell_start.x && mouse.x < cell_start.x + cell_width &&
                        mouse.y >= cell_start.y && mouse.y < cell_start.y + cell_height &&
                        !ImGui::IsAnyItemHovered() &&
                        (ImGui::IsMouseClicked(ImGuiMouseButton_Left) ||
                         ImGui::IsMouseClicked(ImGuiMouseButton_Right)))
                        create_day = day.day;
                }
                ImGui::EndChild();
                ImGui::PopID();
            }
            ImGui::EndTable();
        }
    }
    ImGui::EndChild();
    ImGui::PopID();
    // Never invoke application mutations while borrowed object pointers are used.
    struct DispatchGuard
    {
        bool& flag;
        explicit DispatchGuard(bool& value) : flag(value) { flag = true; }
        ~DispatchGuard() { flag = false; }
    } guard(runtime.dispatching);
    for (const auto& id : clicked)
        if (click)
            click(id);
    if (create_day && create)
        if (auto object = create(*create_day))
        {
            insert(*create_day, std::move(*object));
            return true;
        }
    return false;
}
}
