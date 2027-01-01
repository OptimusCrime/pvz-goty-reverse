// Mouse messages while recording (docs/replaying.md). The original hands every one on as a move first, a press or a release too; with a button held that is a drag.
// But it writes only moves that change the place, so its own playing back knows nothing of the others: a release without a move lacks one drag, and the garden,
// which counts from the last move, is one update apart. So while recording, a move that is not written is not handed on either.
#pragma once

namespace pvzre {
inline constexpr unsigned kHandsMoveOn = 0x5DA79A;  // the call of WidgetManager_MouseMove in ProcessMessage, behind the part that writes
inline constexpr unsigned kMouseMove = 0x54FB90;    // that function
bool Moves_Attach();  // recording only; false if something else stands there
}  // namespace pvzre
