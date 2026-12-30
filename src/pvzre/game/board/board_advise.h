#pragma once
// Hints that are shown once a level (re/text.md); the numbers are places in Board::adviceShown.
#include "game/board/board_originals.h"

namespace pvzre {
void Board_ShowAdviceOnce(int which, Board* board, int style, Text* text);

// The key is the address of the text's name in the original.
inline void Say(Board* board, int style, std::uint32_t key) {
    Text text;
    String_FromC(&text, reinterpret_cast<const char*>(key));
    Message_Show(board->message, &text, style);
    board->advice = -1;
    String_Free(&text);
}
inline void AdviseOnce(Board* board, int which, int style, std::uint32_t key) {
    Text text;
    String_FromC(&text, reinterpret_cast<const char*>(key));
    if (!board->adviceShown[which]) Board_ShowAdviceOnce(which, board, style, &text);
    String_Free(&text);
}
}  // namespace pvzre
