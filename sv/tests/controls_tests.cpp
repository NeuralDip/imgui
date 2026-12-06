#include "sv/sv_controls.h"
#include "imgui_internal.h"
#include <algorithm>
#include <cstdio>
#include <functional>
#include <stdexcept>
#include <string>
#include <unordered_map>

using namespace SvImGui;
namespace
{
int failures = 0, checks = 0;
#define CHECK(...) do { ++checks; if (!(__VA_ARGS__)) { ++failures; std::fprintf(stderr, "%s:%d CHECK failed: %s\n", __FILE__, __LINE__, #__VA_ARGS__); } } while (false)

void FilterTests()
{
    TextFilter filter;
    CHECK(filter.Matches(""));
    CHECK(filter.Matches("anything"));
    CHECK(!filter.Active());
    filter.SetQuery("red + car - truck, blue");
    CHECK(filter.Matches("a RED CAR"));
    CHECK(!filter.Matches("red car truck"));
    CHECK(filter.Matches("BLUE truck"));
    CHECK(!filter.Matches("car"));
    filter.SetQuery("+red+car-truck");
    CHECK(filter.Matches("CAR RED"));
    CHECK(!filter.Matches("car red truck"));
    filter.SetQuery("-red -blue");
    CHECK(filter.Matches("green"));
    CHECK(!filter.Matches("blue"));
    CHECK(!filter.Matches("RED"));
    filter.SetQuery(" , + , - , ");
    CHECK(!filter.Active());
    CHECK(filter.Matches("anything"));
    filter.SetQuery("\"C++\" + \"a-b\" + x\\,y");
    CHECK(filter.Matches("a-b and C++ with x,y"));
    CHECK(!filter.Matches("a-b C++ x y"));
    filter.SetQuery("\" red \"");
    CHECK(filter.Matches(" red "));
    CHECK(!filter.Matches("red"));
    filter.SetQuery("a.b*[x]");
    CHECK(filter.Matches("A.B*[X]"));
    CHECK(!filter.Matches("abxxx"));
    filter.SetQuery("\"unterminated");
    CHECK(filter.Matches("UNTERMINATED"));
    filter.SetQuery("back\\");
    CHECK(filter.Matches("BACK\\"));
    filter.SetQuery("a b");
    CHECK(filter.Matches("A B"));
    CHECK(!filter.Matches("a  b"));
    filter.SetQuery(u8"STRASSE");
    CHECK(filter.Matches(u8"Straße"));
    filter.SetQuery(u8"σίσυφοσ");
    CHECK(filter.Matches(u8"ΣΊΣΥΦΟΣ"));
    filter.SetQuery(u8"ёж");
    CHECK(filter.Matches(u8"ЁЖ"));
    filter.SetQuery(u8"ﬃ");
    CHECK(filter.Matches("ffi"));
    filter.SetQuery(u8"𐐨");
    CHECK(filter.Matches(u8"𐐀"));
    filter.SetQuery(u8"i");
    CHECK(filter.Matches(u8"İ")); // default full fold: i + combining dot.
    filter.SetQuery(u8"ı");
    CHECK(!filter.Matches("I")); // not Turkic-tailored.
    filter.SetQuery(u8"é");
    CHECK(!filter.Matches(u8"e\u0301")); // No implicit normalization.
    filter.SetQuery(u8"猫");
    CHECK(filter.Matches(u8"小猫"));
    filter.SetQuery(std::string("\xFF", 1));
    CHECK(filter.Matches(std::string("x\xFF", 2)));
    CHECK(!filter.Matches(std::string("\xFE", 1)));
    CHECK(!filter.Matches(u8"\uFFFD"));
    CHECK(FoldCase(std::string("\xE0\x80", 2)).size() == 2);
    CHECK(FoldCase(std::string("\xED\xA0\x80", 3)).size() == 3);
    CHECK(FoldCase(std::string("\xF4\x90\x80\x80", 4)).size() == 4);
    const std::string nul("A\0B", 3);
    CHECK(FoldCase(nul) == std::u32string(U"a\0b", 3));
    // Explicitly verify stock ImGuiTextFilter still has its stock semantics.
    ImGuiTextFilter stock("red,blue");
    CHECK(stock.PassFilter("red"));
    CHECK(stock.PassFilter("blue"));
    stock = ImGuiTextFilter("red+blue");
    CHECK(!stock.PassFilter("red blue"));
}

void ComboTests()
{
    const Id high = (Id{1} << 48) + 7;
    const std::vector<ComboItem> items{{high, "Alpha"}, {8, "Beta"}, {9, "Alpine"}};
    ComboState state;
    Id selected = 8;
    OpenCombo(state, selected, items);
    CHECK(state.open && state.candidate == 8 && state.opening == 8);
    StepCombo(state, ComboAction::Down, items, selected);
    CHECK(state.candidate == 9 && selected == 8);
    StepCombo(state, ComboAction::Down, items, selected);
    CHECK(state.candidate == 9 && selected == 8);
    StepCombo(state, ComboAction::Up, items, selected);
    CHECK(state.candidate == 8 && selected == 8);
    state.filter.SetQuery("al");
    ReconcileCombo(state, items);
    CHECK(state.candidate == high && selected == 8);
    CHECK(ComboVisible(items, state) == std::vector<Id>({high, 9}));
    StepCombo(state, ComboAction::Up, items, selected);
    CHECK(state.candidate == high);
    StepCombo(state, ComboAction::Down, items, selected);
    CHECK(state.candidate == 9);
    CHECK(!StepCombo(state, ComboAction::Cancel, items, selected));
    CHECK(!state.open && selected == 8 && state.candidate == 8);
    OpenCombo(state, selected, items);
    CHECK(StepCombo(state, ComboAction::Commit, items, selected));
    CHECK(selected == high && !state.open);
    CHECK(!StepCombo(state, ComboAction::Down, items, selected));
    OpenCombo(state, selected, items);
    state.filter.SetQuery("no match");
    ReconcileCombo(state, items);
    CHECK(!state.candidate);
    CHECK(!StepCombo(state, ComboAction::Commit, items, selected));
    CHECK(selected == high);
    state.filter.SetQuery("");
    OpenCombo(state, selected, {});
    CHECK(!state.candidate);
    CHECK(!StepCombo(state, ComboAction::Commit, {}, selected));
    CHECK(selected == high);
    bool threw = false;
    try { OpenCombo(state, selected, {{1, "a"}, {1, "b"}}); }
    catch (const std::invalid_argument&) { threw = true; }
    CHECK(threw);
}

struct App
{
    std::vector<Id> order{40, 10, 80, 20};
    std::unordered_map<Id, std::string> names{{40, "Beta"}, {10, "alpha"}, {80, "ALPHA"}, {20, "gamma"}};
    std::unordered_map<Id, std::string> groups{{40, "keep"}, {10, "keep"}, {80, "drop"}, {20, "keep"}};
    int commits = 0;
    bool allow = true;
    TableModel Model()
    {
        return {[this] { return order; },
                [this](Id row, Id column) { return column == 101 ? names.at(row) : groups.at(row); },
                [this](Id, Id column) { return allow && column == 101; },
                [this](Id row, Id column, const std::string& value)
                {
                    ++commits;
                    if (value == "rejected" || column != 101) return false;
                    names.at(row) = value;
                    return true;
                }};
    }
};
const std::vector<TableColumn> columns{{101, "Name"}, {202, "Group"}};

void UndoTests()
{
    bool threw = false;
    try { TableUndoHistory invalid(49); } catch (const std::invalid_argument&) { threw = true; }
    CHECK(threw);
    TableUndoHistory history;
    int value = 0;
    for (int i = 0; i < 70; ++i)
    {
        const int previous = value;
        history.Record([&value, previous] { value = previous; });
        ++value;
    }
    CHECK(history.Size() == 50);
    TableState state;
    TableModel model;
    int requests = 0;
    model.undo = [&] { ++requests; return history.Undo(); };
    state.editing = true;
    CHECK(!UndoTableMutation(state, model) && requests == 0);
    state.editing = false;
    for (int i = 0; i < 50; ++i) CHECK(UndoTableMutation(state, model));
    CHECK(value == 20 && history.Size() == 0);
    CHECK(!UndoTableMutation(state, model));
    history.Record([&] { value = 7; });
    CHECK(history.Undo() && value == 7);
    CHECK(!UndoTableMutation(state, TableModel{}));
}

void TableTests()
{
    App app;
    const auto model = app.Model();
    TableState state;
    auto view = BuildTableView(model, columns, state);
    CHECK(view.filtered_sorted == app.order && view.page_rows == app.order);
    CHECK(state.active == Cell{40, 101});
    state.sort_column = 101;
    view = BuildTableView(model, columns, state);
    CHECK(view.filtered_sorted == std::vector<Id>({10, 80, 40, 20}));
    state.sort_descending = true;
    view = BuildTableView(model, columns, state);
    CHECK(view.filtered_sorted == std::vector<Id>({20, 40, 10, 80}));
    state.filters[202].SetQuery("keep");
    state.filters[101].SetQuery("alpha,beta");
    state.page_size = 1;
    state.page = 99;
    view = BuildTableView(model, columns, state);
    CHECK(view.filtered_sorted == std::vector<Id>({40, 10}));
    CHECK(view.page_rows == std::vector<Id>({10}) && state.page == 1 && view.page_count == 2);
    state.filters[101].SetQuery("");
    view = BuildTableView(model, columns, state);
    CHECK(view.filtered_sorted == std::vector<Id>({20, 40, 10})); // other filter survives clear.
    state.filters[999].SetQuery("absent column ignored");
    CHECK(BuildTableView(model, columns, state).filtered_sorted.size() == 3);
    state.filters.clear();
    state.page_size = 0;
    state.sort_column = 0;
    state.active = {80, 202};
    std::reverse(app.order.begin(), app.order.end());
    view = BuildTableView(model, {{202, "Renamed"}, {101, "Name"}}, state);
    CHECK(state.active == Cell{80, 202}); // reorder/rename preserve identity.
    state = {};
    view = BuildTableView(model, columns, state);
    const auto& rows = view.page_rows;
    CHECK(!MoveTableFocus(state, rows, columns, Direction::Up));
    CHECK(!MoveTableFocus(state, rows, columns, Direction::Left));
    CHECK(MoveTableFocus(state, rows, columns, Direction::Down, true));
    CHECK(state.selection == SelectionMode::Rows && state.selected_rows == std::unordered_set<Id>({80}));
    CHECK(state.anchor == Cell{});
    CHECK(MoveTableFocus(state, rows, columns, Direction::Down, true));
    CHECK(state.selected_rows == std::unordered_set<Id>({80, 10}));
    CHECK(MoveTableFocus(state, rows, columns, Direction::Up, true));
    CHECK(state.selected_rows == std::unordered_set<Id>({10})); // destination toggled off.
    CHECK(MoveTableFocus(state, rows, columns, Direction::Right, false, true));
    CHECK(state.selection == SelectionMode::Range && state.selected_rows.empty());
    CHECK(state.anchor == Cell{80, 101});
    CHECK(MoveTableFocus(state, rows, columns, Direction::Down, true, true));
    CHECK(state.selection == SelectionMode::Range); // Shift wins.
    CHECK(TableCellSelected(state, rows, columns, {80, 101}));
    CHECK(TableCellSelected(state, rows, columns, {10, 202}));
    CHECK(!TableCellSelected(state, rows, columns, {20, 101}));
    CHECK(MoveTableFocus(state, rows, columns, Direction::Left));
    CHECK(state.selection == SelectionMode::Cell && state.anchor == Cell{} && state.selected_rows.empty());
    CHECK(TableCellSelected(state, rows, columns, state.active));
    CHECK(!TableCellSelected(state, rows, columns, {80, 101}));
    state.active = {10, 202};
    CHECK(!ActivateTableCell(state, model) && !state.editing);
    state.active = {10, 101};
    CHECK(!ActivateTableCell(state, model) && state.editing);
    CHECK(state.draft == "alpha");
    state.draft = "edited";
    CHECK(app.names[10] == "alpha" && app.commits == 0);
    CHECK(!MoveTableFocus(state, rows, columns, Direction::Down));
    CHECK(ActivateTableCell(state, model));
    CHECK(!state.editing && app.names[10] == "edited" && app.commits == 1);
    ActivateTableCell(state, model);
    state.draft = "rejected";
    CHECK(!ActivateTableCell(state, model) && state.editing && app.names[10] == "edited");
    CancelTableEdit(state);
    CHECK(!state.editing && app.commits == 2);
    ActivateTableCell(state, model);
    app.allow = false;
    CHECK(!ActivateTableCell(state, model) && !state.editing && app.commits == 2);
    app.allow = true;
    ActivateTableCell(state, model);
    state.filters[101].SetQuery("gamma");
    BuildTableView(model, columns, state);
    CHECK(!state.editing && state.active == Cell{20, 101});
    CHECK(app.commits == 2);
    state.filters[101].SetQuery("nothing");
    view = BuildTableView(model, columns, state);
    CHECK(view.page_count == 0 && view.page_rows.empty() && state.active == Cell{});
    CHECK(!MoveTableFocus(state, {}, columns, Direction::Down));
    bool threw = false;
    app.order = {1, 1};
    try { BuildTableView(model, columns, state); } catch (const std::invalid_argument&) { threw = true; }
    CHECK(threw);
    app.order.clear();
    threw = false;
    try { BuildTableView(model, {{0, "invalid"}}, state); } catch (const std::invalid_argument&) { threw = true; }
    CHECK(threw);
    threw = false;
    try { BuildTableView({}, columns, state); } catch (const std::invalid_argument&) { threw = true; }
    CHECK(threw);
}

struct Headless
{
    Headless()
    {
        ImGui::CreateContext();
        auto& io = ImGui::GetIO();
        io.IniFilename = nullptr;
        io.LogFilename = nullptr;
        io.DisplaySize = ImVec2(1024, 768);
        io.DeltaTime = 1.0f / 60.0f;
        unsigned char* pixels;
        int width, height;
        io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);
    }
    ~Headless() { ImGui::DestroyContext(); }
    void Frame(const std::function<void()>& draw)
    {
        ImGui::NewFrame();
        ImGui::SetNextWindowPos(ImVec2(10, 10), ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(800, 600), ImGuiCond_Always);
        ImGui::Begin("ControlsTest", nullptr, ImGuiWindowFlags_NoSavedSettings);
        draw();
        ImGui::End();
        ImGui::Render();
    }
    void KeyFrame(ImGuiKey key, const std::function<void()>& draw)
    {
        ImGui::GetIO().AddKeyEvent(key, true);
        Frame(draw);
        ImGui::GetIO().AddKeyEvent(key, false);
        Frame(draw);
    }
    void Click(ImVec2 point, const std::function<void()>& draw)
    {
        ImGui::GetIO().AddMousePosEvent(point.x, point.y);
        Frame(draw);
        ImGui::GetIO().AddMouseButtonEvent(ImGuiMouseButton_Left, true);
        Frame(draw);
        ImGui::GetIO().AddMouseButtonEvent(ImGuiMouseButton_Left, false);
        Frame(draw);
    }
};

void TableUndoShortcutTests()
{
    Headless headless;
    App app;
    TableUndoHistory history;
    auto model = app.Model();
    int requests = 0;
    model.undo = [&] { ++requests; return history.Undo(); };
    TableState state;
    TableOptions options;
    options.show_filters = false;
    options.size = ImVec2(700, 260);
    ImVec2 cell;
    const auto read = model.text;
    model.text = [&](Id row, Id column) {
        if (row == 40 && column == 101)
        {
            const auto p = ImGui::GetCursorScreenPos();
            cell = ImVec2(p.x + 30, p.y + ImGui::GetFrameHeight() / 2);
        }
        return read(row, column);
    };
    bool nontext_active = false;
    const auto draw = [&] {
        if (nontext_active)
        {
            const auto id = ImGui::GetID("non-text-active-item");
            ImGui::SetActiveID(id, ImGui::GetCurrentWindow());
            ImGui::KeepAliveID(id);
        }
        DrawTable("undo-table", model, columns, state, options);
    };
    const auto change = [&] {
        const auto old = app.names.at(40);
        history.Record([&, old] { app.names.at(40) = old; });
        app.names.at(40) = "changed";
    };
    const auto undo = [&] {
        ImGui::GetIO().AddKeyEvent(ImGuiMod_Ctrl, true);
        headless.Frame(draw);
        headless.KeyFrame(ImGuiKey_Z, draw);
        ImGui::GetIO().AddKeyEvent(ImGuiMod_Ctrl, false);
        headless.Frame(draw);
    };
    headless.Frame(draw); headless.Frame(draw);
    change();
    undo();
    CHECK(requests == 0 && app.names.at(40) == "changed"); // No table focus.
    headless.Click(cell, draw);
    CHECK(state.keyboard_focus);
    undo();
    CHECK(requests == 1 && app.names.at(40) == "Beta");
    change();
    headless.KeyFrame(ImGuiKey_Enter, draw);
    headless.Frame(draw);
    CHECK(state.editing);
    ImGui::GetIO().AddInputCharactersUTF8("draft");
    headless.Frame(draw);
    undo();
    CHECK(requests == 1 && state.editing && app.names.at(40) == "changed");
    headless.KeyFrame(ImGuiKey_Escape, draw);
    headless.Frame(draw);
    undo();
    CHECK(requests == 2 && app.names.at(40) == "Beta");
    change();
    state.filters[101].SetQuery("changed");
    headless.Frame(draw);
    CHECK(state.active.row == 40);
    undo();
    CHECK(requests == 3 && app.names.at(40) == "Beta");
    CHECK(state.active == Cell{}); // Undo immediately reapplies active filters.
    state.filters.clear();
    headless.Frame(draw);
    nontext_active = true;
    change();
    undo();
    CHECK(requests == 4 && app.names.at(40) == "Beta");
    headless.KeyFrame(ImGuiKey_DownArrow, draw);
    CHECK(state.active.row == 10);
    nontext_active = false;
    ImGui::ClearActiveID();
}

void HiddenColumnTests()
{
    Headless headless;
    App app;
    TableState state;
    state.active = {40, 202};
    TableOptions options;
    options.show_filters = false;
    options.flags |= ImGuiTableFlags_Hideable | ImGuiTableFlags_Reorderable;
    options.size = ImVec2(700, 260);
    const std::vector<TableColumn> hidden_columns{
        {101, "Name"}, {202, "Disabled", ImGuiTableColumnFlags_Disabled}, {303, "Other"}};
    bool hide_last = false;
    auto model = app.Model();
    const auto read = model.text;
    model.text = [&](Id row, Id column) {
        if (hide_last && row == 40 && column == 101) ImGui::TableSetColumnEnabled(2, false);
        return read(row, column);
    };
    const auto draw = [&] { DrawTable("hidden-columns", model, hidden_columns, state, options); };
    headless.Frame(draw); headless.Frame(draw);
    CHECK(state.active == Cell{40, 101});
    state.keyboard_focus = true;
    headless.KeyFrame(ImGuiKey_RightArrow, draw);
    CHECK(state.active == Cell{40, 303});
    hide_last = true;
    headless.Frame(draw); headless.Frame(draw);
    CHECK(state.active == Cell{40, 101});
    headless.KeyFrame(ImGuiKey_RightArrow, draw);
    CHECK(state.active == Cell{40, 101});
}

void WidgetTests()
{
    Headless headless;
    ComboState combo;
    Id selected = 1;
    const std::vector<ComboItem> items{{1, "Alpha"}, {2, "Beta"}, {3, "Gamma"}};
    bool open_request = false;
    const auto draw_combo = [&]
    {
        if (open_request)
        {
            const ImGuiID id = ImGui::GetID("Combo");
            ImGui::OpenPopupEx(ImHashStr("##ComboPopup", 0, id));
            open_request = false;
        }
        FilteredCombo("Combo", selected, items, combo);
    };
    headless.Frame(draw_combo);
    open_request = true;
    headless.Frame(draw_combo);
    headless.Frame(draw_combo); // apply focus request.
    CHECK(combo.open && selected == 1);
    headless.KeyFrame(ImGuiKey_DownArrow, draw_combo);
    CHECK(combo.candidate == 2 && selected == 1);
    headless.KeyFrame(ImGuiKey_Enter, draw_combo);
    CHECK(!combo.open && selected == 2);
    open_request = true;
    headless.Frame(draw_combo);
    headless.Frame(draw_combo);
    headless.KeyFrame(ImGuiKey_DownArrow, draw_combo);
    CHECK(combo.candidate == 3 && selected == 2);
    headless.KeyFrame(ImGuiKey_Escape, draw_combo);
    CHECK(!combo.open && selected == 2);
    open_request = true;
    headless.Frame(draw_combo);
    headless.Frame(draw_combo);
    headless.KeyFrame(ImGuiKey_UpArrow, draw_combo);
    headless.KeyFrame(ImGuiKey_Tab, draw_combo);
    CHECK(!combo.open && selected == 1);
    open_request = true;
    headless.Frame(draw_combo);
    headless.Frame(draw_combo);
    // Filter has keyboard focus; editing and horizontal caret keys still work.
    ImGui::GetIO().AddInputCharactersUTF8("Beta");
    headless.Frame(draw_combo);
    CHECK(combo.filter.Query() == "Beta" && combo.candidate == 2 && selected == 1);
    headless.KeyFrame(ImGuiKey_Home, draw_combo);
    ImGui::GetIO().AddInputCharactersUTF8("x");
    headless.Frame(draw_combo);
    CHECK(combo.filter.Query() == "xBeta");
    headless.KeyFrame(ImGuiKey_Delete, draw_combo);
    CHECK(combo.filter.Query() == "xeta");
    headless.KeyFrame(ImGuiKey_Escape, draw_combo);
    CHECK(selected == 1);
    combo.filter.SetQuery("");
    open_request = true;
    headless.Frame(draw_combo);
    headless.Frame(draw_combo);
    headless.KeyFrame(ImGuiKey_DownArrow, draw_combo);
    CHECK(combo.open && combo.candidate == 2 && selected == 1);
    headless.Click(ImVec2(950, 700), draw_combo);
    CHECK(!combo.open && selected == 1);

    TextFilter clear_filter("alpha");
    ImVec2 clear_position;
    const auto draw_filter = [&]
    {
        FilterInput("filter", clear_filter);
        const ImVec2 p = ImGui::GetItemRectMin(), q = ImGui::GetItemRectMax();
        clear_position = ImVec2((p.x + q.x) / 2, (p.y + q.y) / 2);
    };
    headless.Frame(draw_filter);
    headless.Frame(draw_filter);
    headless.Click(clear_position, draw_filter);
    CHECK(clear_filter.Query().empty());

    App app;
    TableState table;
    TableOptions options;
    options.size = ImVec2(700, 260);
    auto ui_model = app.Model();
    const auto read = ui_model.text;
    ImVec2 first_cell;
    ui_model.text = [&](Id row, Id column)
    {
        if (row == 40 && column == 101)
        {
            const auto p = ImGui::GetCursorScreenPos();
            first_cell = ImVec2(p.x + 30, p.y + ImGui::GetFrameHeight() / 2);
        }
        return read(row, column);
    };
    const auto draw_table = [&] { DrawTable("table", ui_model, columns, table, options); };
    headless.Frame(draw_table);
    headless.Frame(draw_table);
    headless.Click(first_cell, draw_table);
    CHECK(table.keyboard_focus && table.active == Cell{40, 101});
    headless.KeyFrame(ImGuiKey_DownArrow, draw_table);
    CHECK(table.active == Cell{10, 101});
    headless.KeyFrame(ImGuiKey_Enter, draw_table);
    CHECK(table.editing);
    headless.Frame(draw_table);
    ImGui::GetIO().AddInputCharactersUTF8("same-frame");
    headless.KeyFrame(ImGuiKey_Enter, draw_table);
    CHECK(!table.editing && app.commits == 1);
    CHECK(app.names[10].find("same-frame") != std::string::npos);
    headless.KeyFrame(ImGuiKey_Enter, draw_table);
    CHECK(table.editing);
    ImGui::GetIO().AddInputCharactersUTF8("new");
    headless.Frame(draw_table);
    CHECK(table.editing && app.commits == 1);
    headless.KeyFrame(ImGuiKey_Enter, draw_table);
    CHECK(!table.editing && app.commits == 2);
    headless.KeyFrame(ImGuiKey_Enter, draw_table);
    CHECK(table.editing);
    headless.KeyFrame(ImGuiKey_Escape, draw_table);
    CHECK(!table.editing && app.commits == 2);
    headless.KeyFrame(ImGuiKey_Enter, draw_table);
    CHECK(table.editing);
    headless.Click(ImVec2(950, 700), draw_table);
    CHECK(!table.editing && !table.keyboard_focus && app.commits == 2);
    // Large data: only clipped page rows are asked to render, never all values.
    int text_reads = 0;
    std::vector<Id> big_rows;
    for (Id i = 1; i <= 10000; ++i) big_rows.push_back(i);
    TableModel big{[&] { return big_rows; }, [&](Id, Id) { ++text_reads; return std::string("cell"); }, {}, {}};
    TableState big_state;
    big_state.page_size = 1000;
    const auto big_draw = [&] { DrawTable("big", big, columns, big_state, options); };
    headless.Frame(big_draw);
    text_reads = 0;
    headless.Frame(big_draw);
    CHECK(text_reads > 0 && text_reads < 100);
}
}

int main()
{
    try
    {
        FilterTests();
        ComboTests();
        TableTests();
        UndoTests();
        TableUndoShortcutTests();
        HiddenColumnTests();
        WidgetTests();
    }
    catch (const std::exception& ex)
    {
        ++failures;
        std::fprintf(stderr, "Unexpected exception: %s\n", ex.what());
    }
    std::printf("controls: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
