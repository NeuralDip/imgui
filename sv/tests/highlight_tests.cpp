#include "sv/sv_markdown.h"
#include <algorithm>
#include <cstdio>
#include <exception>
#include <string>
#include <vector>

using namespace SvImGui;
namespace
{
int checks = 0, failures = 0;
#define CHECK(...) do { ++checks; if (!(__VA_ARGS__)) { ++failures; std::fprintf(stderr, "%s:%d failed: %s\n", __FILE__, __LINE__, #__VA_ARGS__); } } while (false)
enum class Style { Any, Plain, Bold, Italic, Code };
bool Has(const std::string& source, const std::string& token, Style style = Style::Any, std::size_t from = 0)
{
    const auto begin = source.find(token, from);
    if (begin == std::string::npos) return false;
    const auto highlights = MarkdownHighlights(source);
    for (const auto& h : highlights)
        if (h.begin == begin && h.end == begin + token.size() &&
            (style == Style::Any ||
             (style == Style::Code && h.monospace) ||
             (style == Style::Bold && h.bold) ||
             (style == Style::Italic && h.italic) ||
             (style == Style::Plain && !h.bold && !h.italic && !h.monospace))) return true;
    std::fprintf(stderr, "Missing token [%s] at %zu in [%s]; got:", token.c_str(), begin, source.c_str());
    for (const auto& h : highlights)
        std::fprintf(stderr, " (%zu,%zu:%s)", h.begin, h.end, source.substr(h.begin, h.end - h.begin).c_str());
    std::fprintf(stderr, "\n");
    return false;
}
bool Covered(const std::string& source, const std::string& token)
{
    const auto at = source.find(token);
    const auto highlights = MarkdownHighlights(source);
    return at != std::string::npos && std::any_of(highlights.begin(), highlights.end(),
        [&](const MarkdownHighlight& h) { return h.begin <= at && h.end >= at + token.size(); });
}
void NegativeTests()
{
    for (const std::string& source : {
        "", "ordinary prose", "a_b_c", "a__b__c", "\\*not emphasis\\*",
        "\\_not emphasis\\_", "\\~\\~not strike\\~\\~", "[ ] prose [x] prose [X] prose",
        "a * b", "**unterminated", "`unterminated", "[not a link](missing space here)",
        "#not heading", "##### heading five", "###### heading six",
        "    *not emphasis*\n    [ ] not task\n    https://not-a-link.test\n",
        "<!-- *not emphasis* [ ] https://not-a-link.test -->\n",
        "[ref]: https://example.test \"*not emphasis* [ ]\"\n",
        "text with | but no table\nnot a divider | - x\n"})
        CHECK(MarkdownHighlights(source).empty());
}
void InlineTests()
{
    const std::string source = "*em* **strong** _also_ __stronger__ ~~gone~~ `*plain*`";
    CHECK(Has(source, "*em*", Style::Italic));
    CHECK(Has(source, "**strong**", Style::Bold));
    CHECK(Has(source, "_also_", Style::Italic));
    CHECK(Has(source, "__stronger__", Style::Bold));
    CHECK(Has(source, "~~gone~~", Style::Bold));
    CHECK(Has("~gone~", "~gone~", Style::Bold));
    CHECK(Has(source, "`*plain*`", Style::Code));
    CHECK(MarkdownHighlights("`*plain*`").size() == 1);
    CHECK(Has("***nested***", "***nested***", Style::Italic));
    CHECK(Has("***nested***", "**nested**", Style::Bold));
    CHECK(Has("*before **bold** after*", "*before **bold** after*", Style::Italic));
    CHECK(Has("*before **bold** after*", "**bold**", Style::Bold));
    CHECK(Has("*\\*escaped first*", "*\\*escaped first*", Style::Italic));
    CHECK(Has("*a\\*b*", "*a\\*b*", Style::Italic));
    CHECK(Has("*a\nb*", "*a\nb*", Style::Italic));
    CHECK(Has("*`inside`*", "*`inside`*", Style::Italic));
    CHECK(Has("*`inside`*", "`inside`", Style::Code));
    CHECK(Has("`` a ` b ``", "`` a ` b ``", Style::Code));
    CHECK(Has("` a `", "` a `", Style::Code));
    CHECK(Has("`a\nb`", "`a\nb`", Style::Code));
    CHECK(Has("`\n`", "`\n`", Style::Code));
    CHECK(Has("` `", "` `", Style::Code));
    const std::string utf8 = u8"猫 *é😀* and **ёж**";
    CHECK(Has(utf8, u8"*é😀*", Style::Italic));
    CHECK(Has(utf8, u8"**ёж**", Style::Bold));
}
void LinkTests()
{
    CHECK(Has("[label](https://example.test/a(b)c)", "[label](https://example.test/a(b)c)", Style::Plain));
    CHECK(Has("[label](<https://example.test/a(b)> \"title )\")",
              "[label](<https://example.test/a(b)> \"title )\")", Style::Plain));
    CHECK(Has("[*label*](https://example.test)", "[*label*](https://example.test)", Style::Plain));
    CHECK(Has("[*label*](https://example.test)", "*label*", Style::Italic));
    CHECK(Has("![alt](asset.png)", "![alt](asset.png)", Style::Plain));
    CHECK(Has("![](asset.png)", "![](asset.png)", Style::Plain));
    CHECK(Has("[]()", "[]()", Style::Plain));
    CHECK(Has("[object](cmd://open?id=%E7%8C%AB)", "[object](cmd://open?id=%E7%8C%AB)", Style::Plain));
    CHECK(Has("https://example.test/a, next", "https://example.test/a", Style::Plain));
    CHECK(Has("<https://example.test>", "<https://example.test>", Style::Plain));
    CHECK(Has("[x][ref]\n\n[ref]: https://example.test\n", "[x][ref]", Style::Plain));
    CHECK(Has("[ref][]\n\n[ref]: /url\n", "[ref][]", Style::Plain));
    CHECK(Has("[ref]\n\n[ref]: /url\n", "[ref]", Style::Plain));
    CHECK(MarkdownHighlights("cmd://not-an-object-token").empty());
    CHECK(MarkdownHighlights("\\[not a link](https://not-a-link.test)").size() <= 1);
}
void BlockTests()
{
    const std::string headings = "# one\n## two\n### three\n#### four\n##### five\n###### six\n";
    CHECK(Has(headings, "# one", Style::Bold));
    CHECK(Has(headings, "## two", Style::Bold));
    CHECK(Has(headings, "### three", Style::Bold));
    CHECK(Has(headings, "#### four", Style::Bold));
    CHECK(!Covered(headings, "##### five"));
    CHECK(!Covered(headings, "###### six"));
    const std::string empty = "#\n##\n###\n####\n#####\n";
    CHECK(MarkdownHighlights(empty).size() == 4);
    CHECK(Has(empty, "#", Style::Bold));
    CHECK(Has(empty, "##", Style::Bold, 2));
    CHECK(Has("> # quoted\n", "# quoted", Style::Bold));
    CHECK(Has("- ## listed\n", "## listed", Style::Bold));
    CHECK(Has("setext\n======\n", "setext", Style::Bold));
    CHECK(Has("setext\n======\n", "======", Style::Bold));
    CHECK(Has("two\nlines\n-----\n", "two\nlines", Style::Bold));
    CHECK(Has("two\nlines\n-----\n", "-----", Style::Bold));
    CHECK(Has("---\n\n***\n\n_ _ _\n", "---", Style::Bold));
    CHECK(Has("---\n\n***\n\n_ _ _\n", "***", Style::Bold));
    CHECK(Has("---\n\n***\n\n_ _ _\n", "_ _ _", Style::Bold));
    CHECK(Has("> - - -\n", "- - -", Style::Bold));
    const std::string tasks = "prose [ ]\n\n- [ ] task\n- [X] done\n  - [x] nested\n";
    CHECK(Has(tasks, "[ ]", Style::Bold, tasks.find("- [ ]")));
    CHECK(Has(tasks, "[X]", Style::Bold));
    CHECK(Has(tasks, "[x]", Style::Bold));
    CHECK(MarkdownHighlights(tasks).size() == 3);
    const std::string table = "| Name | Value |\n| :--- | ---: |\n| body | body |\n";
    CHECK(Has(table, "| Name | Value |", Style::Bold));
    CHECK(Has(table, "| :--- | ---: |", Style::Bold));
    CHECK(!Covered(table, "| body | body |"));
    CHECK(MarkdownHighlights(table).size() == 2);
    CHECK(Has("| | |\n|---|---|\n", "| | |", Style::Bold));
    CHECK(Has("> | A | B |\n> |---|---|\n> | x | y |\n", "| A | B |", Style::Bold));
    const std::string crlf = u8"猫\r\n\r\n## é\r\n\r\n- [ ] task\r\n";
    CHECK(Has(crlf, u8"## é", Style::Bold));
    CHECK(Has(crlf, "[ ]", Style::Bold));
    const std::string definition = "[ref]: /url \"\nnot a heading with *literal markers*\n\"\n\n#\n";
    CHECK(Has(definition, "#", Style::Bold, definition.rfind('#')));
    CHECK(MarkdownHighlights(definition).size() == 1);
}
void FenceTests()
{
    const std::string source = "```cpp\n# not heading\n*not emphasis* [ ]\nhttps://not-link.test\nint x = 1;\n```\n";
    CHECK(MarkdownHighlights(source).size() == 3);
    CHECK(Has(source, "```", Style::Code));
    CHECK(Has(source, "cpp", Style::Code));
    CHECK(!Covered(source, "# not heading"));
    CHECK(!Covered(source, "*not emphasis*"));
    CHECK(!Covered(source, "https://not-link.test"));
    CHECK(!Covered(source, "int x = 1;"));
    CHECK(MarkdownHighlights("```\n```\n").size() == 2);
    CHECK(MarkdownHighlights("```\n").size() == 1);
    CHECK(MarkdownHighlights("~~~text\n~~ shorter\n# code\n~~~\n").size() == 3);
    CHECK(MarkdownHighlights("> ```\n> *code*\n> ```\n").size() == 2);
    CHECK(MarkdownHighlights("- ```cpp\n  *code*\n  ```\n").size() == 3);
    CHECK(MarkdownHighlights("````cpp\n```\n*code*\n````\n").size() == 3);
    CHECK(MarkdownHighlights("```cpp\n```not close\n*code*\n````\n").size() == 3);
    const std::string indented = "```\n    ```\n*code*\n```\n";
    CHECK(MarkdownHighlights(indented).size() == 2);
    CHECK(!Covered(indented, "    ```"));
    CHECK(MarkdownHighlights("```\n*code*\n").size() == 1);
    const std::string nested = "> ```\n> *code*\n\n# heading\n\n```\nbody\n```\n";
    CHECK(Has(nested, "# heading", Style::Bold));
    CHECK(!Covered(nested, "*code*"));
    CHECK(MarkdownHighlights(nested).size() == 4);
    const std::string list_boundary = "- ```\n  code\n\n# heading\n\n```\nbody\n```\n";
    CHECK(Has(list_boundary, "# heading", Style::Bold));
    CHECK(MarkdownHighlights(list_boundary).size() == 4);
    const std::string after_list = "- ```\n  code\n\nnormal *em* text\n\n# heading\n";
    CHECK(Has(after_list, "*em*", Style::Italic));
    CHECK(Has(after_list, "# heading", Style::Bold));
}
void BoundsTests()
{
    std::uint32_t random = 91273;
    const std::string alphabet = "*_~`[]()!#|-+>\\ abc\n\r\t";
    for (int trial = 0; trial < 300; ++trial)
    {
        std::string source;
        for (int i = 0; i < 150; ++i)
        {
            random = random * 1664525u + 1013904223u;
            source += alphabet[random % alphabet.size()];
        }
        const auto before = source;
        const auto highlights = MarkdownHighlights(source);
        CHECK(source == before);
        for (const auto& h : highlights) CHECK(h.begin < h.end && h.end <= source.size());
    }
}
}
int main()
{
    try
    {
        NegativeTests();
        InlineTests();
        LinkTests();
        BlockTests();
        FenceTests();
        BoundsTests();
    }
    catch (const std::exception& e)
    {
        ++failures;
        std::fprintf(stderr, "Unexpected exception: %s\n", e.what());
    }
    std::printf("highlight: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
