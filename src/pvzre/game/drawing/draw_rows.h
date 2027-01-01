// The rows of the list in which the board puts everything in order before it draws it, and the steps of their sorting
// (framework/containers/container_sorting.cpp).
#pragma once
#include "framework/containers/game_sort.h"

namespace pvzre {
struct DrawRow { int kind, order; void* what; };
using DrawnBefore = containers::Before<DrawRow>;
using DrawRange = containers::SortRange<DrawRow>;

namespace containers {
DrawRange* Rows_Part(DrawRange* result, DrawRow* first, DrawRow* last, DrawnBefore before);
void Rows_MakeHeap(DrawRow* first, DrawRow* last, DrawnBefore before);
void Rows_SortHeap(DrawRow* first, DrawRow* last, DrawnBefore before);
}  // namespace containers
}  // namespace pvzre
