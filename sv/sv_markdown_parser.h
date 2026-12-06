#pragma once
#include "md4c.h"

namespace SvImGui
{
// One syntax dialect for authoritative spans, presentation ranges and renderer.
// Only URL autolinks: email/www schemes are not part of the SV URL policy.
constexpr unsigned MarkdownParserFlags = MD_FLAG_TABLES | MD_FLAG_TASKLISTS |
    MD_FLAG_STRIKETHROUGH | MD_FLAG_PERMISSIVEURLAUTOLINKS;
}
