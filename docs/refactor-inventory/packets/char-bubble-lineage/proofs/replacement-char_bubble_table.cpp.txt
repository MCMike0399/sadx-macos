#include "player/char_bubble_table.hpp"

namespace sadx::char_bubble {
namespace {
// DATA: SONIC 0x9275a0 CharBubbleGroupTable
constexpr Table kCharacterBubbleTable{{{
    {2U, {0.1F, 0.9F, 0.4F}},
    {7U, {0.1F, 0.9F, 0.4F}},
    {0U, {0.1F, 0.9F, 0.4F}},
    {3U, {0.1F, 0.9F, 0.4F}},
    {5U, {0.1F, 0.9F, 0.3F}},
}}};
} // namespace

const Table &character_bubble_table() {
    return kCharacterBubbleTable;
}
} // namespace sadx::char_bubble
