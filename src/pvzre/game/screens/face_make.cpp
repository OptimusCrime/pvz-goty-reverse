// The screen for faces: made and ended, its dialog, and the picture on the player's desktop (re/almanac.md).
#include "layout.h"
#include "game_data.h"
#include "framework/library.h"
#include "framework/misc/text_print.h"
#include "game/drawing/draw_picture_records.h"
#include "game/screens/face_shared.h"
#include "game/screens/face_screen.h"

namespace pvzre {  // written elsewhere
namespace definitions { struct ResourceManager; bool Pictures_LoadGroup(ResourceManager* manager, const Text* group); }
struct FilePicture; bool ImageLib_WriteJpeg(const Text* path, const FilePicture* picture, int quality);
struct Program; Text* SexyAppBase_GetDesktopFolder(Program*, Text* result);
struct FilePicture; void ImageLib_DestructImage(FilePicture* picture);
struct FilePicture; FilePicture* ImageLib_ConstructImage(FilePicture* picture);
}  // namespace pvzre

namespace pvzre {
ZombatarColours* ZombatarColours_Construct(ZombatarColours* colours, App* app);
StoneButton* Button_Construct(StoneButton* button, int id);
void Widget_Resize(Widget* widget, int x, int y, int width, int height);
void WidgetContainer_AddWidget(Widget* container, Widget* child);
void Zombie_ApplyZombatar(Zombie* zombie, App* app, const int* face);
void Zombie_Draw(Zombie* zombie, Graphics* g);

namespace {
inline void Pictures_LoadGroup(void* resources, const Text* name) { return Same<void>(static_cast<bool (*)(definitions::ResourceManager*, const Text*)>(pvzre::definitions::Pictures_LoadGroup), resources, name); }
VARIABLE(Picture*, g_facesGround, 0x72F4EC)
VARIABLE(Picture*, g_before, 0x72ED34)
VARIABLE(Picture*, g_beforeOver, 0x72F6E8)
VARIABLE(Picture*, g_after, 0x72F7E0)
VARIABLE(Picture*, g_afterOver, 0x72EBF4)
VARIABLE(Picture*, g_menuOver, 0x72F0F4)
VARIABLE(Picture*, g_look, 0x72F228)
VARIABLE(Picture*, g_lookOver, 0x72F62C)
VARIABLE(Picture*, g_back, 0x72F080)
VARIABLE(Picture*, g_backOver, 0x72F774)
VARIABLE(Picture*, g_finishOver, 0x72ED94)
VARIABLE(Picture*, g_newFace, 0x72F514)
VARIABLE(Picture*, g_newFaceOver, 0x72ED64)
VARIABLE(Picture*, g_dialogGround, 0x72EEB0)
VARIABLE(Picture*, g_lawnBehind, 0x72F4A4)
VARIABLE(Picture*, g_dialogFront, 0x72ED40)
constexpr std::uint32_t kScreenTable = 0x6FABE0, kDialogTable = 0x6FAD08, kListenerTable = 0x6FAE40;

struct TabPictures { std::uint32_t usual, over, chosen; };
constexpr TabPictures kTabPictures[kChoices] = {{0x72F83C, 0x72F83C, 0x72EC74}, {0x72EE5C, 0x72F1E4, 0x72ED0C}, {0x72F81C, 0x72EBD0, 0x72F7AC}, {0x72F1AC, 0x72EDF0, 0x72F858}, {0x72F610, 0x72ECA0, 0x72F064},
    {0x72EB48, 0x72F8EC, 0x72F054}, {0x72EBA8, 0x72F480, 0x72F634}, {0x72EF08, 0x72F10C, 0x72F338}, {0x72EC20, 0x72F088, 0x72F2DC}};
Picture*& PictureAt(std::uint32_t address) { return GameVariable<Picture*>(address); }

StoneButton* NewButton(int id, Picture* usual, Picture* over, Picture* down) {
    StoneButton* const button = Button_Construct(static_cast<StoneButton*>(Library_New(sizeof(StoneButton))), id);
    button->picture = usual;
    button->pictureOver = over;
    button->pictureDown = down;
    return button;
}
void PutAt(Zombatar* screen, StoneButton* button, int x, int y, Picture* size) {
    const int height = Image_GetHeight(size);
    Place(button, x, y, Image_GetWidth(size), height);
    button->parent = screen;
}
// The arrows for pages and those for faces: the pictures are the same, the places not.
StoneButton* NewArrow(int id, Picture* usual, Picture* over) {
    StoneButton* const arrow = NewButton(id, usual, over, over);
    arrow->pictureDisabled = usual;
    return arrow;
}
int Above(const Zombatar* screen, Picture* arrow, int away) { return screen->place.height - Image_GetHeight(arrow) - away; }
int LeftOfEdge(const Zombatar* screen, int away) { return screen->place.width - Image_GetWidth(g_after) - away; }
void MakeTabs(Zombatar* screen) {
    constexpr int kLeft = 33, kTop = 103, kOverlap = 3;
    const int width = Image_GetWidth(PictureAt(kTabPictures[0].usual)), height = Image_GetHeight(PictureAt(kTabPictures[0].usual));
    for (int i = 0; i < kChoices; ++i) {
        const TabPictures& pictures = kTabPictures[i];
        StoneButton* const tab = screen->tabs[i] = NewButton(kFirstTab + i, PictureAt(pictures.usual), PictureAt(pictures.over), PictureAt(pictures.chosen));
        tab->pictureDisabled = nullptr;
        Place(tab, kLeft, kTop + i * (height - kOverlap), width, height);
        tab->parent = screen;
        if (i == 0) tab->isChosen = true;
    }
}
}  // namespace

Zombatar* Zombatar_Construct(Zombatar* screen, App* app) {
    constexpr int kAbovePageArrows = 215, kAboveFaceArrows = 189, kUnderButtons = 97;
    Widget_Construct(screen);
    SetTable(screen, kScreenTable);
    screen->app = app;
    screen->nameHeld = false;
    Widget_Resize(screen, 25, 25, Image_GetWidth(g_facesGround), app->height);

    screen->pageBefore = NewArrow(kPageBefore, g_before, g_beforeOver);
    PutAt(screen, screen->pageBefore, 150, Above(screen, g_before, kAbovePageArrows), g_before);
    screen->pageAfter = NewArrow(kPageAfter, g_after, g_afterOver);
    PutAt(screen, screen->pageAfter, LeftOfEdge(screen, 55), Above(screen, g_after, kAbovePageArrows), g_after);
    screen->menu = NewButton(kToMenu, nullptr, g_menuOver, g_menuOver);
    PutAt(screen, screen->menu, 253, app->height - kUnderButtons, g_menuOver);
    screen->look = NewButton(kLook, g_look, g_lookOver, g_lookOver);
    PutAt(screen, screen->look, 253, app->height - kUnderButtons, g_lookOver);
    if (app->player && app->player->madeFaces <= 0) Disable(screen->look, true);
    Disable(screen->pageBefore, true);
    Disable(screen->pageAfter, false);

    screen->choice = kSkin;
    screen->page = screen->pages = 1;
    screen->onPage = 0;
    screen->gap = -4;
    screen->items = 0;
    MakeTabs(screen);

    screen->back = NewButton(kBack, g_back, g_backOver, nullptr);
    screen->back->pictureDisabled = nullptr;
    PutAt(screen, screen->back, 360, 320, g_back);
    Disable(screen->back, true);
    screen->finish = NewButton(kFinish, g_finishPicture, g_finishOver, nullptr);
    PutAt(screen, screen->finish, 420, 447, g_finishPicture);
    screen->newFace = NewButton(kFinish, g_newFace, g_newFaceOver, nullptr);  // its number is not used: the screen asks where the mouse is
    PutAt(screen, screen->newFace, 170, 370, g_newFace);
    screen->faceAfter = NewArrow(kFaceAfter, g_after, g_afterOver);
    PutAt(screen, screen->faceAfter, LeftOfEdge(screen, 85), Above(screen, g_before, kAboveFaceArrows), g_before);  // as large as the other one
    screen->faceBefore = NewArrow(kFaceBefore, g_before, g_beforeOver);
    PutAt(screen, screen->faceBefore, 95, Above(screen, g_after, kAboveFaceArrows), g_after);

    screen->colours = ZombatarColours_Construct(static_cast<ZombatarColours*>(Library_New(sizeof(ZombatarColours))), app);
    screen->inset = 9;
    Zombatar_NewFace(screen);
    screen->stepTime = screen->shown = 0;
    screen->changed = screen->changedNow = screen->savesPicture = false;
    WidgetContainer_AddWidget(screen, screen->colours);
    screen->step = FacesMade(app) > 0 ? kShowFaces : kMakeFace;
    Zombatar_SetStep(screen, screen->step);
    screen->nameRoom = {321, 121, 60, 20};
    return screen;
}
REPLACE(0x5316A0, 4, Zombatar_Construct, s0, ecx)

void Zombatar_Destruct(Zombatar* screen) {
    SetTable(screen, kScreenTable);
    Delete(screen->pageBefore);
    Delete(screen->pageAfter);
    for (StoneButton* tab : screen->tabs) Delete(tab);
    for (StoneButton* button : {screen->back, screen->finish, screen->newFace, screen->faceAfter, screen->faceBefore, screen->menu, screen->look}) Delete(button);
    Delete(screen->colours);
    WidgetContainer_RemoveAll(screen, true, false);
    Widget_Destruct(screen);
}
REPLACE_VOID(0x532380, 0, Zombatar_Destruct, ecx)

Zombatar* Zombatar_Delete(Zombatar* object, int how) { return EndAndFree(object, how, Zombatar_Destruct); }
REPLACE(0x532360, 4, Zombatar_Delete, ecx, s0)

namespace {
struct FileImage { void* table; int width, height; std::uint32_t* pixels; };  // of the library that reads and writes pictures
inline void ImageLib_ConstructImage(FileImage* image) { return Same<void>(static_cast<FilePicture* (*)(FilePicture*)>(pvzre::ImageLib_ConstructImage), image); }
inline void ImageLib_DestructImage(FileImage* image) { return Same<void>(static_cast<void (*)(FilePicture*)>(pvzre::ImageLib_DestructImage), image); }
inline bool ImageLib_WriteJpeg(const Text* path, const FileImage* image, int quality) { return Same<bool>(static_cast<bool (*)(const Text*, const FilePicture*, int)>(pvzre::ImageLib_WriteJpeg), path, image, quality); }
inline Text* Program_DesktopFolder(App* app, Text* result) { return Same<Text*>(SexyAppBase_GetDesktopFolder, app, result); }
struct WrittenImage : FileImage {
    WrittenImage() { ImageLib_ConstructImage(this); }
    WrittenImage(const WrittenImage&) = delete;
    ~WrittenImage() { ImageLib_DestructImage(this); }
};
}  // namespace

// Under the number of faces the player has made so far.
void Zombatar_SavePicture(Zombatar* screen) {
    constexpr int kQuality = 40, kGetPixels = 0x7C;
    const int width = Image_GetWidth(g_faceSize);
    PixelImage* const picture = NewEmptyPicture(width, Image_GetHeight(g_faceSize));
    PageOn page(picture);
    const int x = 0, y = 0;
    Zombatar_DrawParts(&page, screen->face, &x, &y);
    WrittenImage file;
    file.width = Image_GetWidth(reinterpret_cast<Picture*>(picture));
    file.height = Image_GetHeight(reinterpret_cast<Picture*>(picture));
    file.pixels = CallVirtual<std::uint32_t*>(picture, kGetPixels);
    MadeText folder, path;
    Program_DesktopFolder(g_program, &folder);
    Text_Format(&path, GameText(0x6FAB98), Letters(&folder), screen->app->player->madeFaces);
    ImageLib_WriteJpeg(&path, &file, kQuality);
    file.pixels = nullptr;  // they are the picture's
    Delete(picture);
}
REPLACE_VOID(0x535540, 0, Zombatar_SavePicture, ecx)

// The dialog around the screen: beside it a zombie with the face on a piece of lawn.
struct ZombatarDialog : BaseDialog {
    App* app;
    Zombie* zombie;
    int zombieX, zombieY;            // from the right edge of the screen; from the top
    Zombatar* screen;
};
static_assert(In32Bits(offsetof(ZombatarDialog, app) == 0x18C && offsetof(ZombatarDialog, screen) == 0x19C));
namespace {
void FreeZombie(ZombatarDialog* dialog) {
    if (!dialog->zombie) return;
    Zombie_FreeWithAttachment(dialog->zombie);
    Library_Delete(dialog->zombie);
    dialog->zombie = nullptr;
}
void LoadGroup(const char* name) {
    OwnText group(name);
    Pictures_LoadGroup(g_program->resources, &group);
}
}  // namespace

ZombatarDialog* ZombatarDialog_Construct(ZombatarDialog* dialog, App* app) {
    constexpr int kNumber = 51;
    {
        OwnText foot(GameText(0x6EB2E8)), words(GameText(0x6EB2E8)), heading(GameText(0x6FACFC));
        BaseDialog_Construct(dialog, app, kNumber, true, &heading, &words, &foot, 0);
    }
    SetTables(dialog, kDialogTable, kListenerTable);
    dialog->app = app;
    LoadGroup(GameText(0x6EB300));
    LoadGroup(GameText(0x6EE8CC));
    dialog->zombieX = 80;
    dialog->zombieY = 350;
    dialog->zombie = nullptr;
    dialog->screen = Zombatar_Construct(static_cast<Zombatar*>(Library_New(sizeof(Zombatar))), app);
    WidgetContainer_AddWidget(dialog, dialog->screen);
    return dialog;
}
REPLACE(0x535970, 4, ZombatarDialog_Construct, s0, ecx)

void ZombatarDialog_Destruct(ZombatarDialog* dialog) {
    SetTables(dialog, kDialogTable, kListenerTable);
    Delete(dialog->screen);
    FreeZombie(dialog);
    WidgetContainer_RemoveAll(dialog, true, false);
    BaseDialog_Destruct(dialog);
}
REPLACE_VOID(0x535C00, 0, ZombatarDialog_Destruct, ecx)

ZombatarDialog* ZombatarDialog_Delete(ZombatarDialog* object, int how) { return EndAndFree(object, how, ZombatarDialog_Destruct); }
REPLACE(0x535BE0, 4, ZombatarDialog_Delete, ecx, s0)

void Zombatar_MakeZombie(ZombatarDialog* dialog) {
    constexpr int kOnlyShown = -3;                             // its wave
    constexpr int kLoose = sizeof(Zombie) - sizeof(int);       // without the number it has in the board's list
    dialog->zombie = Zombie_Construct(static_cast<Zombie*>(Library_New(kLoose)));
    dialog->zombie->board = nullptr;
    Zombie_Initialise(dialog->zombie, 0, ZombieKind::OwnFace, false, nullptr, kOnlyShown);
    dialog->zombie->x = static_cast<float>(dialog->screen->place.width + dialog->zombieX);
    dialog->zombie->y = static_cast<float>(dialog->zombieY);
    Zombie_ApplyZombatar(dialog->zombie, dialog->app, dialog->screen->face);
}
REPLACE_VOID(0x535CA0, 0, Zombatar_MakeZombie, esi)

void ZombatarDialog_Added(ZombatarDialog* dialog, WidgetManager* manager) {
    WidgetContainer_AddedToManager(dialog, manager);
    Zombatar_MakeZombie(dialog);
}
REPLACE_VOID(0x535F50, 4, ZombatarDialog_Added, ecx, s0)

void ZombatarDialog_Removed(ZombatarDialog* dialog, WidgetManager* manager) {
    WidgetContainer_RemovedFromManager(dialog, manager);
    FreeZombie(dialog);
    if (dialog->screen) Remove(dialog, dialog->screen);
}
REPLACE_VOID(0x535FA0, 4, ZombatarDialog_Removed, ecx, s0)

void ZombatarDialog_Update(ZombatarDialog* dialog) {
    Widget_Update(dialog);
    Tell(dialog->screen, slot::Update);
    const Zombatar* const screen = dialog->screen;
    if (screen->changedNow || screen->colours->changedBefore) Zombie_ApplyZombatar(dialog->zombie, dialog->app, screen->face);
    if (dialog->zombie) Zombie_Update(dialog->zombie);
    Tell(dialog, slot::Mark);
}
REPLACE_VOID(0x535D30, 0, ZombatarDialog_Update, ecx)

void ZombatarDialog_Draw(ZombatarDialog* dialog, Graphics* g) {
    Graphics_DrawImage(g, g_dialogGround, 0, 0);
    if (dialog->zombie) {
        const int height = Image_GetHeight(g_lawnBehind) - 20;
        const Rect lawn{600, 310, Image_GetWidth(g_lawnBehind) - 40, height};
        Paper_SetClipRect(g, &lawn);
        Graphics_DrawImage(g, g_lawnBehind, 600, 300);
        Paper_ClearClip(g);
        PaperCopy own(g);
        const Zombie& zombie = *dialog->zombie;
        own.x = static_cast<float>(static_cast<double>(zombie.place.x) + own.x);
        own.y = static_cast<float>(static_cast<double>(zombie.place.y) + own.y);
        Zombie_Draw(dialog->zombie, &own);
    }
    if (!dialog->screen) return;
    const int x = dialog->screen->place.width + 32, y = dialog->screen->place.y + 90;
    const int height = Image_GetHeight(g_faceSize);
    const Rect room{x + 5, y, Image_GetWidth(g_faceSize), height};
    Paper_SetClipRect(g, &room);
    Zombatar_DrawParts(g, dialog->screen->face, &x, &y);
    Paper_ClearClip(g);
    Graphics_DrawImage(g, g_dialogFront, 5, 0);
}
REPLACE_VOID(0x535DA0, 4, ZombatarDialog_Draw, ecx, s0)

void ZombatarDialog_ButtonPress(DialogListener* listenerPart, int) { PlaySample(static_cast<ZombatarDialog*>(DialogOf(listenerPart))->app, g_soundButton); }
REPLACE_VOID(0x535F70, 4, ZombatarDialog_ButtonPress, ecx, s0)
}  // namespace pvzre
