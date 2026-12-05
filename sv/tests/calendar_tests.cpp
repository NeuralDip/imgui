#include "sv/sv_calendar.h"
#include "imgui_internal.h"
#include "backends/imgui_impl_null.h"
#include <chrono>
#include <cstdio>
#include <cstring>
#include <deque>
#include <limits>
#include <stdexcept>

using namespace SvImGui;
namespace
{
int failures = 0, checks = 0;
#define CHECK(...) do { ++checks; if (!(__VA_ARGS__)) { ++failures; std::fprintf(stderr, "%s:%d CHECK failed: %s\n", __FILE__, __LINE__, #__VA_ARGS__); } } while (false)
template<class F> void Throws(F f)
{
    bool threw = false;
    try { f(); } catch (const std::exception&) { threw = true; }
    CHECK(threw);
}
void DateTests()
{
    CHECK(CalendarDayFromDate(1970, 1, 1) == 0);
    CHECK(CalendarDayFromDate(1969, 12, 31) == -1);
    CHECK(CalendarWeekday(0) == 4);
    CHECK(CalendarWeekday(CalendarDayFromDate(2026, 12, 6)) == 0);
    CHECK(CalendarDayFromDate(2000, 3, 1) - CalendarDayFromDate(2000, 2, 28) == 2);
    CHECK(CalendarDayFromDate(1900, 3, 1) - CalendarDayFromDate(1900, 2, 28) == 1);
    Throws([] { CalendarDayFromDate(1900, 2, 29); });
    Throws([] { CalendarDayFromDate(2026, 4, 31); });
    Throws([] { CalendarDayFromDate(0, 1, 1); });
    for (int y : {1, 100, 400, 1600, 1900, 1969, 2000, 2024, 9999})
        for (int m = 1; m <= 12; ++m)
            for (int d : {1, 28})
            {
                const auto date = CalendarDateFromDay(CalendarDayFromDate(y, m, d));
                CHECK(date.year == y && date.month == m && date.day == d);
            }
    CalendarTimeZone zone;
    CHECK(zone.Day(-1) == -1);
    zone.utc_offset_minutes = 60;
    CHECK(zone.Day(-1) == 0);
    zone.utc_offset_minutes = -60;
    CHECK(zone.Day(0) == -1);
    Throws([&] { zone.Day(std::numeric_limits<std::int64_t>::max()); });
    // A host's named-zone/DST conversion overrides the fixed offset.
    int calls = 0;
    zone.local_day = [&](std::int64_t utc) {
        ++calls;
        CalendarTimeZone dst;
        dst.utc_offset_minutes = utc < 3600 ? -300 : -240;
        return dst.Day(utc);
    };
    CHECK(zone.Day(0) == -1 && zone.Day(3600) == -1 && calls == 2);

    CalendarUiState state;
    state.anchor = CalendarDayFromDate(2026, 12, 9);
    CalendarOptions options;
    state.view = CalendarView::Week;
    CHECK(CalendarVisiblePeriod(state, options).first == CalendarDayFromDate(2026, 12, 6));
    options.week_mode = CalendarWeekMode::Rolling;
    CHECK(CalendarVisiblePeriod(state, options).first == state.anchor);
    CHECK(CalendarVisiblePeriod(state, options).days == 7);
    state.view = CalendarView::Month;
    CHECK(CalendarVisiblePeriod(state, options).first == state.anchor);
    CHECK(CalendarVisiblePeriod(state, options).days == 28);
    state.view = CalendarView::Quarter;
    CHECK(CalendarVisiblePeriod(state, options).days == 91);
    options.quarter_weeks = 12;
    CHECK(CalendarVisiblePeriod(state, options).days == 84);
    options.quarter_weeks = 10;
    Throws([&] { CalendarVisiblePeriod(state, options); });
}
void ProjectionTests()
{
    CalendarObject a, b, c, d;
    a.id = "a"; b.id = "b"; c.id = "c"; d.id = "d";
    a.utc_seconds = b.utc_seconds = c.utc_seconds = 86399;
    d.utc_seconds = 20 * 86400;
    a.priority = 8; b.priority = c.priority = -1;
    std::vector<const CalendarObject*> objects{&a, &b, &c, &d};
    CalendarTimeZone zone;
    auto days = BuildCalendarDays(objects, {0, 7}, zone);
    CHECK(days.size() == 7 && days[0].indices == std::vector<std::size_t>({1, 2, 0}));
    CHECK(days[1].indices.empty());
    zone.utc_offset_minutes = 60;
    days = BuildCalendarDays(objects, {0, 7}, zone);
    CHECK(days[0].indices.empty() && days[1].indices.size() == 3);
    CHECK(BuildCalendarDays(objects, {0, 7}, zone, false)[1].indices ==
          std::vector<std::size_t>({0, 1, 2}));
    b.id = a.id;
    Throws([&] { BuildCalendarDays(objects, {0, 7}, zone); });
    a.id.clear(); b.id.clear(); // Stable addresses allow multiple anonymous objects.
    CHECK(BuildCalendarDays(objects, {0, 7}, zone)[1].indices.size() == 3);
    Throws([&] { BuildCalendarDays({&a, &a}, {0, 7}, zone); });
    Throws([&] { BuildCalendarDays({nullptr}, {0, 7}, zone); });
}
struct Session
{
    ImGuiContext* context;
    CalendarOptions options;
    CalendarModel model;
    std::deque<CalendarObject> objects;
    CalendarUiState* state = nullptr;
    ImVec2 origin;
    std::string clicked;
    std::string rendered_text;
    int creations = 0, insertions = 0;
    bool cancel_create = false, throw_create = false, inserted = false;
    bool visible = true;
    Session()
    {
        context = ImGui::CreateContext();
        ImGui::SetCurrentContext(context);
        ImGui::GetIO().IniFilename = nullptr;
        ImGui::GetIO().LogFilename = nullptr;
        ImGui_ImplNull_Init();
        options.now = [] { return std::int64_t(0); };
        options.initial_anchor = 0;
        options.initial_view = CalendarView::Week;
        options.week_mode = CalendarWeekMode::Rolling;
        options.size = ImVec2(1120, 700);
        model.objects = [&] {
            std::vector<const CalendarObject*> result;
            for (const auto& object : objects) result.push_back(&object);
            return result;
        };
        model.object_click = [&](const std::string& id) { clicked = id; };
        model.create = [&](CalendarDay day) -> std::optional<CalendarObject> {
            ++creations;
            CHECK(!CalendarWidget("reentrant", model, options));
            Throws([&] { GetCalendarUiState("reentrant"); });
            if (throw_create) throw std::runtime_error("application create failure");
            if (cancel_create) return {};
            CalendarObject object;
            object.id = "created-" + std::to_string(creations);
            object.label = "Created event";
            object.tooltip = "**plain** 100% text";
            object.utc_seconds = static_cast<std::int64_t>(day) * 86400 + 43200;
            return object;
        };
        model.insert = [&](CalendarDay day, CalendarObject object) {
            CHECK(options.time_zone.Day(object.utc_seconds) == day);
            CHECK(!CalendarWidget("reentrant", model, options));
            ++insertions;
            objects.push_back(std::move(object));
        };
    }
    ~Session()
    {
        ImGui::SetCurrentContext(context);
        ImGui_ImplNull_Shutdown();
        ImGui::DestroyContext(context);
    }
    void Frame(bool capture_text = false)
    {
        ImGui::SetCurrentContext(context);
        ImGui_ImplNull_NewFrame();
        ImGui::NewFrame();
        ImGui::SetNextWindowPos(ImVec2(10, 10));
        ImGui::SetNextWindowSize(ImVec2(1160, 850));
        ImGui::Begin("CalendarTest", nullptr, ImGuiWindowFlags_NoSavedSettings);
        origin = ImGui::GetCursorScreenPos();
        if (capture_text)
            ImGui::LogToBuffer();
        if (visible)
        {
            state = &GetCalendarUiState("calendar", options);
            try { inserted |= CalendarWidget("calendar", model, options); }
            catch (const std::runtime_error&) { CHECK(throw_create); }
        }
        if (capture_text)
        {
            rendered_text = context->LogBuffer.c_str();
            ImGui::LogFinish();
        }
        ImGui::End();
        ImGui::Render();
        ImGui_ImplNullRender_RenderDrawData(ImGui::GetDrawData());
    }
    void Click(ImVec2 pos, int button = 0)
    {
        ImGui::SetCurrentContext(context);
        ImGui::GetIO().AddMousePosEvent(pos.x, pos.y);
        Frame();
        ImGui::GetIO().AddMouseButtonEvent(button, true);
        Frame();
        ImGui::GetIO().AddMouseButtonEvent(button, false);
        Frame();
    }
    ImGuiWindow* FirstObjects()
    {
        for (auto* window : context->Windows)
            if (window->Active && std::strstr(window->Name, "/objects_"))
                return window;
        return nullptr;
    }
    ImGuiWindow* FirstCell(int index = 0)
    {
        for (auto* window : context->Windows)
            if (window->Active && std::strstr(window->Name, "/cell_") &&
                !std::strstr(window->Name, "/objects_") && index-- == 0)
                return window;
        return nullptr;
    }
    int Tooltips() const
    {
        int count = 0;
        for (const auto* window : context->Windows)
            if (window->Active && !window->Hidden && (window->Flags & ImGuiWindowFlags_Tooltip))
                ++count;
        return count;
    }
};
bool HasColor(const ImDrawList* draw, ImU32 color)
{
    for (const auto& vertex : draw->VtxBuffer)
        if (vertex.col == color) return true;
    return false;
}
int TextVertices(const ImDrawList* draw, ImU32 color)
{
    int count = 0;
    const auto white = ImGui::GetIO().Fonts->TexUvWhitePixel;
    for (const auto& vertex : draw->VtxBuffer)
        if (vertex.col == color && (vertex.uv.x != white.x || vertex.uv.y != white.y))
            ++count;
    return count;
}
void WidgetTests()
{
    Session session;
    session.Frame(); session.Frame();
    CHECK(session.state->view == CalendarView::Week && session.state->anchor == 0);
    auto* objects_window = session.FirstObjects();
    CHECK(objects_window != nullptr);
    if (!objects_window) return;
    const auto background = ImVec2(objects_window->Pos.x + 30, objects_window->Pos.y + 150);
    session.Click(background);
    CHECK(session.creations == 1 && session.insertions == 1 && session.inserted);
    CHECK(session.objects.size() == 1 && session.clicked.empty());
    objects_window = session.FirstObjects();
    const auto block = ImVec2(objects_window->Pos.x + 25, objects_window->Pos.y +
        ImGui::GetStyle().WindowPadding.y + 5);
    session.Click(block);
    CHECK(session.clicked == "created-1" && session.creations == 1);
    const auto anchor = session.state->anchor;
    CHECK(anchor == 0); // Clicking objects never selects/navigates dates.
    session.Click(background, 1);
    CHECK(session.creations == 2 && session.insertions == 2);
    session.cancel_create = true;
    session.Click(background);
    CHECK(session.creations == 3 && session.insertions == 2);
    session.cancel_create = false;
    session.throw_create = true;
    session.Click(background);
    CHECK(session.creations == 4 && session.insertions == 2);
    session.throw_create = false;
    session.Click(background);
    CHECK(session.creations == 5 && session.insertions == 3); // Guard recovered.
    // Built-in navigation: previous, next and Today.
    const float control = ImGui::GetFrameHeight();
    const float step = control + ImGui::GetStyle().ItemSpacing.x;
    session.Click(ImVec2(session.origin.x + control * .5f, session.origin.y + 8));
    CHECK(session.state->anchor == -7);
    const float next_x = session.origin.x + step + control * .5f;
    session.Click(ImVec2(next_x, session.origin.y + 8));
    CHECK(session.state->anchor == 0);
    session.state->anchor = 40;
    const float today_x = next_x + step;
    session.Click(ImVec2(today_x, session.origin.y + 8));
    CHECK(session.state->anchor == 0);
    // Month clips to four object boxes; mouse wheel reveals later boxes.
    session.state->view = CalendarView::Month;
    for (int i = 0; i < 12; ++i)
    {
        CalendarObject object;
        object.id = "overflow-" + std::to_string(i);
        object.utc_seconds = 43200;
        session.objects.push_back(object);
    }
    session.Frame(); session.Frame();
    objects_window = session.FirstObjects();
    CHECK(objects_window && objects_window->ScrollMax.y > 0);
    if (objects_window)
    {
        ImGui::GetIO().AddMousePosEvent(objects_window->Pos.x + 20, objects_window->Pos.y + 25);
        session.Frame();
        ImGui::GetIO().AddMouseWheelEvent(0, -3);
        session.Frame(); session.Frame();
        CHECK(objects_window->Scroll.y > 0 && session.state->scroll[0] > 0);
        const float saved_scroll = session.state->scroll[0];
        session.visible = false; session.Frame(); session.Frame();
        session.visible = true; session.Frame(); session.Frame(); session.Frame();
        CHECK(session.FirstObjects()->Scroll.y == saved_scroll);
    }
    session.state->view = CalendarView::Quarter;
    session.state->anchor = 100;
    session.state->scroll[101] = 42;
    session.visible = false; session.Frame();
    session.visible = true; session.Frame();
    CHECK(session.state->view == CalendarView::Quarter && session.state->anchor == 100);
    std::size_t size = 0;
    const char* bytes = ImGui::SaveIniSettingsToMemory(&size);
    const std::string saved(bytes, size);
    CHECK(saved.find("[SvCalendar]") != std::string::npos);
    {
        Session restored;
        // Deliberately load BEFORE automatic handler registration.
        ImGui::LoadIniSettingsFromMemory(saved.data(), saved.size());
        restored.Frame(); restored.Frame();
        CHECK(restored.state->view == CalendarView::Quarter && restored.state->anchor == 100);
        CHECK(restored.state->scroll[101] == 42);
        restored.state->anchor = 200;
    }
    session.Frame();
    CHECK(session.state->anchor == 100); // Independent ImGui contexts.
}
void IdentityAndAppearanceTests()
{
    Session session;
    CalendarObject object;
    object.label = "App label";
    object.tooltip = "**literal** tooltip with 100% and <tags>";
    object.color = IM_COL32(13, 201, 77, 255);
    object.utc_seconds = 43200;
    session.objects.push_back(object); // Empty ID uses stable application address.
    session.Frame(); session.Frame();
    const auto* window = session.FirstObjects();
    CHECK(window != nullptr);
    if (!window) return;
    const ImVec2 block(window->Pos.x + 20, window->Pos.y +
        ImGui::GetStyle().WindowPadding.y + 5);
    session.Click(block);
    const std::string anonymous = session.clicked;
    CHECK(anonymous.find("session:") == 0);
    session.objects.front().label = "Renamed";
    session.objects.front().priority = -100;
    session.clicked.clear();
    session.Click(block);
    CHECK(session.clicked == anonymous);
    for (int i = 0; i < 60; ++i) session.Frame();
    int tooltips = 0;
    for (const auto* item : session.context->Windows)
        if (item->Active && (item->Flags & ImGuiWindowFlags_Tooltip)) ++tooltips;
    CHECK(tooltips == 1);
    const auto has_object_color = [&] {
        const auto* data = ImGui::GetDrawData();
        for (int i = 0; i < data->CmdListsCount; ++i)
            for (const auto& vertex : data->CmdLists[i]->VtxBuffer)
                if (vertex.col == object.color) return true;
        return false;
    };
    CHECK(has_object_color());
    session.state->view = CalendarView::Month;
    session.Frame(); session.Frame();
    CHECK(has_object_color());
    session.state->view = CalendarView::Quarter;
    session.Frame(); session.Frame();
    CHECK(has_object_color()); // A single object's average is its own color.
    CHECK(session.FirstObjects() == nullptr); // Still no individual boxes.
}
void UpdatedPresentationTests()
{
    Session session;
    CalendarObject object;
    object.id = "note-a";
    object.utc_seconds = 43200;
    object.label = "A label with ##literal text, 100%, and a deliberately long trailing suffix";
    object.tooltip = "**Plain** details <tag> 100%";
    object.project_name = "Project **A**";
    object.content = "First line 100% <tag>\r\nSecond line must not appear";
    object.color = IM_COL32(245, 245, 245, 255);
    session.objects.push_back(object);
    session.Frame(); session.Frame();
    for (const auto view : {CalendarView::Week, CalendarView::Month})
    {
        session.state->view = view;
        session.Frame(); session.Frame(true);
        auto* window = session.FirstObjects();
        CHECK(window != nullptr);
        if (!window) return;
        CHECK(session.rendered_text.find(object.label) != std::string::npos);
        const auto black = IM_COL32(0, 0, 0, 255);
        const auto white = IM_COL32(255, 255, 255, 255);
        const int long_label_vertices = TextVertices(window->DrawList, black);
        CHECK(long_label_vertices > 0);
        session.objects.front().label = "Short";
        session.Frame();
        CHECK(TextVertices(window->DrawList, black) < long_label_vertices);
        session.objects.front().label = object.label;
        session.objects.front().color = IM_COL32(5, 5, 5, 255);
        session.Frame();
        CHECK(TextVertices(window->DrawList, white) > 0);
        // A transparent white object is dark over the default dark background.
        session.objects.front().color = IM_COL32(255, 255, 255, 0);
        session.Frame();
        CHECK(TextVertices(window->DrawList, white) > 0);
        session.objects.front().color = object.color;
        ImGui::GetIO().AddMousePosEvent(window->Pos.x + 20,
            window->Pos.y + ImGui::GetStyle().WindowPadding.y + 5);
        session.Frame();
        CHECK(session.Tooltips() == 0);
        for (int i = 0; i < 60; ++i) session.Frame();
        session.Frame(true);
        CHECK(session.Tooltips() == 1);
        CHECK(session.rendered_text.find(object.label) != std::string::npos);
        CHECK(session.rendered_text.find(object.tooltip) != std::string::npos);
        ImGui::GetIO().AddMousePosEvent(-100, -100);
        for (int i = 0; i < 60; ++i) session.Frame();
    }
    session.objects.front().color = IM_COL32(240, 200, 160, 255);
    CalendarObject other = object;
    other.id = "note-b";
    other.color = IM_COL32(160, 180, 200, 255);
    other.project_name = "Project B";
    other.content = "Only one line\nHidden second line";
    other.priority = -50; // Quarter summary retains input order, not priority.
    session.objects.push_back(other);
    // Distinct from black/white contrast text, so accidental date recoloring
    // cannot pass merely because the current theme happens to be white.
    ImGui::GetStyle().Colors[ImGuiCol_Text] = ImVec4(.3f, .8f, .7f, 1.f);
    session.state->view = CalendarView::Quarter;
    session.Frame(); session.Frame();
    auto* cell = session.FirstCell();
    auto* empty = session.FirstCell(1);
    CHECK(cell != nullptr && empty != nullptr);
    if (!cell || !empty) return;
    const auto average = IM_COL32(200, 190, 180, 255);
    CHECK(HasColor(cell->DrawList, average));
    CHECK(!HasColor(cell->DrawList, session.objects.front().color));
    CHECK(!HasColor(cell->DrawList, other.color));
    CHECK(!HasColor(empty->DrawList, average));
    for (const auto& vertex : cell->DrawList->VtxBuffer)
        if (vertex.col == average)
            CHECK(vertex.pos.y >= cell->Pos.y + ImGui::GetTextLineHeightWithSpacing());
    CHECK(TextVertices(cell->DrawList, IM_COL32(0, 0, 0, 255)) == 4); // Count only.
    CHECK(TextVertices(cell->DrawList, ImGui::GetColorU32(ImGuiCol_Text)) == 4); // Date.
    CHECK(session.FirstObjects() == nullptr);
    // The entire cell is the hover target, including blank space below numbers.
    ImGui::GetIO().AddMousePosEvent(cell->Pos.x + cell->Size.x * .5f,
                                   cell->Pos.y + cell->Size.y - 8);
    session.Frame();
    CHECK(session.Tooltips() == 0);
    for (int i = 0; i < 60; ++i) session.Frame();
    session.Frame(true);
    CHECK(session.Tooltips() == 1);
    const auto first = session.rendered_text.find("Project **A**: First line 100% <tag>");
    const auto second = session.rendered_text.find("Project B: Only one line");
    CHECK(first != std::string::npos && second != std::string::npos && first < second);
    CHECK(session.rendered_text.find("Second line") == std::string::npos);
    CHECK(session.rendered_text.find("Hidden second") == std::string::npos);
    ImGui::GetIO().AddMousePosEvent(empty->Pos.x + 20, empty->Pos.y + 20);
    for (int i = 0; i < 60; ++i) session.Frame();
    CHECK(session.Tooltips() == 0);
    session.objects.front().color = IM_COL32(5, 5, 5, 255);
    session.objects.back().color = IM_COL32(5, 5, 5, 255);
    session.Frame();
    CHECK(TextVertices(cell->DrawList, IM_COL32(255, 255, 255, 255)) == 4);
    CHECK(TextVertices(cell->DrawList, ImGui::GetColorU32(ImGuiCol_Text)) == 4);
    // Check arithmetic averaging of alpha as well as RGB channels.
    session.objects.front().color = IM_COL32(20, 40, 60, 64);
    session.objects.back().color = IM_COL32(60, 80, 100, 192);
    session.Frame();
    CHECK(HasColor(cell->DrawList, IM_COL32(40, 60, 80, 128)));
}
void ViewControlsTests()
{
    Session session;
    session.options.time_zone.utc_offset_minutes = -60;
    session.Frame(); session.Frame();
    const float control = ImGui::GetFrameHeight();
    const float spacing = ImGui::GetStyle().ItemSpacing.x;
    const float step = control + spacing;
    const float y = session.origin.y + control * .5f;
    const auto click_view = [&](const char* label, CalendarView expected) {
        float x = session.origin.x + 3 * step;
        for (const char* name : {"Week", "Month", "Quarter"})
        {
            if (std::strcmp(name, label) == 0) break;
            x += control + ImGui::GetStyle().ItemInnerSpacing.x +
                 ImGui::CalcTextSize(name).x + spacing;
        }
        session.Click(ImVec2(x + control * .5f, y));
        CHECK(session.state->view == expected);
    };
    click_view("Month", CalendarView::Month);
    click_view("Quarter", CalendarView::Quarter);
    session.Click(ImVec2(session.origin.x + step + control * .5f, y));
    CHECK(session.state->anchor == 91);
    session.Click(ImVec2(session.origin.x + control * .5f, y));
    CHECK(session.state->anchor == 0);
    session.Click(ImVec2(session.origin.x + 2 * step + control * .5f, y));
    CHECK(session.state->anchor == -1); // Today uses the configured time zone.
    click_view("Week", CalendarView::Week);
    CHECK(session.state->anchor == -1); // Switching view preserves the anchor.
}
void WorkloadTests()
{
    Session session;
    session.options.initial_view = CalendarView::Quarter;
    for (int day = 0; day < 91; ++day)
        for (int i = 0; i < 99; ++i)
        {
            CalendarObject object;
            object.id = std::to_string(day) + ":" + std::to_string(i);
            object.utc_seconds = day * 86400 + 43200;
            session.objects.push_back(std::move(object));
        }
    const auto projection = BuildCalendarDays(session.model.objects(), {0, 91}, {}, false);
    CHECK(projection.size() == 91);
    for (const auto& day : projection) CHECK(day.indices.size() == 99);
    session.Frame(); session.Frame();
    const auto start = std::chrono::steady_clock::now();
    for (int frame = 0; frame < 30; ++frame) session.Frame();
    const double ms = std::chrono::duration<double, std::milli>(
        std::chrono::steady_clock::now() - start).count() / 30;
    std::printf("Quarter workload: 91 days x 99 objects, headless mean %.3f ms/frame\n", ms);
    // Report timing, not a load-sensitive CI assertion. Reference-desktop FPS
    // includes a real renderer and must be certified in that environment.
}
}
int main()
{
    try
    {
        DateTests(); ProjectionTests(); WidgetTests(); IdentityAndAppearanceTests();
        UpdatedPresentationTests(); ViewControlsTests(); WorkloadTests();
    }
    catch (const std::exception& ex)
    {
        std::fprintf(stderr, "Unexpected exception: %s\n", ex.what());
        ++failures;
    }
    std::printf("Calendar: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
