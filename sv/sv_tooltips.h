#pragma once
#include <string>
#include <string_view>

// Single source of tooltip wording for SV and application-registered controls.
// Runtime values are substituted only through the typed functions below: values
// are never reinterpreted as format strings or markdown.
namespace SvImGui { namespace Tooltips
{
inline constexpr const char* Previous = "Previous";
inline constexpr const char* Next = "Next";
inline constexpr const char* Today = "Today";
inline constexpr const char* Minimize = "Minimize";
inline constexpr const char* Restore = "Restore";
inline constexpr const char* Maximize = "Maximize";
inline constexpr const char* Close = "Close";
inline constexpr const char* ObjectFormat = "{label}\n{details}";
inline constexpr const char* QuarterFormat = "{project}: {first_line}";
namespace Detail
{
inline std::string Format(std::string_view pattern,
                          std::string_view key1, std::string_view value1,
                          std::string_view key2, std::string_view value2)
{
    std::string result;
    for (std::size_t i = 0; i < pattern.size();)
    {
        if (pattern.substr(i, key1.size()) == key1)
        {
            result.append(value1);
            i += key1.size();
        }
        else if (pattern.substr(i, key2.size()) == key2)
        {
            result.append(value2);
            i += key2.size();
        }
        else result.push_back(pattern[i++]);
    }
    return result;
}
}
inline std::string Object(std::string_view label, std::string_view details)
{
    if (label.empty()) return std::string(details);
    if (details.empty() || details == label) return std::string(label);
    return Detail::Format(ObjectFormat, "{label}", label, "{details}", details);
}
inline std::string Quarter(std::string_view project, std::string_view content)
{
    return Detail::Format(QuarterFormat, "{project}", project.substr(0, project.find_first_of("\r\n")),
                          "{first_line}", content.substr(0, content.find_first_of("\r\n")));
}
}}
