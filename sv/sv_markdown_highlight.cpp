#include "sv_markdown.h"
#include "md4c.h"
#include <algorithm>
#include <climits>
#include <cstdint>
#include <limits>
#include <string_view>

// This translation unit replaces the old lexical MarkdownHighlights definition.
// Recognition belongs entirely to md4c, using the same flags as the document
// parser. Source lexing below only recovers the delimiters of confirmed nodes.
// md4c exposes source text pointers but does not expose delimiter offsets; some
// normalized strings are temporary buffers. Never subtract unrelated pointers.
//
// For textless syntax (empty headings/fences/links, HR) a bounded candidate is
// verified by parsing a source probe. This conservative fallback avoids treating
// syntax-looking text in reference definitions, HTML or code as visible syntax.
// List-contained fence closers are similarly verified because a list may end
// an unclosed fence implicitly. Many such nodes can therefore take quadratic
// time. Results are presentation byte ranges, NOT source-edit spans.
// No UTF-8 decoding or normalization is performed: offsets preserve source bytes.
namespace SvImGui
{
namespace
{
constexpr std::size_t Missing = std::numeric_limits<std::size_t>::max();
constexpr unsigned Flags = MD_FLAG_TABLES | MD_FLAG_TASKLISTS |
                           MD_FLAG_STRIKETHROUGH | MD_FLAG_PERMISSIVEURLAUTOLINKS;
bool Blank(char c) { return c == ' ' || c == '\t'; }
bool White(char c) { return Blank(c) || c == '\r' || c == '\n'; }
std::size_t LineStart(const std::string& s, std::size_t p)
{
    p = std::min(p, s.size());
    while (p && s[p - 1] != '\n' && s[p - 1] != '\r') --p;
    return p;
}
std::size_t LineEnd(const std::string& s, std::size_t p)
{
    while (p < s.size() && s[p] != '\r' && s[p] != '\n') ++p;
    return p;
}
std::size_t NextLine(const std::string& s, std::size_t p)
{
    p = LineEnd(s, p);
    if (p < s.size() && s[p] == '\r') ++p;
    if (p < s.size() && s[p] == '\n') ++p;
    return p;
}
std::size_t TrimEnd(const std::string& s, std::size_t begin, std::size_t end)
{
    while (end > begin && Blank(s[end - 1])) --end;
    return end;
}
bool Escaped(const std::string& s, std::size_t p)
{
    std::size_t n = 0;
    while (p && s[--p] == '\\') ++n;
    return (n & 1) != 0;
}
std::size_t Run(const std::string& s, std::size_t p, char c)
{
    const auto begin = p;
    while (p < s.size() && s[p] == c) ++p;
    return p - begin;
}
std::size_t PointerOffset(const std::string& source, const char* p, std::size_t n)
{
    const auto base = reinterpret_cast<std::uintptr_t>(source.data());
    const auto value = reinterpret_cast<std::uintptr_t>(p);
    if (!p || value < base || value - base > source.size()) return Missing;
    const auto offset = static_cast<std::size_t>(value - base);
    return n <= source.size() - offset ? offset : Missing;
}
// Possible content starts after quote/list prefixes. A confirmed leaf decides
// which prefix is appropriate; e.g. "- - -" is tested as an HR before skipping
// any apparent list markers. This also supports nested quoted/list fences.
std::vector<std::size_t> Starts(const std::string& s, std::size_t line)
{
    const auto end = LineEnd(s, line);
    std::vector<std::size_t> starts;
    auto p = line;
    while (p < end && Blank(s[p])) ++p;
    for (;;)
    {
        starts.push_back(p);
        if (p >= end) break;
        auto next = p;
        if (s[p] == '>') ++next;
        else if ((s[p] == '-' || s[p] == '+' || s[p] == '*') &&
                 p + 1 < end && Blank(s[p + 1])) ++next;
        else if (s[p] >= '0' && s[p] <= '9')
        {
            while (next < end && next - p < 9 && s[next] >= '0' && s[next] <= '9') ++next;
            if (next >= end || (s[next] != '.' && s[next] != ')') ||
                next + 1 >= end || !Blank(s[next + 1])) break;
            ++next;
        }
        else break;
        if (next < end && !Blank(s[next]) && s[p] != '>') break;
        while (next < end && Blank(s[next])) ++next;
        if (next == p) break;
        p = next;
    }
    return starts;
}
unsigned QuoteDepth(const std::string& s, std::size_t line, std::size_t stop)
{
    unsigned depth = 0;
    for (auto p = line; p < stop; ++p) if (s[p] == '>') ++depth;
    return depth;
}
struct Bounds
{
    std::size_t first = Missing, last = 0;
    void Add(std::size_t begin, std::size_t end)
    {
        first = std::min(first, begin);
        last = std::max(last, end);
    }
};
enum class ProbeKind { Heading, Fence, Link, Code, Visible, ClosingFence };
struct Probe
{
    const std::string& source;
    std::size_t marker;
    ProbeKind kind;
    unsigned heading = 0;
    bool found = false;
    std::size_t target_code = 0, code_count = 0, active_code = 0;
    std::vector<MD_BLOCKTYPE> blocks;
    std::vector<MD_SPANTYPE> spans;
    static int EnterBlock(MD_BLOCKTYPE type, void* detail, void* user)
    {
        auto& p = *static_cast<Probe*>(user);
        p.blocks.push_back(type);
        if (type == MD_BLOCK_CODE) p.active_code = ++p.code_count;
        if (type == MD_BLOCK_CODE && p.kind == ProbeKind::Fence)
        {
            const auto& info = static_cast<MD_BLOCK_CODE_DETAIL*>(detail)->info;
            const auto at = PointerOffset(p.source, info.text, info.size);
            if (at != Missing && at <= p.marker && p.marker < at + info.size) p.found = true;
        }
        if (type == MD_BLOCK_H) p.heading = static_cast<MD_BLOCK_H_DETAIL*>(detail)->level;
        return 0;
    }
    static int LeaveBlock(MD_BLOCKTYPE type, void*, void* user)
    {
        auto& p = *static_cast<Probe*>(user);
        if (type == MD_BLOCK_CODE) p.active_code = 0;
        p.blocks.pop_back();
        return 0;
    }
    static int EnterSpan(MD_SPANTYPE type, void*, void* user)
    {
        static_cast<Probe*>(user)->spans.push_back(type);
        return 0;
    }
    static int LeaveSpan(MD_SPANTYPE, void*, void* user)
    {
        static_cast<Probe*>(user)->spans.pop_back();
        return 0;
    }
    static int Text(MD_TEXTTYPE type, const char* text, MD_SIZE size, void* user)
    {
        auto& p = *static_cast<Probe*>(user);
        const auto at = PointerOffset(p.source, text, size);
        if (at == Missing || at > p.marker || p.marker >= at + size) return 0;
        const auto block = [&](MD_BLOCKTYPE t) { return std::find(p.blocks.begin(), p.blocks.end(), t) != p.blocks.end(); };
        const auto span = [&](MD_SPANTYPE t) { return std::find(p.spans.begin(), p.spans.end(), t) != p.spans.end(); };
        if (p.kind == ProbeKind::Heading && block(MD_BLOCK_H)) p.found = true;
        if (p.kind == ProbeKind::Link && (span(MD_SPAN_A) || span(MD_SPAN_IMG))) p.found = true;
        if (p.kind == ProbeKind::Code && span(MD_SPAN_CODE)) p.found = true;
        if (p.kind == ProbeKind::ClosingFence && type == MD_TEXT_CODE &&
            p.active_code == p.target_code) p.found = true;
        if (p.kind == ProbeKind::Visible && type != MD_TEXT_HTML && type != MD_TEXT_CODE &&
            !block(MD_BLOCK_HTML) && !block(MD_BLOCK_CODE)) p.found = true;
        return 0;
    }
};
bool Confirm(const std::string& source, std::size_t at, std::size_t erase,
             const std::string& replacement, ProbeKind kind, std::size_t target_code = 0)
{
    if (at > source.size() || erase > source.size() - at) return false;
    std::string modified = source;
    modified.replace(at, erase, replacement);
    if (modified.size() > UINT_MAX) return false;
    auto marker = at;
    while (marker - at < replacement.size() && White(replacement[marker - at])) ++marker;
    Probe probe{modified, marker, kind};
    probe.target_code = target_code;
    MD_PARSER parser{};
    parser.flags = Flags;
    parser.enter_block = Probe::EnterBlock;
    parser.leave_block = Probe::LeaveBlock;
    parser.enter_span = Probe::EnterSpan;
    parser.leave_span = Probe::LeaveSpan;
    parser.text = Probe::Text;
    return md_parse(modified.data(), static_cast<MD_SIZE>(modified.size()), &parser, &probe) == 0 && probe.found;
}
struct SpanFrame : Bounds
{
    MD_SPANTYPE type = MD_SPAN_EM;
    std::size_t before = 0, attribute = Missing;
    bool autolink = false;
};
struct BlockFrame : Bounds
{
    MD_BLOCKTYPE type = MD_BLOCK_DOC;
    std::size_t before = 0, info = Missing;
    unsigned level = 0;
    char fence = 0;
    bool in_list = false;
    std::size_t code_ordinal = 0;
};
struct Highlighter
{
    const std::string& source;
    std::vector<MarkdownHighlight> output;
    std::vector<SpanFrame> spans;
    std::vector<BlockFrame> blocks;
    std::size_t cursor = 0;
    std::size_t code_count = 0;

    void Add(std::size_t begin, std::size_t end, int kind = 0)
    {
        if (begin >= end || end > source.size()) return;
        MarkdownHighlight h;
        h.begin = begin;
        h.end = end;
        h.bold = kind == 1;
        h.italic = kind == 2;
        h.monospace = kind == 3;
        if (kind == 1) h.foreground = ImVec4(1.f, .7f, .3f, 1.f);
        if (kind == 2) h.foreground = ImVec4(.7f, 1.f, .65f, 1.f);
        if (kind == 3) h.foreground = ImVec4(.95f, .7f, .85f, 1.f);
        output.push_back(h);
    }
    void Include(std::size_t begin, std::size_t end)
    {
        for (auto& span : spans) span.Add(begin, end);
        for (auto& block : blocks) block.Add(begin, end);
        cursor = std::max(cursor, end);
    }
    std::size_t BracketEnd(std::size_t begin) const
    {
        unsigned depth = 0;
        for (auto p = begin; p < source.size(); ++p)
        {
            if (source[p] == '\\' && p + 1 < source.size()) { ++p; continue; }
            if (source[p] == '[') ++depth;
            else if (source[p] == ']' && --depth == 0) return p + 1;
        }
        return Missing;
    }
    std::size_t LinkEnd(std::size_t label_end) const
    {
        if (label_end >= source.size()) return label_end;
        auto p = label_end;
        if (source[p] == '[')
        {
            const auto end = BracketEnd(p);
            return end == Missing ? label_end : end;
        }
        if (source[p] != '(') return label_end;
        unsigned depth = 1;
        char quote = 0;
        bool angle = false;
        for (++p; p < source.size(); ++p)
        {
            const char c = source[p];
            if (c == '\\' && p + 1 < source.size()) { ++p; continue; }
            if (quote) { if (c == quote) quote = 0; continue; }
            if (angle) { if (c == '>') angle = false; continue; }
            if (c == '<') { angle = true; continue; }
            if ((c == '\'' || c == '"') && p && White(source[p - 1])) { quote = c; continue; }
            if (c == '(') ++depth;
            else if (c == ')' && --depth == 0) return p + 1;
        }
        return label_end;
    }
    void ResolveSpan(const SpanFrame& frame)
    {
        auto begin = frame.first, end = frame.last;
        const auto limit = std::min(frame.before, source.size());
        if (frame.type == MD_SPAN_A || frame.type == MD_SPAN_IMG)
        {
            if (frame.autolink && begin != Missing)
            {
                if (begin && source[begin - 1] == '<' && end < source.size() && source[end] == '>')
                { --begin; ++end; }
            }
            else
            {
                bool found = false;
                const auto upper = begin == Missing ? source.size() : begin + 1;
                for (auto p = limit; p < upper; ++p)
                {
                    if (source[p] != '[' || Escaped(source, p)) continue;
                    const auto label_end = BracketEnd(p);
                    if (label_end == Missing || (begin != Missing && (p >= begin || label_end < end))) continue;
                    const bool image = p && source[p - 1] == '!' && !Escaped(source, p - 1);
                    if ((frame.type == MD_SPAN_IMG) != image) continue;
                    if (begin == Missing && !Confirm(source, p + 1, 0, "SvProbe", ProbeKind::Link)) continue;
                    begin = image ? p - 1 : p;
                    end = LinkEnd(label_end);
                    found = true;
                    break;
                }
                if (!found) return;
            }
            if (begin != Missing) { Add(begin, end); Include(begin, end); }
            return;
        }
        if (frame.type != MD_SPAN_EM && frame.type != MD_SPAN_STRONG &&
            frame.type != MD_SPAN_DEL && frame.type != MD_SPAN_CODE) return;
        const bool code = frame.type == MD_SPAN_CODE;
        std::size_t width = frame.type == MD_SPAN_STRONG || frame.type == MD_SPAN_DEL ? 2 : 1;
        if (frame.type == MD_SPAN_DEL && end < source.size())
        {
            width = std::min<std::size_t>(2, Run(source, end, '~'));
            if (!width) return;
        }
        if (begin != Missing)
        {
            auto left = begin, right = end;
            if (code)
            {
                while (left > limit && White(source[left - 1])) --left;
                while (right < source.size() && White(source[right])) ++right;
                auto open = left;
                while (open > limit && source[open - 1] == '`') --open;
                const auto n = left - open;
                if (!n || Run(source, right, '`') != n) return;
                begin = open;
                end = right + n;
            }
            else
            {
                if (left < width || right + width > source.size()) return;
                const char mark = source[right];
                if (frame.type == MD_SPAN_DEL ? mark != '~' : mark != '*' && mark != '_') return;
                if (source.compare(right, width, std::string(width, mark)) != 0) return;
                bool found = false;
                while (left >= width && left - width >= limit)
                {
                    if (source.compare(left - width, width, std::string(width, mark)) == 0 &&
                        !Escaped(source, left - width))
                    { begin = left - width; found = true; break; }
                    --left;
                }
                if (!found) return;
                end += width;
            }
        }
        else if (code)
        {
            bool found = false;
            for (auto p = limit; p < source.size(); ++p)
            {
                if (source[p] != '`' || Escaped(source, p)) continue;
                const auto n = Run(source, p, '`');
                auto q = p + n;
                while (q < source.size())
                {
                    if (source[q] != '`') { ++q; continue; }
                    const auto close = Run(source, q, '`');
                    if (close == n && Confirm(source, p + n, 0, "SvProbe", ProbeKind::Code))
                    {
                        begin = p;
                        end = q + n;
                        found = true;
                        break;
                    }
                    q += close;
                }
                if (found) break;
                p += n - 1;
            }
            if (!found) return;
        }
        else return;
        Add(begin, end, code ? 3 : frame.type == MD_SPAN_EM ? 2 : 1);
        Include(begin, end);
    }
    std::size_t FindHeading(std::size_t line, unsigned level) const
    {
        for (auto p : Starts(source, line))
        {
            const auto n = Run(source, p, '#');
            const auto end = LineEnd(source, p);
            if (n == level && (p + n == end || Blank(source[p + n]))) return p;
        }
        return Missing;
    }
    void ResolveBlock(const BlockFrame& frame)
    {
        if (frame.type == MD_BLOCK_H)
        {
            if (frame.first != Missing)
            {
                const auto line = LineStart(source, frame.first);
                const auto hash = FindHeading(line, frame.level);
                if (hash != Missing)
                {
                    if (frame.level <= 4) Add(hash, TrimEnd(source, hash, LineEnd(source, hash)), 1);
                    cursor = NextLine(source, hash);
                }
                else
                {
                    const auto underline = NextLine(source, frame.last);
                    const auto starts = Starts(source, line);
                    if (frame.level <= 4)
                    {
                        Add(starts.back(), LineEnd(source, frame.last), 1);
                        for (auto p : Starts(source, underline))
                            if (p < source.size() && (source[p] == '=' || source[p] == '-'))
                            { Add(p, TrimEnd(source, p, LineEnd(source, p)), 1); break; }
                    }
                    cursor = NextLine(source, underline);
                }
            }
            else
            {
                for (auto line = LineStart(source, frame.before); line < source.size(); line = NextLine(source, line))
                {
                    const auto hash = FindHeading(line, frame.level);
                    if (hash == Missing || !Confirm(source, hash + frame.level, 0, " SvProbe", ProbeKind::Heading)) continue;
                    if (frame.level <= 4) Add(hash, TrimEnd(source, hash, LineEnd(source, hash)), 1);
                    cursor = NextLine(source, hash);
                    break;
                }
            }
        }
        else if (frame.type == MD_BLOCK_HR)
        {
            for (auto line = LineStart(source, frame.before); line < source.size(); line = NextLine(source, line))
            {
                bool found = false;
                for (auto p : Starts(source, line))
                {
                    const auto end = TrimEnd(source, p, LineEnd(source, p));
                    if (p == end || (source[p] != '-' && source[p] != '*' && source[p] != '_')) continue;
                    const char mark = source[p];
                    std::size_t count = 0;
                    bool valid = true;
                    for (auto i = p; i < end; ++i)
                        if (source[i] == mark) ++count;
                        else if (!Blank(source[i])) { valid = false; break; }
                    if (!valid || count < 3 || !Confirm(source, p, 1, "v", ProbeKind::Visible)) continue;
                    Add(p, end, 1);
                    cursor = NextLine(source, p);
                    found = true;
                    break;
                }
                if (found) break;
            }
        }
        else if (frame.type == MD_BLOCK_CODE)
        {
            if (!frame.fence)
            {
                if (frame.first != Missing) cursor = NextLine(source, frame.last);
                return;
            }
            std::size_t opener = Missing, width = 0;
            const auto upper = frame.first == Missing ? source.size() : LineStart(source, frame.first);
            auto first_line = frame.info != Missing ? LineStart(source, frame.info) : LineStart(source, frame.before);
            for (auto line = first_line; line <= upper && line < source.size(); line = NextLine(source, line))
            {
                for (auto p : Starts(source, line))
                {
                    const auto n = Run(source, p, frame.fence);
                    if (n < 3) continue;
                    if (frame.first == Missing && frame.info == Missing &&
                        !Confirm(source, p + n, 0, " SvProbe", ProbeKind::Fence)) continue;
                    opener = p;
                    width = n;
                    break;
                }
                if (opener != Missing) break;
            }
            if (opener == Missing) return;
            Add(opener, opener + width, 3);
            auto lang = opener + width;
            const auto opening_end = LineEnd(source, opener);
            while (lang < opening_end && Blank(source[lang])) ++lang;
            auto lang_end = lang;
            while (lang_end < opening_end && !Blank(source[lang_end])) ++lang_end;
            Add(lang, lang_end, 3);
            const auto quote_depth = QuoteDepth(source, LineStart(source, opener), opener);
            // The actual closing fence is omitted from MD_TEXT_CODE callbacks.
            // Start AFTER all parser-confirmed body text, so even an indented
            // or otherwise invalid fence lookalike inside code is never styled.
            const auto after_body = frame.first == Missing ? NextLine(source, opener) :
                                    std::max(NextLine(source, opener), NextLine(source, frame.last));
            cursor = after_body;
            for (auto line = after_body; line < source.size(); line = NextLine(source, line))
            {
                const auto candidates = Starts(source, line);
                if (quote_depth && QuoteDepth(source, line, candidates.back()) < quote_depth)
                { cursor = line; break; }
                bool closed = false;
                for (auto p : candidates)
                {
                    const auto n = Run(source, p, frame.fence);
                    if (n >= width && p + n == TrimEnd(source, p, LineEnd(source, p)))
                    {
                        // A fenced block can end implicitly with its enclosing
                        // list. Do not mistake a later top-level opener for its
                        // closer: invalidating a true closer turns the probe
                        // into CODE text in the SAME parser code-block ordinal.
                        if (frame.in_list && !Confirm(source, p + n, 0, "SvProbe",
                                                     ProbeKind::ClosingFence, frame.code_ordinal))
                            continue;
                        Add(p, p + n, 3);
                        cursor = NextLine(source, p);
                        closed = true;
                        break;
                    }
                }
                if (closed) break;
            }
        }
        else if (frame.type == MD_BLOCK_THEAD)
        {
            auto line = frame.first == Missing ? LineStart(source, frame.before) : LineStart(source, frame.first);
            for (; line < source.size(); line = NextLine(source, line))
            {
                const auto separator = NextLine(source, line);
                if (separator >= source.size()) break;
                bool found = false;
                for (auto p : Starts(source, separator))
                {
                    const auto end = TrimEnd(source, p, LineEnd(source, p));
                    bool dash = false, valid = p < end;
                    for (auto i = p; i < end; ++i)
                    {
                        dash |= source[i] == '-';
                        if (source[i] != '-' && source[i] != ':' && source[i] != '|' && !Blank(source[i])) valid = false;
                    }
                    if (valid && dash)
                    {
                        Add(Starts(source, line).back(), TrimEnd(source, line, LineEnd(source, line)), 1);
                        Add(p, end, 1);
                        cursor = NextLine(source, p);
                        found = true;
                        break;
                    }
                }
                if (found || frame.first != Missing) break;
            }
        }
        else if (frame.type == MD_BLOCK_P || frame.type == MD_BLOCK_HTML)
        {
            if (frame.first != Missing) cursor = NextLine(source, frame.last);
        }
    }
    static int EnterBlock(MD_BLOCKTYPE type, void* detail, void* user)
    {
        auto& h = *static_cast<Highlighter*>(user);
        BlockFrame frame;
        frame.type = type;
        frame.before = h.cursor;
        if (type == MD_BLOCK_H) frame.level = static_cast<MD_BLOCK_H_DETAIL*>(detail)->level;
        if (type == MD_BLOCK_CODE)
        {
            const auto& code = *static_cast<MD_BLOCK_CODE_DETAIL*>(detail);
            frame.fence = code.fence_char;
            frame.info = PointerOffset(h.source, code.info.text, code.info.size);
            frame.code_ordinal = ++h.code_count;
            frame.in_list = std::any_of(h.blocks.begin(), h.blocks.end(),
                                       [](const BlockFrame& b) { return b.type == MD_BLOCK_LI; });
        }
        if (type == MD_BLOCK_LI)
        {
            const auto& li = *static_cast<MD_BLOCK_LI_DETAIL*>(detail);
            if (li.is_task && li.task_mark_offset && li.task_mark_offset + 1 < h.source.size())
                h.Add(li.task_mark_offset - 1, li.task_mark_offset + 2, 1);
        }
        h.blocks.push_back(frame);
        return 0;
    }
    static int LeaveBlock(MD_BLOCKTYPE, void*, void* user)
    {
        auto& h = *static_cast<Highlighter*>(user);
        const auto frame = h.blocks.back();
        h.blocks.pop_back();
        h.ResolveBlock(frame);
        return 0;
    }
    static int EnterSpan(MD_SPANTYPE type, void* detail, void* user)
    {
        auto& h = *static_cast<Highlighter*>(user);
        SpanFrame frame;
        frame.type = type;
        frame.before = h.cursor;
        if (type == MD_SPAN_A)
        {
            const auto& a = *static_cast<MD_SPAN_A_DETAIL*>(detail);
            frame.autolink = a.is_autolink != 0;
            frame.attribute = PointerOffset(h.source, a.href.text, a.href.size);
        }
        if (type == MD_SPAN_IMG)
        {
            const auto& a = *static_cast<MD_SPAN_IMG_DETAIL*>(detail);
            frame.attribute = PointerOffset(h.source, a.src.text, a.src.size);
        }
        h.spans.push_back(frame);
        return 0;
    }
    static int LeaveSpan(MD_SPANTYPE, void*, void* user)
    {
        auto& h = *static_cast<Highlighter*>(user);
        const auto frame = h.spans.back();
        h.spans.pop_back();
        h.ResolveSpan(frame);
        return 0;
    }
    static int Text(MD_TEXTTYPE, const char* text, MD_SIZE size, void* user)
    {
        auto& h = *static_cast<Highlighter*>(user);
        const auto at = PointerOffset(h.source, text, size);
        if (at != Missing) h.Include(at, at + size);
        return 0;
    }
};
}

std::vector<MarkdownHighlight> MarkdownHighlights(const std::string& source)
{
    if (source.size() > UINT_MAX) return {};
    Highlighter highlighter{source};
    MD_PARSER parser{};
    parser.flags = Flags;
    parser.enter_block = Highlighter::EnterBlock;
    parser.leave_block = Highlighter::LeaveBlock;
    parser.enter_span = Highlighter::EnterSpan;
    parser.leave_span = Highlighter::LeaveSpan;
    parser.text = Highlighter::Text;
    if (md_parse(source.data(), static_cast<MD_SIZE>(source.size()), &parser, &highlighter)) return {};
    auto& output = highlighter.output;
    std::stable_sort(output.begin(), output.end(), [](const MarkdownHighlight& a, const MarkdownHighlight& b)
    { return a.begin != b.begin ? a.begin < b.begin : a.end > b.end; });
    return std::move(output);
}
}
