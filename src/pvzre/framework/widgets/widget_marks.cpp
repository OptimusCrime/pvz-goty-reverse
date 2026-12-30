// Which widgets have to be drawn again (re/framework_widgets.md).
#include "framework/widgets/widget_shared.h"

namespace pvzre {
using Node = ChainNode<Widget*>;
namespace {
bool Touches(Widget* one, Widget* other) { return CallVirtual<bool>(one, slot::Intersects, other); }
void MarkOf(Widget* widget, int parentsPart) {
    if (widget->parent) CallVirtual<void>(widget->parent, parentsPart, widget);
    else widget->marked = true;
}
// Does an opaque widget fill this part of its parent? Asked for two corners only.
bool Covers(Widget* widget, const Rect& part) {
    if (widget->partlySeeThrough || widget->seeThrough) return false;
    return CallVirtual<bool>(widget, slot::Contains, part.x, part.y) && CallVirtual<bool>(widget, slot::Contains, part.x + part.width - 1, part.y + part.height - 1);
}
}  // namespace

Rect CommonPart(const Rect& a, const Rect& b) {
    const int x = a.x > b.x ? a.x : b.x, y = a.y > b.y ? a.y : b.y;
    const int right = a.x + a.width < b.x + b.width ? a.x + a.width : b.x + b.width, bottom = a.y + a.height < b.y + b.height ? a.y + a.height : b.y + b.height;
    if (right - x < 0 || bottom - y < 0) return {};
    return {x, y, right - x, bottom - y};
}

void WidgetContainer_MarkAllDirty(Widget* container) {
    Tell(container, slot::Mark);
    for (Node* node = container->children.First(); node != container->children.end; node = node->next) {
        node->value->marked = true;
        Tell(node->value, slot::MarkAll);
    }
}
REPLACE_VOID(0x54C530, 0, WidgetContainer_MarkAllDirty, ecx)

void WidgetContainer_MarkDirty(Widget* widget) { MarkOf(widget, slot::MarkChild); }
REPLACE_VOID(0x54D410, 0, WidgetContainer_MarkDirty, ecx)

void WidgetContainer_MarkDirtyFull(Widget* widget) { MarkOf(widget, slot::MarkFullChild); }
REPLACE_VOID(0x54D450, 0, WidgetContainer_MarkDirtyFull, ecx)

// Also what lies behind the child, back to the first opaque one that covers its place.
void WidgetContainer_MarkDirtyFullChild(Widget* container, Widget* child) {
    Tell(container, slot::MarkFull);
    child->marked = true;
    if (container->parent) return;
    const Chain<Widget*>& children = container->children;
    Node* own = children.First();
    while (own != children.end && own->value != child) own = own->next;
    if (own == children.end) return;
    for (Node* node = own; node != children.First();) {
        node = node->before;
        Widget* other = node->value;
        if (!other->visible) continue;
        if (Covers(other, CommonPart(child->place, {0, 0, container->place.width, container->place.height}))) {
            Tell(other, slot::Mark);
            break;
        }
        if (Touches(other, child)) CallVirtual<void>(container, slot::MarkChild, other);
    }
    for (Node* node = own; node != children.end; node = node->next)
        if (node->value->visible && Touches(node->value, child)) CallVirtual<void>(container, slot::MarkChild, node->value);
}
REPLACE_VOID(0x54D490, 4, WidgetContainer_MarkDirtyFullChild, ecx, s0)

// With it all in front that touch it.
void WidgetContainer_MarkDirtyChild(Widget* container, Widget* child) {
    if (child->marked) return;
    Tell(container, slot::Mark);
    child->marked = true;
    if (container->parent) return;
    if (child->seeThrough) return CallVirtual<void>(container, slot::MarkFullChild, child);
    bool inFront = false;
    for (Node* node = container->children.First(); node != container->children.end; node = node->next) {
        Widget* other = node->value;
        if (other == child) inFront = true;
        else if (inFront && other->visible && Touches(other, child)) CallVirtual<void>(container, slot::MarkChild, other);
    }
}
REPLACE_VOID(0x54D8F0, 4, WidgetContainer_MarkDirtyChild, ecx, s0)
}  // namespace pvzre
