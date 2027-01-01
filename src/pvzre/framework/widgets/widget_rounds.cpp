// The rounds through all widgets: updating and drawing (re/framework_widgets.md).
#include "framework/tables/picture_tables.h"
#include "framework/tables/widget_tables.h"
#include "framework/library.h"
#include "framework/widgets/widget_shared.h"
#include "framework/graphics/kind_of.h"

namespace pvzre {
using Node = ChainNode<Widget*>;
namespace {
// A widget may change the flags for itself and all inside it; afterwards they are what they were.
class OwnFlags {
public:
    OwnFlags(RoundFlags* flags, const FlagChange& change) : flags_(flags), inFront_(flags->inFront), behind_(flags->behind) {
        flags->inFront = change.On(flags->inFront);
        flags->behind = change.On(flags->behind);
    }
    ~OwnFlags() { flags_->inFront = inFront_; flags_->behind = behind_; }
    OwnFlags(const OwnFlags&) = delete; OwnFlags& operator=(const OwnFlags&) = delete;
private:
    RoundFlags* flags_; int inFront_, behind_;
};
// Every child gets its turn once, also if children come and go meanwhile.
// A child may take its parent out of the manager (a menu that closes itself), so it matters whether the manager is asked for again each time.
template <class Manager, class Turn> void ForChildren(Widget& widget, RoundFlags* flags, Manager managerNow, Turn turn) {
    widget.updating = {widget.children.owner, widget.children.First()};
    while (widget.updating.node != widget.children.end) {
        widget.childrenChanged = false;
        Widget* child = widget.updating.node->value;
        if (child == managerNow()->modal) flags->reachedModal = true;
        turn(child);
        if (!widget.childrenChanged) widget.updating.node = widget.updating.node->next;
    }
    widget.childrenChanged = true;
}
}  // namespace

void WidgetContainer_Update(Widget* widget) { ++widget->updates; }
REPLACE_VOID(0x54DA30, 0, WidgetContainer_Update, ecx)

void WidgetContainer_UpdateAll(Widget* widget, RoundFlags* flags) {
    const OwnFlags own(flags, widget->flagChange);
    if (flags->Now() & kFlagMark) Tell(widget, &ContainerTable::MarkDirty);
    WidgetManager* manager = widget->manager;
    if (!manager) return;
    if (flags->Now() & kFlagUpdate && widget->updateSeen != manager->root.updates) {
        widget->updateSeen = manager->root.updates;
        Tell(widget, &ContainerTable::Update);
    }
    ForChildren(*widget, flags, [manager] { return manager; }, [flags](Widget* child) { CallVirtual(child, &ContainerTable::UpdateAll, flags); });
}
REPLACE_VOID(0x54DA50, 4, WidgetContainer_UpdateAll, ecx, s0)

void WidgetContainer_UpdateAllF(Widget* widget, RoundFlags* flags, float part) {
    const OwnFlags own(flags, widget->flagChange);
    if (flags->Now() & kFlagUpdate) CallVirtual(widget, &ContainerTable::UpdateF, part);
    ForChildren(*widget, flags, [widget] { return widget->manager; }, [=](Widget* child) { CallVirtual(child, &ContainerTable::UpdateAllF, flags, part); });
}
REPLACE_VOID(0x54DCA0, 8, WidgetContainer_UpdateAllF, ecx, s0, s1)

void WidgetContainer_DrawAll(Widget* widget, RoundFlags* flags, Graphics* paper) {
    if (widget->overlayOrder > widget->manager->firstOverlay) WidgetManager_DrawOverlays(widget->manager, widget->overlayOrder);
    const OwnFlags own(flags, widget->flagChange);
    if (widget->cutsToSize && flags->Now() & kFlagCut) Graphics_ClipRect(paper, 0, 0, widget->place.width, widget->place.height);
    if (!widget->children.count) {
        if (flags->Now() & kFlagDraw) CallVirtual(widget, &ContainerTable::Draw, paper);
        return;
    }
    if (flags->Now() & kFlagDraw) {
        Graphics_PushState(paper);
        CallVirtual(widget, &ContainerTable::Draw, paper);
        Graphics_PopState(paper);
    }
    for (Node* node = widget->children.First(); node != widget->children.end; node = node->next) {
        Widget* child = node->value;
        if (!child->visible) continue;
        if (child == widget->manager->modal) flags->reachedModal = true;
        PaperCopy moved(paper);
        Graphics_Translate(&moved, child->place.x, child->place.y);
        CallVirtual(child, &ContainerTable::DrawAll, flags, &moved);
        child->marked = false;
    }
}
REPLACE_VOID(0x54DE80, 8, WidgetContainer_DrawAll, ecx, s0, s1)

void WidgetContainer_SystemColoursChangedAll(Widget* widget) {
    Tell(widget, &ContainerTable::SystemColoursChanged);
    if (widget->children.count) ++g_widgetsDepth;
    for (Node* node = widget->children.First(); node != widget->children.end; node = node->next) Tell(node->value, &ContainerTable::SystemColoursChangedAll);
}
REPLACE_VOID(0x54E1F0, 0, WidgetContainer_SystemColoursChangedAll, ecx)

int WidgetManager_ModalFlags(WidgetManager* manager) { return manager->windowActive ? manager->flags : manager->inactiveFlags.On(manager->flags); }
REPLACE(0x54E640, 0, WidgetManager_ModalFlags, ecx)

void WidgetManager_StartFlags(WidgetManager* manager, RoundFlags* flags) {
    flags->reachedModal = !manager->modal;
    flags->inFront = WidgetManager_ModalFlags(manager);
    flags->behind = manager->behindModal.On(flags->inFront);
}
REPLACE_VOID(0x54F180, 4, WidgetManager_StartFlags, ecx, s0)

bool WidgetManager_UpdateFrame(WidgetManager* manager) {
    RoundFlags flags;
    WidgetManager_StartFlags(manager, &flags);
    manager->root.updateSeen = ++manager->root.updates;
    CallVirtual(manager, &ContainerTable::UpdateAll, &flags);
    return manager->root.marked;
}
REPLACE(0x54F640, 0, WidgetManager_UpdateFrame, ecx)

bool WidgetManager_UpdateFrameF(WidgetManager* manager, float part) {
    RoundFlags flags;
    WidgetManager_StartFlags(manager, &flags);
    CallVirtual(manager, &ContainerTable::UpdateAllF, &flags, part);
    return manager->root.marked;
}
REPLACE(0x54F690, 4, WidgetManager_UpdateFrameF, ecx, s0)

// The second drawings whose turn has come, lowest number first, up to this one.
void WidgetManager_DrawOverlays(WidgetManager* manager, int upTo) {
    for (;;) {
        int next = kNoOverlay;
        for (int i = 0; i < manager->overlays.Count(); ++i) {
            Widget* widget = manager->overlays.first[i].widget;
            if (!widget) continue;
            const int order = manager->overlays.first[i].order;
            if (order != manager->firstOverlay) {
                if (order < next) next = order;
                continue;
            }
            PaperCopy paper(manager->drawingOn);
            Graphics_Translate(&paper, -manager->canvas.x, -manager->canvas.y);
            Graphics_Translate(&paper, widget->place.x, widget->place.y);
            Graphics_SetFastStretch(&paper, !paper.Flag(kDrawnByCard));
            Graphics_SetLinearBlend(&paper, paper.Flag(kDrawnByCard));
            CallVirtual(widget, &WidgetTable::DrawOverlayWithPriority, &paper, order);
            manager->overlays.first[i].widget = nullptr;
        }
        manager->firstOverlay = next;
        if (next == kNoOverlay) {
            manager->overlays.behind = manager->overlays.first;
            return;
        }
        if (next >= upTo) return;
    }
}
REPLACE_VOID(0x54E790, 4, WidgetManager_DrawOverlays, ecx, s0)

// Every widget with a mark and its children, on a paper of its own, then the second drawings. Says if anything was drawn.
bool WidgetManager_Draw(WidgetManager* manager) {
    Chain<Widget*>& children = manager->root.children;
    RoundFlags flags;
    WidgetManager_StartFlags(manager, &flags);
    bool drawn = false;
    int marked = 0;
    for (auto* node = children.First(); node != children.end; node = node->next) marked += node->value->marked;
    manager->firstOverlay = kNoOverlay;
    manager->overlays.behind = manager->overlays.first;
    PaperCopy screen(manager->picture);
    manager->drawingOn = &screen;
    void* const picture = PictureOnSurface(manager->picture);
    const bool locked = picture && CallVirtual(picture, &SurfacePictureTable::LockSurface);
    if (marked > 0) {
        PaperCopy moved(static_cast<const Graphics*>(&screen));
        Graphics_Translate(&moved, -manager->canvas.x, -manager->canvas.y);
        const bool byCard = Program_DrawsByCard(manager->app);
        for (auto* node = children.First(); node != children.end; node = node->next) {
            Widget* widget = node->value;
            if (widget == manager->root.manager->modal) flags.reachedModal = true;
            if (!widget->marked || !widget->visible) continue;
            PaperCopy paper(static_cast<const Graphics*>(&moved));
            Graphics_SetFastStretch(&paper, !byCard);
            Graphics_SetLinearBlend(&paper, byCard);
            Graphics_Translate(&paper, widget->place.x, widget->place.y);
            CallVirtual(widget, &ContainerTable::DrawAll, &flags, &paper);
            drawn = true;
            widget->marked = false;
        }
    }
    WidgetManager_DrawOverlays(manager, kNoOverlay);
    if (locked) CallVirtual(picture, &SurfacePictureTable::UnlockSurface);
    manager->drawingOn = nullptr;
    return drawn;
}
REPLACE(0x54F1E0, 0, WidgetManager_Draw, ecx)
}  // namespace pvzre
