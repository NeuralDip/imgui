#pragma once
#include "imgui.h"
#include "imgui_rich_md/rich_md.h"
#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <vector>
#include <filesystem>

namespace SvImGui {
using MarkdownId = uint64_t;
enum class MarkdownMode { Editor, ReducedEdit, RenderOnly };
struct MarkdownPolicy {
    MarkdownMode mode = MarkdownMode::RenderOnly;
    bool immutable = false;
    bool renderOnlyTaskToggle = false;
    bool automaticHighlight = true;
    // Editor mode only: which parts of the widget are drawn. Both default to true (the editor with the
    // rendered preview under it). A host that lays the two out side by side (e.g. in a resizable split)
    // calls MarkdownWidget twice for the same document: once with showPreview = false (the editor) and
    // once with mode = RenderOnly (the preview). showPreview = false also hides the preview in RenderOnly.
    bool showEditor = true;
    bool showPreview = true;
};
enum class MarkdownBlockKind { Paragraph, Heading, List, Quote, Table, Code, Divider };
enum class MarkdownBlockRole { Block, ListItem, TableHead, TableBody, TableRow, TableCell };
struct MarkdownBlock {
    MarkdownId id = 0;
    size_t begin = 0, end = 0;
    MarkdownBlockKind kind = MarkdownBlockKind::Paragraph;
    std::vector<MarkdownBlock> children; // md4c nested containers/items/rows/cells.
    MarkdownBlockRole role = MarkdownBlockRole::Block;
    unsigned headingLevel = 0;
};
struct MarkdownTask {
    MarkdownId id = 0, block = 0;
    uint64_t version = 0;
    size_t marker = 0; // md4c's task_mark_offset: the single byte inside [ ]/[x].
    bool checked = false;
    char checkedSpelling = 'x'; // Retains an imported uppercase X across uncheck/recheck.
};
struct MarkdownSnapshot {
    std::string source;
    std::vector<MarkdownBlock> blocks;
    std::vector<MarkdownTask> tasks;
};
struct MarkdownTransaction {
    uint64_t fromVersion = 0, toVersion = 0;
    std::vector<MarkdownId> targets;
    MarkdownSnapshot before, after;
    std::string description;
    bool taskOnly = false;
};
// Application owns this entire model, including history. Modify it only through this API,
// or reinitialize after external replacement. IDs supplied by allocateId must be nonzero
// and unique for this document's entire lifetime (including removed/undone objects).
// Blocks are top-level structured units; lists/quotes/tables/fences are never split on
// internal blank lines. The append sentinel is virtual and never occurs in source/blocks.
// Import and edits reject md4c HTML events other than balanced exact restricted
// <span data-md-color='#RRGGBB'>...</span>. HTML inside literal inline/fenced code,
// escaped entities and angle-bracket http(s) autolinks remain valid source.
struct MarkdownDocument {
    MarkdownId id = 0, sentinelId = 0;
    uint64_t version = 0;
    bool editable = true;
    std::string source;
    std::vector<MarkdownBlock> blocks;
    std::vector<MarkdownTask> tasks;
    std::vector<MarkdownTransaction> undo, redo;
    std::function<MarkdownId()> allocateId;
};
// Reinitializing the same document ID preserves its application-owned editable
// flag; initializing a different ID starts a new editable document.
// Input is strict UTF-8, not an ANSI/system-codepage string; offsets are UTF-8 bytes.
// Language-independent storage does not imply font coverage (see MarkdownServices).
bool InitializeMarkdown(MarkdownDocument&, MarkdownId documentId, const std::string& utf8,
                        std::function<MarkdownId()> allocateId);
bool MarkdownCanEdit(const MarkdownDocument&, const MarkdownPolicy&, bool task = false);
bool ReplaceMarkdown(MarkdownDocument&, const MarkdownPolicy&, uint64_t expectedVersion,
                     size_t begin, size_t end, const std::string& replacement,
                     const char* description = "Edit");
bool ToggleMarkdownTask(MarkdownDocument&, const MarkdownPolicy&, const MarkdownTask&);
bool UndoMarkdown(MarkdownDocument&, const MarkdownPolicy&);
bool RedoMarkdown(MarkdownDocument&, const MarkdownPolicy&);
bool InsertMarkdown(MarkdownDocument&, const MarkdownPolicy&, MarkdownId beforeBlock,
                    const std::string& utf8); // 0 or sentinelId appends; also multiline paste.
bool RemoveMarkdownBlock(MarkdownDocument&, const MarkdownPolicy&, MarkdownId);
// Reordering inserts only necessary blank-line separators; refuses a destination
// where CommonMark would fuse distinct structured units (e.g. two same-marker lists).
bool MoveMarkdownBlock(MarkdownDocument&, const MarkdownPolicy&, MarkdownId, MarkdownId before);
// Safe split boundaries: paragraph UTF-8 positions; heading text; complete interior
// fenced-code lines (repeat fence/language); quote child blocks; immediate list
// items (alternate a valid GFM marker to keep two containers); table body rows
// (repeat the header). Splits reject partial nested structures and atomic dividers.
// Merge requires adjacent compatible siblings: matching kinds, matching code
// language or table headers. Nested list items may merge at complete boundaries.
bool SplitMarkdownBlock(MarkdownDocument&, const MarkdownPolicy&, MarkdownId, size_t sourceOffset);
bool MergeMarkdownBlock(MarkdownDocument&, const MarkdownPolicy&, MarkdownId first);
std::vector<MarkdownId> FullySelectedMarkdownBlocks(const MarkdownDocument&, size_t begin, size_t end);
enum class MarkdownFormat { Bold, Italic, Color, Link, Code };
bool FormatMarkdown(MarkdownDocument&, const MarkdownPolicy&, uint64_t version,
                    size_t begin, size_t end, MarkdownFormat, const std::string& argument = "");
enum class MarkdownComponent { H1, H2, H3, H4, Paragraph, Bullet, Numbered, Task,
                               Divider, Table, Code, Link, Image, Object };
std::string MarkdownComponentSource(MarkdownComponent);

struct MarkdownCommand { std::string action, id; };
// Exact cmd://action?id=value only. Percent escapes decode strict UTF-8; '+' is
// literal, not form-url-encoded whitespace. No missing/duplicate/extra query keys.
bool ParseMarkdownCommand(const std::string&, MarkdownCommand&);
bool IsMarkdownWebUrl(const std::string&);
using MarkdownActionRegistry = std::map<std::string, std::function<void(const std::string&)>>;
bool QueueMarkdownCommand(const std::string&, const MarkdownActionRegistry&,
                          std::vector<MarkdownCommand>&);
// Call AFTER widget iteration. Registry is borrowed, never retained by the extension.
void DispatchMarkdownCommands(std::vector<MarkdownCommand>&, const MarkdownActionRegistry&);

struct MarkdownImagePolicy {
    std::vector<std::filesystem::path> approvedRoots;
    uint32_t maxDimension = 16384;
    uint64_t maxBytes = 64ull * 1024 * 1024;
};
struct MarkdownImageAsset {
    std::filesystem::path canonicalPath;
    std::vector<unsigned char> encoded;
    int width = 0, height = 0;
};
// Canonical existing local files only; rejects remote/UNC/device/ADS paths, traversal
// outside roots and symlink escapes. stbi_info checks dimensions BEFORE any decode.
// Application must keep approved roots trusted against concurrent symlink replacement.
bool ReadMarkdownImage(const std::string& encodedUtf8Path, const MarkdownImagePolicy&,
                       MarkdownImageAsset&, std::string* error = nullptr);
struct MarkdownHighlight {
    size_t begin = 0, end = 0;
    ImVec4 foreground = ImVec4(0.6f, 0.8f, 1.f, 1.f);
    ImVec4 background = ImVec4(0.2f, 0.4f, 0.7f, 0.15f);
    bool bold = false, italic = false, monospace = false;
};
// Bounded markdown tokens only: H1-H4, emphasis/strike/code, fence delimiter+label,
// links/URLs/images/cmd tokens, tasks, table header+divider and thematic dividers.
// Never classifies fenced code interiors or programming-language tokens.
// Implemented in sv_markdown_highlight.cpp: md4c-confirmed semantic ranges plus
// source delimiter recovery. Textless-block fallback can be quadratic; the widget
// computes and caches this derived presentation only once per document version.
std::vector<MarkdownHighlight> MarkdownHighlights(const std::string&);
struct MarkdownWidgetState {
    MarkdownId boundDocument = 0;
    MarkdownId activeBlock = 0; // unused by the editor now (it always edits the whole document); kept for compatibility
    uint64_t bufferVersion = ~uint64_t(0);
    std::string editBuffer;
    size_t selectionBegin = 0, selectionEnd = 0;
    size_t caret = 0;
    MarkdownId insertBefore = 0;
    bool formattingRequested = false;
    // Selection toolbar (floating window next to the end of the selection, never steals focus from the editor).
    bool formatToolbarOpen = false;
    bool formatToolbarFocused = false; // measured by the toolbar window itself, used on the next frame
    bool formatToolbarHovered = false;
    char linkTarget[1024] = "https://";
    float color[3] = {1.f, 0.4f, 0.2f};
    std::vector<MarkdownCommand> queuedCommands;
    uint64_t highlightVersion = ~uint64_t(0);
    std::vector<MarkdownHighlight> highlightCache; // Derived presentation only.
    std::string status;
};
struct MarkdownServices {
    // Fonts belong to the host's RichMd context, not the document. Before its first use,
    // configure MarkdownOptions::fontOptions: fontBasePath for styled text, codeFontPath
    // for source/inline/fenced code, and mergeFonts for additional Unicode coverage.
    // Changing ImGui's default font alone does not change these Markdown fonts.
    // The bundled fonts cover common Greek/Cyrillic via a code-font text fallback,
    // not all Unicode. Ship suitable fonts for other scripts (e.g. Noto CJK).
    // Use a renderer backend supporting dynamic font textures (ImGui 1.92+); no
    // explicit glyph ranges are needed. Glyph coverage does not provide complex
    // script shaping/bidi. Non-BMP text needs IMGUI_USE_WCHAR32 consistently in all targets.
    RichMd::Context* renderer = nullptr; // Application-created dedicated context; borrowed.
    const MarkdownActionRegistry* actions = nullptr;
    const MarkdownImagePolicy* images = nullptr;
    // Receives bounded, validated encoded bytes for RGBA8 decoding. Decode/upload/cache are host-owned;
    // no callback is made for a prohibited asset. Return nullopt for an alt placeholder.
    std::function<std::optional<RichMd::MarkdownImage>(const MarkdownImageAsset&)> image;
    std::function<void(const std::string&)> openWebUrl; // empty: OS default browser.
};
// Requires ImGui frame and dedicated RichMd context. Uses RenderRaw, never Render(),
// file loading or transclusion resolution. Widget state belongs to caller; source,
// blocks and history live only in document. Returns whether source changed.
// Editor presents ONE multiline source box for the whole document that fills the available area
// (plus a raw preview below it unless showPreview is false), a selection toolbar and a gutter on the
// left of the box: a '+' on the first line of every block inserts a block there (right-click it for
// delete / move / split / merge) and a last '+' appends. There are no per-block edit buttons. Undo / redo are
// keyboard shortcuts of the editor (Ctrl+Z, Ctrl+Y / Ctrl+Shift+Z) while its source box (or its window)
// has the focus; there are no buttons.
// The selection toolbar appears when a mouse selection is released (or from the "Format selected text"
// button) without taking the focus: the selection stays live (copy / cut / delete / typing work) and
// any key press closes the toolbar. See MarkdownPolicy::showEditor / showPreview for split layouts. Cross-block contiguous ranges may be supplied
// explicitly through state.selectionBegin/End; mouse selection is local to an editor.
// Selection always uses the current context's ImGuiCol_TextSelectedBg.
// Nested children expose parser hierarchy and line envelopes; cross-parent moves
// and partial nested splits are rejected. Presentation is cached per source version;
// source font decoration preserves input glyph advances. Rendered fences are plain
// monospaced. Callback exceptions propagate only after RenderRaw completes, with
// borrowed hooks, renderer context and widget IDs restored.
bool MarkdownWidget(MarkdownDocument&, MarkdownWidgetState&, const MarkdownPolicy&, const MarkdownServices&);
}