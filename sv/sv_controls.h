#pragma once

#include "imgui.h"
#include <cstddef>
#include <cstdint>
#include <deque>
#include <functional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

// Opt-in controls. Include this header and submit widgets inside an ImGui frame.
// All models/state below belong to the application; no widget-static state exists.
// IDs must be unique, nonzero, stable uint64_t values, never display indices.
namespace SvImGui
{
using Id = std::uint64_t;

// UTF-8, locale-independent Unicode 14.0 default full case folding (including
// expansions, e.g. sharp-s -> ss). No normalization/accent stripping: composed
// and decomposed spellings remain distinct. Invalid UTF-8 bytes are treated as
// distinct opaque values, never read past the supplied view.
std::u32string FoldCase(std::string_view text);

// Literal grammar: comma separates OR alternatives; + separates required AND
// terms; - introduces a forbidden NOT term, all within an alternative.
// Thus "red + car - truck, blue" means (red AND car AND NOT truck) OR blue.
// Whitespace surrounding terms is trimmed; internal whitespace is literal.
// Double quotes protect operators/whitespace, backslash escapes the next byte.
// Quote/escape operators in literal names ("a-b", a\-b, "C++").
// A leading + is optional; all positive terms in an alternative are required.
// NOT-only alternatives match unless excluded. Empty alternatives/terms are
// ignored; a query with no terms matches everything. Unclosed quotes consume
// through end; a trailing backslash is literal. No regex or stock filter changes.
class TextFilter
{
public:
    TextFilter() = default;
    explicit TextFilter(std::string query) { SetQuery(std::move(query)); }
    void SetQuery(std::string query);
    const std::string& Query() const { return query_; }
    bool Active() const { return !alternatives_.empty(); }
    bool Matches(std::string_view text) const;
private:
    struct Term { std::u32string text; bool exclude = false; };
    std::string query_;
    std::vector<std::vector<Term>> alternatives_;
};

// Input uses ImGuiCol_TextSelectedBg through stock InputText. Active fields show
// an X button. Return true only when query changes. No fixed-size input limit.
bool FilterInput(const char* label, TextFilter& filter, float width = 0.0f);

struct ComboItem { Id id = 0; std::string label; };
enum class ComboAction { Up, Down, Commit, Cancel };
struct ComboState
{
    bool open = false;
    Id opening = 0, candidate = 0;
    TextFilter filter;
};
std::vector<Id> ComboVisible(const std::vector<ComboItem>& items, const ComboState& state);
void OpenCombo(ComboState& state, Id committed, const std::vector<ComboItem>& items);
void ReconcileCombo(ComboState& state, const std::vector<ComboItem>& items);
// Returns true on a commit that changes committed. Cancel never publishes.
bool StepCombo(ComboState& state, ComboAction action, const std::vector<ComboItem>& items, Id& committed);
// Mouse clicks highlight only; Enter/Tab commit, Escape/outside click cancel.
// Up/Down do not wrap, and do not steal Left/Right/Home/End/editing from input.
// Application must not externally change committed during an open transaction.
bool FilteredCombo(const char* label, Id& committed, const std::vector<ComboItem>& items,
                   ComboState& state, bool show_filter = true);

struct TableColumn
{
    Id id = 0;
    std::string label;
    ImGuiTableColumnFlags flags = ImGuiTableColumnFlags_None;
};
// Instantiate in the APPLICATION, one per affected table. Record inverse
// mutations only after successful user commits (not drafts/rejections/undo).
// Actions capture stable IDs and app-owned data lifetimes, never visible indices.
// Capacity cannot be less than the required 50 prior committed mutations.
class TableUndoHistory
{
public:
    explicit TableUndoHistory(std::size_t capacity = 50);
    void Record(std::function<void()> undo);
    bool Undo();
    std::size_t Size() const { return actions_.size(); }
    void Clear() { actions_.clear(); }
private:
    std::size_t capacity_;
    std::deque<std::function<void()>> actions_;
};
struct TableModel
{
    // Callbacks are borrowed for the duration of a call. No authoritative cell
    // data is retained. Rows and columns must have unique nonzero stable IDs.
    std::function<std::vector<Id>()> rows;
    std::function<std::string(Id row, Id column)> text;
    std::function<bool(Id row, Id column)> editable;
    // Return false to reject a commit, leaving the editor open with its draft.
    std::function<bool(Id row, Id column, const std::string&)> commit;
    // Application-owned history must retain at least 50 successful user
    // mutations, including changes initiated outside the cell editor.
    // Return true only if one committed mutation was undone.
    std::function<bool()> undo;
};
struct Cell
{
    Id row = 0, column = 0;
    bool operator==(const Cell& rhs) const { return row == rhs.row && column == rhs.column; }
    bool operator!=(const Cell& rhs) const { return !(*this == rhs); }
};
enum class SelectionMode { Cell, Rows, Range };
enum class Direction { Up, Down, Left, Right };
struct TableState
{
    std::unordered_map<Id, TextFilter> filters;
    Id sort_column = 0;
    bool sort_descending = false;
    std::size_t page = 0, page_size = 0; // 0 page_size means all filtered rows.
    SelectionMode selection = SelectionMode::Cell;
    Cell active, anchor;
    std::unordered_set<Id> selected_rows;
    bool editing = false, focus_editor = false;
    Cell editing_cell;
    std::string draft; // Transient draft only; authoritative value stays in app.
    bool keyboard_focus = false; // Claimed by clicking/focusing a table cell.
};
struct TableView
{
    std::vector<Id> filtered_sorted; // ID-only projection, never a data copy.
    std::vector<Id> page_rows;
    std::size_t page_count = 0;
};
// Deterministic pipeline: all column filters -> stable Unicode folded text sort
// (ties retain app row order) -> clamp page -> page. DrawTable then clips page.
// Absent column filters/sort IDs are ignored. Throws invalid_argument for
// duplicate/zero IDs or missing required rows/text callbacks.
TableView BuildTableView(const TableModel& model, const std::vector<TableColumn>& columns, TableState& state);
void ReconcileTable(TableState& state, const std::vector<Id>& rows, const std::vector<TableColumn>& columns);
// Rows/columns must describe the current navigation order (widget uses page).
// Plain arrows select one cell; Ctrl+Up/Down toggles the destination row;
// Shift+arrows extend a cell rectangle from anchor. Shift wins over Ctrl.
// Entering one mode clears the other two, no wrapping. While editing arrows
// belong to InputText instead. Ctrl+Left/Right behave as plain cell movement.
bool MoveTableFocus(TableState& state, const std::vector<Id>& rows,
                    const std::vector<TableColumn>& columns, Direction direction,
                    bool ctrl = false, bool shift = false);
bool TableCellSelected(const TableState& state, const std::vector<Id>& rows,
                       const std::vector<TableColumn>& columns, Cell cell);
// Enter begins an editable cell's transient draft or commits existing draft.
// Returns true only for an accepted commit; Escape cancels without a callback.
bool ActivateTableCell(TableState& state, const TableModel& model);
void CancelTableEdit(TableState& state);
// Does not undo while a draft is being edited. No history/data retained in UI.
bool UndoTableMutation(TableState& state, const TableModel& model);

struct TableOptions
{
    ImVec2 size = ImVec2(0, 0);
    bool show_filters = true;
    bool show_pagination = true;
    ImGuiTableFlags flags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollY;
};
// Uniform-height, single-line cells (embedded newlines render as spaces).
// Application controls styling. Filtered headers use normal Text color while
// inactive headers use TextDisabled, plus an explicit [F] marker.
// Clicking a header toggles one sort column, clicking a cell claims keyboard
// focus. Tab moves focus away; table shortcuts run only while it owns focus.
// Enter commits; rejected edits stay open; Escape/outside click cancel drafts.
// Removing/filtering/paging away an edited cell cancels it without publishing.
// Callbacks must not mutate row/column identity during this function.
// ImGui uses 32-bit hashes internally; full 64-bit IDs are pushed as strings.
bool DrawTable(const char* label, const TableModel& model,
               const std::vector<TableColumn>& columns, TableState& state,
               const TableOptions& options = {});
}
