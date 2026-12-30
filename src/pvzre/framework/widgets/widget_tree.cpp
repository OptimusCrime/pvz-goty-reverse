// The tree of widgets: children from back to front, sorted by layer (re/framework_widgets.md).
#include "framework/widgets/widget_shared.h"

namespace pvzre {
namespace {
using Node = ChainNode<Widget*>;
Node* Find(const Widget& container, const Widget* child) {
    Node* node = container.children.First();
    while (node != container.children.end && node->value != child) node = node->next;
    return node;
}
// Out of the list for a new place in it; an update that has just come to this child goes on with the next one.
bool TakeOut(Widget& container, Widget* child) {
    Node* node = Find(container, child);
    if (node == container.children.end) return false;
    if (node == container.updating.node) {
        container.updating.node = node->next;
        container.childrenChanged = true;
    }
    Chain_Take(container.children, node);
    return true;
}
void PutBack(Widget* container, Node* before, Widget* child) {
    const ChainPlace<Widget*> at{container->children.owner, before};
    WidgetContainer_InsertByLayer(container, &at, child);
    Tell(child, slot::OrderChanged);
}
bool IsBelowSearch(const Widget& container, const Widget* one, const Widget* other, bool* found) {
    for (Node* node = container.children.First(); node != container.children.end; node = node->next) {
        if (node->value == one || node->value == other) {
            *found = true;
            return node->value == one;
        }
        const bool below = IsBelowSearch(*node->value, one, other, found);
        if (*found) return below;
    }
    return false;
}
}  // namespace

Rect* WidgetContainer_GetRect(Widget* widget, Rect* result) {
    *result = widget->place;
    return result;
}
REPLACE(0x54BCD0, 4, WidgetContainer_GetRect, ecx, s0)

int WidgetContainer_Intersects(Widget* widget, Widget* other) {
    Rect theirs, ours;
    const Rect& a = *CallVirtual<Rect*>(other, slot::GetRect, &theirs);
    const Rect& b = *CallVirtual<Rect*>(widget, slot::GetRect, &ours);
    return b.x + b.width > a.x && b.y + b.height > a.y && b.x < a.x + a.width && b.y < a.y + a.height;
}
REPLACE(0x54BD10, 4, WidgetContainer_Intersects, ecx, s0)

void WidgetContainer_RemoveAll(Widget* container, bool andDelete, bool andInside) {
    while (container->children.count) {
        Widget* child = container->children.First()->value;
        CallVirtual<void>(container, slot::Remove, child);
        if (andInside) CallVirtual<void>(child, slot::RemoveAll, static_cast<int>(andDelete), static_cast<int>(andInside));
        if (andDelete && child) CallVirtual<void>(child, slot::Delete, 1);
    }
}
REPLACE_VOID(0x54BC20, 8, WidgetContainer_RemoveAll, ecx, s0, s1)

// In front of all others of its layer.
void WidgetContainer_AddWidget(Widget* container, Widget* child) {
    if (Find(*container, child) != container->children.end) return;
    const ChainPlace<Widget*> last{container->children.owner, container->children.end};
    WidgetContainer_InsertByLayer(container, &last, child);
    child->manager = container->manager;
    child->parent = container;
    if (container->manager) {
        CallVirtual<void>(child, slot::Joined, container->manager);
        Tell(child, slot::MarkFull);
        WidgetManager_RefreshMouse(container->manager);
    }
    Tell(container, slot::Mark);
}
REPLACE_VOID(0x54BD50, 4, WidgetContainer_AddWidget, ecx, s0)

bool WidgetContainer_HasWidget(Widget* container, Widget* child) { return Find(*container, child) != container->children.end; }
REPLACE(0x54BF10, 4, WidgetContainer_HasWidget, ecx, s0)

void WidgetContainer_RemoveWidget(Widget* container, Widget* child) {
    Node* node = Find(*container, child);
    if (node == container->children.end) return;
    WidgetContainer_RemovedForGood(child);
    child->parent = nullptr;
    const bool itsTurn = node == container->updating.node;
    Node* next = node->next;
    Chain_Take(container->children, node);
    if (!itsTurn) return;
    container->updating = {container->children.owner, next};
    container->childrenChanged = true;
}
REPLACE_VOID(0x54C000, 4, WidgetContainer_RemoveWidget, ecx, s0)

bool WidgetContainer_IsBelowSearch(Widget* container, Widget* one, Widget* other, bool* found) { return IsBelowSearch(*container, one, other, found); }
REPLACE(0x54C410, 12, WidgetContainer_IsBelowSearch, ecx, s0, s1, s2)

// Which of the two comes first in the tree?
bool WidgetContainer_IsBelow(Widget* container, Widget* one, Widget* other) {
    bool found = false;
    return IsBelowSearch(*container, one, other, &found);
}
REPLACE(0x54C500, 8, WidgetContainer_IsBelow, ecx, s0, s1)

// Near the given place, but only where its layer allows it.
void WidgetContainer_InsertByLayer(Widget* container, const ChainPlace<Widget*>* at, Widget* widget) {
    Chain<Widget*>& children = container->children;
    Node* node = at->node;
    while (node != children.end && node->value->layer < widget->layer) node = node->next;
    const bool fits = node != children.end && (node == children.First() || node->value->layer <= widget->layer);
    if (!fits) while (node != children.First() && node->before->value->layer > widget->layer) node = node->before;
    Chain_InsertBefore(children, node, widget);
}
REPLACE_VOID(0x54C600, 8, WidgetContainer_InsertByLayer, ecx, s0, s1)

void WidgetContainer_BringToFront(Widget* container, Widget* child) {
    if (TakeOut(*container, child)) PutBack(container, container->children.end, child);
}
REPLACE_VOID(0x54C940, 4, WidgetContainer_BringToFront, ecx, s0)

void WidgetContainer_BringToBack(Widget* container, Widget* child) {
    if (TakeOut(*container, child)) PutBack(container, container->children.First(), child);
}
REPLACE_VOID(0x54CB40, 4, WidgetContainer_BringToBack, ecx, s0)

void WidgetContainer_PutBehind(Widget* container, Widget* child, Widget* other) {
    if (TakeOut(*container, child)) PutBack(container, Find(*container, other), child);
}
REPLACE_VOID(0x54CD00, 8, WidgetContainer_PutBehind, ecx, s0, s1)

void WidgetContainer_PutInFront(Widget* container, Widget* child, Widget* other) {
    if (!TakeOut(*container, child)) return;
    Node* node = Find(*container, other);
    PutBack(container, node == container->children.end ? node : node->next, child);
}
REPLACE_VOID(0x54CF20, 8, WidgetContainer_PutInFront, ecx, s0, s1)

Shift* WidgetContainer_GetAbsolutePosition(Widget* widget, Shift* result) {
    if (!widget->parent) {
        *result = {widget->place.x, widget->place.y};
        return result;
    }
    Shift room;
    const Shift& parents = *CallVirtual<Shift*>(widget->parent, slot::ScreenPlace, &room);
    *result = {widget->place.x + parents.x, widget->place.y + parents.y};
    return result;
}
REPLACE(0x54D1E0, 4, WidgetContainer_GetAbsolutePosition, ecx, s0)

void WidgetContainer_AddedToManager(Widget* widget, WidgetManager* manager) {
    for (Node* node = widget->children.First(); node != widget->children.end;) {
        Widget* child = node->value;
        child->manager = manager;
        CallVirtual<void>(child, slot::Joined, manager);
        node = node->next;
        Tell(widget, slot::Mark);
    }
}
REPLACE_VOID(0x54D270, 4, WidgetContainer_AddedToManager, ecx, s0)

void WidgetContainer_RemovedFromManager(Widget* widget, WidgetManager* manager) {
    for (Node* node = widget->children.First(); node != widget->children.end; node = node->next) {
        Widget* child = node->value;
        CallVirtual<void>(manager, slot::Forget, child);
        CallVirtual<void>(child, slot::Left, manager);
        child->manager = nullptr;
    }
    if (manager->popup == widget) manager->popup = nullptr;
}
REPLACE_VOID(0x54D330, 4, WidgetContainer_RemovedFromManager, ecx, s0)

// Its whole branch leaves the manager, children first; an open dialog will not give the focus back to it.
void WidgetContainer_RemovedForGood(Widget* widget) {
    if (!widget->manager) return;
    for (Node* node = widget->children.First(); node != widget->children.end; node = node->next) WidgetContainer_RemovedForGood(node->value);
    CallVirtual<void>(widget->manager, slot::Forget, widget);
    const Chain<ModalEntry>& modals = widget->manager->modals;
    for (auto* node = modals.First(); node != modals.end; node = node->next) {
        if (node->value.modalBefore == widget) node->value.modalBefore = nullptr;
        if (node->value.focusBefore == widget) node->value.focusBefore = nullptr;
    }
    CallVirtual<void>(widget, slot::Left, widget->manager);
    CallVirtual<void>(widget, slot::MarkFullChild, widget);
    widget->manager = nullptr;
}
REPLACE_VOID(0x550170, 0, WidgetContainer_RemovedForGood, ecx)
}  // namespace pvzre
