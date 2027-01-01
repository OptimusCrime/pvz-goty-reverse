#include "game/tables/our_screen_tables.h"
#include "framework/tables/our_widget_tables.h"
#include "game/tables/our_dialog_tables.h"

namespace pvzre {
// Defined beside the kinds they belong to. A declaration here that does not fit its function does not link.
struct AchievementsPage;
struct AlmanacScreen;
struct AlmanacSlider;
struct AwardScreen;
struct Board;
struct ChallengeButtons;
struct ChallengeScreen;
struct CreditButtons;
struct CreditScreen;
struct DialogListener;
struct Graphics;
struct MainMenu;
struct ScreenOverlay;
struct Scrollbar;
struct SeedChooser;
struct StoreButtons;
struct StoreScreen;
struct TitleButtons;
struct TitleScreen;
struct Widget;
struct WidgetManager;
struct Zombatar;
struct ZombatarColours;
void* AchievementsScreen_Delete(void* page, int how);
void AchievementsScreen_Update(AchievementsPage* page);
void AchievementsScreen_Draw(AchievementsPage* screen, Graphics* g);
void AchievementsScreen_KeyDown(AchievementsPage* page, int key);
void AchievementsScreen_MouseDown(AchievementsPage* page, int x, int y, int clicks);
void AchievementsScreen_MouseUp(AchievementsPage* page, int x, int y, int clicks);
void AchievementsScreen_MouseWheel(AchievementsPage* page, int turned);
AwardScreen* AwardScreen_Delete(AwardScreen* screen, int how);
void Widget_RemovedDefault(Widget* widget, WidgetManager* manager);
void AwardScreen_Update(AwardScreen* screen);
void AwardScreen_Draw(AwardScreen* screen, Graphics* g);
void AwardScreen_Resize(AwardScreen* screen, int x, int y, int width, int height);
void AwardScreen_KeyChar(AwardScreen* screen, int letter);
void AwardScreen_MouseDown(AwardScreen* screen, int x, int y, int clicks);
void AwardScreen_MouseUp(AwardScreen* screen, int x, int y, int clicks);
ScreenOverlay* ScreenOverlay_Delete(ScreenOverlay* overlay, int flags);
void ScreenOverlay_Draw(ScreenOverlay* overlay, Graphics* g);
SeedChooser* SeedChooser_Delete(SeedChooser* chooser, int how);
void SeedChooser_Update(SeedChooser* chooser);
void SeedChooser_Draw(SeedChooser* chooser, Graphics* g);
void SeedChooser_KeyChar(SeedChooser* chooser, int letter);
void SeedChooser_KeyDown(SeedChooser* chooser, int key);
void SeedChooser_MouseDown(SeedChooser* chooser, int x, int y, int clicks);
void SeedChooser_MouseUp(SeedChooser* chooser, int x, int y, int clicks);
void SeedChooser_ButtonReleased(SeedChooser* chooser, int button);
AlmanacScreen* AlmanacScreen_Delete(AlmanacScreen* almanac, int how);
void AlmanacScreen_Added(AlmanacScreen* almanac, void* manager);
void AlmanacScreen_Removed(AlmanacScreen* almanac, void* manager);
void AlmanacScreen_Update(AlmanacScreen* almanac);
void AlmanacScreen_Draw(AlmanacScreen* almanac, Graphics* g);
void AlmanacScreen_MouseDown(AlmanacScreen* almanac, int x, int y, int clicks);
void AlmanacScreen_MouseUp(AlmanacScreen* almanac, int x, int y, int clicks);
void AlmanacScreen_MouseWheel(AlmanacScreen* almanac, int turned);
void* AlmanacSlider_Delete(Scrollbar* slider, int how);
void AlmanacSlider_Resize(AlmanacSlider* slider, int x, int y, int width, int height);
int AlmanacSlider_TrackLength(AlmanacSlider* slider);
void AlmanacSlider_ClampValue(AlmanacSlider* slider);
ChallengeScreen* ChallengeScreen_Delete(ChallengeScreen* screen, int how);
void ChallengeScreen_Added(ChallengeScreen* screen, void* manager);
void ChallengeScreen_Removed(ChallengeScreen* screen, void* manager);
void ChallengeScreen_Update(ChallengeScreen* screen);
void ChallengeScreen_Draw(ChallengeScreen* screen, Graphics* g);
void ChallengeScreen_ButtonPress(ChallengeButtons* buttons, int button);
void ChallengeScreen_ButtonReleased(ChallengeButtons* buttons, int button);
CreditScreen* CreditScreen_Delete(CreditScreen* screen, int how);
void CreditScreen_Added(CreditScreen* screen, WidgetManager* manager);
void CreditScreen_Removed(CreditScreen* screen, WidgetManager* manager);
void CreditScreen_Update(CreditScreen* screen);
void CreditScreen_Draw(CreditScreen* screen, Graphics* g);
void CreditScreen_DrawFadeIn(CreditScreen* screen, Graphics* g);
void CreditScreen_KeyDown(CreditScreen* screen, int key);
void CreditScreen_ButtonPress(CreditButtons* part, int button);
void CreditScreen_ButtonReleased(CreditButtons* part, int button);
MainMenu* MainMenu_Delete(MainMenu* menu, int how);
void MainMenu_Added(MainMenu* menu, void* manager);
void MainMenu_Update(MainMenu* menu);
void MainMenu_Draw(MainMenu* menu, Graphics* g);
void MainMenu_DrawOverlay(MainMenu* menu, Graphics* g);
void MainMenu_KeyChar(MainMenu* menu, char letter);
void MainMenu_KeyDown(MainMenu* menu, int key);
void MainMenu_MouseDown(MainMenu* menu, int x, int y, int clicks);
void MainMenu_ButtonPressTwice(void* listener, int button, int clicks);
void MainMenu_ButtonReleased(void* listener, int button);
void MainMenu_ButtonEnter(void* listener, int button);
StoreScreen* StoreScreen_Delete(StoreScreen* store, int how);
void StoreScreen_Added(StoreScreen* store, void* manager);
void StoreScreen_Removed(StoreScreen* store, void* manager);
void StoreScreen_Update(StoreScreen* store);
void StoreScreen_Draw(StoreScreen* store, Graphics* g);
void StoreScreen_DrawOverlay(StoreScreen* store, Graphics* g);
void StoreScreen_KeyChar(StoreScreen* store, int letter);
void StoreScreen_MouseDown(StoreScreen* store, int x, int y, int clicks);
void StoreScreen_ButtonPress(StoreButtons* buttons, int button);
void StoreScreen_ButtonReleased(StoreButtons* buttons, int button);
void* TitleScreen_Delete(TitleScreen* title, int how);
void TitleScreen_Added(TitleScreen* title, WidgetManager* manager);
void TitleScreen_Removed(TitleScreen* title, WidgetManager* manager);
void TitleScreen_Update(TitleScreen* title);
void TitleScreen_Draw(TitleScreen* title, Graphics* g);
void TitleScreen_KeyDown(TitleScreen* title, int key);
void TitleScreen_MouseDown(TitleScreen* title, int, int, int);
void TitleScreen_ButtonPress(TitleButtons* part, int);
void TitleScreen_ButtonReleased(TitleButtons* part, int button);
Board* Board_Delete(Board* board, int how);
void Board_Update(Board* board);
void Board_Draw(Board* board, Graphics* g);
void Board_KeyChar(Board* board, int letter);
void Board_KeyDown(Board* board, int key);
void Board_MouseMove(Board* board, int x, int y);
void Board_MouseDown(Board* board, int x, int y, int button);
void Board_MouseUp(Board* board, int x, int y, int button);
ZombatarColours* ZombatarColours_Delete(ZombatarColours* object, int how);
void ZombatarColours_Update(ZombatarColours* colours);
void ZombatarColours_Draw(ZombatarColours* colours, Graphics* g);
void ZombatarColours_MouseMove(ZombatarColours* colours, int x, int y);
void ZombatarColours_MouseUp(ZombatarColours* colours, int x, int y, int);
Zombatar* Zombatar_Delete(Zombatar* object, int how);
void Zombatar_Removed(Zombatar* screen, WidgetManager* manager);
void Zombatar_Update(Zombatar* screen);
void Zombatar_Draw(Zombatar* screen, Graphics* g);
void Zombatar_MouseMove(Zombatar* screen, int x, int y);
void Zombatar_MouseUp(Zombatar* screen, int x, int y, int);
void Zombatar_ButtonReleased(Zombatar* screen, int button);
void ZombatarDialog_ButtonPress(DialogListener* listenerPart, int);

WidgetTable MakeAchievementsTable() {
    WidgetTable table = kWidgetTable.Ours();
    table.Delete = Ours<AchievementsScreen_Delete>;
    table.Update = Ours<AchievementsScreen_Update>;
    table.Draw = Ours<AchievementsScreen_Draw>;
    table.KeyDown = Ours<AchievementsScreen_KeyDown>;
    table.MouseDownCounted = Ours<AchievementsScreen_MouseDown>;
    table.MouseUpCounted = Ours<AchievementsScreen_MouseUp>;
    table.MouseWheel = Ours<AchievementsScreen_MouseWheel>;
    return table;
}

WidgetTable MakeAwardTable() {
    WidgetTable table = kWidgetTable.Ours();
    table.Delete = Ours<AwardScreen_Delete>;
    table.RemovedFromManager = Ours<Widget_RemovedDefault>;
    table.Update = Ours<AwardScreen_Update>;
    table.Draw = Ours<AwardScreen_Draw>;
    table.Resize = Ours<AwardScreen_Resize>;
    table.KeyChar = Ours<AwardScreen_KeyChar>;
    table.MouseDownCounted = Ours<AwardScreen_MouseDown>;
    table.MouseUpCounted = Ours<AwardScreen_MouseUp>;
    return table;
}

WidgetTable MakeOverlayTable() {
    WidgetTable table = kWidgetTable.Ours();
    table.Delete = Ours<ScreenOverlay_Delete>;
    table.Draw = Ours<ScreenOverlay_Draw>;
    return table;
}

SeedChooserTable MakeSeedChooserTable() {
    SeedChooserTable table{kWidgetTable.Ours()};
    table.Delete = Ours<SeedChooser_Delete>;
    table.Update = Ours<SeedChooser_Update>;
    table.Draw = Ours<SeedChooser_Draw>;
    table.KeyChar = Ours<SeedChooser_KeyChar>;
    table.KeyDown = Ours<SeedChooser_KeyDown>;
    table.MouseDownCounted = Ours<SeedChooser_MouseDown>;
    table.MouseUpCounted = Ours<SeedChooser_MouseUp>;
    table.ButtonPressed = DoesNothing;
    table.ButtonReleased = Ours<SeedChooser_ButtonReleased>;
    return table;
}

GameDialogTable MakeAlmanacTable() {
    GameDialogTable table = kBaseDialogTable.Ours();
    table.Delete = Ours<AlmanacScreen_Delete>;
    table.AddedToManager = Ours<AlmanacScreen_Added>;
    table.RemovedFromManager = Ours<AlmanacScreen_Removed>;
    table.Update = Ours<AlmanacScreen_Update>;
    table.Draw = Ours<AlmanacScreen_Draw>;
    table.MouseDownCounted = Ours<AlmanacScreen_MouseDown>;
    table.MouseUpCounted = Ours<AlmanacScreen_MouseUp>;
    table.MouseWheel = Ours<AlmanacScreen_MouseWheel>;
    return table;
}

SliderListenerTable MakeAlmanacScrollTable() {
    SliderListenerTable table{};
    table.SliderMoved = DoesNothing;
    return table;
}

ScrollbarTable MakeAlmanacSliderTable() {
    ScrollbarTable table = kScrollbarTable.Ours();
    table.Delete = Ours<AlmanacSlider_Delete>;
    table.ResizeWithButtons = Ours<AlmanacSlider_Resize>;
    table.GetTrackSize = Ours<AlmanacSlider_TrackLength>;
    table.ClampValue = Ours<AlmanacSlider_ClampValue>;
    return table;
}

ButtonListenerTable MakeAlmanacSliderButtonsTable() {
    ButtonListenerTable table = kScrollbarButtonsTable.Ours();
    return table;
}

WidgetTable MakeChallengeTable() {
    WidgetTable table = kWidgetTable.Ours();
    table.Delete = Ours<ChallengeScreen_Delete>;
    table.AddedToManager = Ours<ChallengeScreen_Added>;
    table.RemovedFromManager = Ours<ChallengeScreen_Removed>;
    table.Update = Ours<ChallengeScreen_Update>;
    table.Draw = Ours<ChallengeScreen_Draw>;
    return table;
}

ButtonListenerTable MakeChallengeButtonsTable() {
    ButtonListenerTable table = kButtonListenerTable.Ours();
    table.Press = Ours<ChallengeScreen_ButtonPress>;
    table.Depress = Ours<ChallengeScreen_ButtonReleased>;
    return table;
}

WidgetTable MakeCreditsTable() {
    WidgetTable table = kWidgetTable.Ours();
    table.Delete = Ours<CreditScreen_Delete>;
    table.AddedToManager = Ours<CreditScreen_Added>;
    table.RemovedFromManager = Ours<CreditScreen_Removed>;
    table.Update = Ours<CreditScreen_Update>;
    table.Draw = Ours<CreditScreen_Draw>;
    table.DrawOverlay = Ours<CreditScreen_DrawFadeIn>;
    table.KeyDown = Ours<CreditScreen_KeyDown>;
    table.MouseUpCounted = DoesNothing;
    return table;
}

ButtonListenerTable MakeCreditsButtonsTable() {
    ButtonListenerTable table = kButtonListenerTable.Ours();
    table.Press = Ours<CreditScreen_ButtonPress>;
    table.Depress = Ours<CreditScreen_ButtonReleased>;
    return table;
}

WidgetTable MakeMenuTable() {
    WidgetTable table = kWidgetTable.Ours();
    table.Delete = Ours<MainMenu_Delete>;
    table.AddedToManager = Ours<MainMenu_Added>;
    table.RemovedFromManager = Ours<Widget_RemovedDefault>;
    table.Update = Ours<MainMenu_Update>;
    table.Draw = Ours<MainMenu_Draw>;
    table.DrawOverlay = Ours<MainMenu_DrawOverlay>;
    table.KeyChar = Ours<MainMenu_KeyChar>;
    table.KeyDown = Ours<MainMenu_KeyDown>;
    table.MouseDownCounted = Ours<MainMenu_MouseDown>;
    return table;
}

ButtonListenerTable MakeMenuButtonsTable() {
    ButtonListenerTable table = kButtonListenerTable.Ours();
    table.PressCounted = Ours<MainMenu_ButtonPressTwice>;
    table.Depress = Ours<MainMenu_ButtonReleased>;
    table.MouseEnter = Ours<MainMenu_ButtonEnter>;
    return table;
}

DialogTable MakeStoreTable() {
    DialogTable table = kDialogTable.Ours();
    table.Delete = Ours<StoreScreen_Delete>;
    table.AddedToManager = Ours<StoreScreen_Added>;
    table.RemovedFromManager = Ours<StoreScreen_Removed>;
    table.Update = Ours<StoreScreen_Update>;
    table.Draw = Ours<StoreScreen_Draw>;
    table.DrawOverlay = Ours<StoreScreen_DrawOverlay>;
    table.KeyChar = Ours<StoreScreen_KeyChar>;
    table.MouseDownCounted = Ours<StoreScreen_MouseDown>;
    return table;
}

ButtonListenerTable MakeStoreButtonsTable() {
    ButtonListenerTable table = kDialogButtonsTable.Ours();
    table.Press = Ours<StoreScreen_ButtonPress>;
    table.Depress = Ours<StoreScreen_ButtonReleased>;
    return table;
}

WidgetTable MakeTitleTable() {
    WidgetTable table = kWidgetTable.Ours();
    table.Delete = Ours<TitleScreen_Delete>;
    table.AddedToManager = Ours<TitleScreen_Added>;
    table.RemovedFromManager = Ours<TitleScreen_Removed>;
    table.Update = Ours<TitleScreen_Update>;
    table.Draw = Ours<TitleScreen_Draw>;
    table.Resize = Ours<AwardScreen_Resize>;
    table.KeyDown = Ours<TitleScreen_KeyDown>;
    table.MouseDownCounted = Ours<TitleScreen_MouseDown>;
    return table;
}

ButtonListenerTable MakeTitleButtonsTable() {
    ButtonListenerTable table = kButtonListenerTable.Ours();
    table.Press = Ours<TitleScreen_ButtonPress>;
    table.Depress = Ours<TitleScreen_ButtonReleased>;
    return table;
}

WidgetTable MakeBoardTable() {
    WidgetTable table = kWidgetTable.Ours();
    table.Delete = Ours<Board_Delete>;
    table.Update = Ours<Board_Update>;
    table.Draw = Ours<Board_Draw>;
    table.KeyChar = Ours<Board_KeyChar>;
    table.KeyDown = Ours<Board_KeyDown>;
    table.MouseMove = Ours<Board_MouseMove>;
    table.MouseDownCounted = Ours<Board_MouseDown>;
    table.MouseUpCounted = Ours<Board_MouseUp>;
    table.MouseDrag = Ours<Board_MouseMove>;
    return table;
}

ButtonListenerTable MakeBoardButtonsTable() {
    ButtonListenerTable table = kButtonListenerTable.Ours();
    return table;
}

WidgetTable MakeZombatarColoursTable() {
    WidgetTable table = kWidgetTable.Ours();
    table.Delete = Ours<ZombatarColours_Delete>;
    table.RemovedFromManager = Ours<Widget_RemovedDefault>;
    table.Update = Ours<ZombatarColours_Update>;
    table.Draw = Ours<ZombatarColours_Draw>;
    table.MouseMove = Ours<ZombatarColours_MouseMove>;
    table.MouseUpCounted = Ours<ZombatarColours_MouseUp>;
    return table;
}

ZombatarTable MakeZombatarTable() {
    ZombatarTable table{kWidgetTable.Ours()};
    table.Delete = Ours<Zombatar_Delete>;
    table.RemovedFromManager = Ours<Zombatar_Removed>;
    table.Update = Ours<Zombatar_Update>;
    table.Draw = Ours<Zombatar_Draw>;
    table.MouseMove = Ours<Zombatar_MouseMove>;
    table.MouseUpCounted = Ours<Zombatar_MouseUp>;
    table.ButtonReleased = Ours<Zombatar_ButtonReleased>;
    return table;
}

ButtonListenerTable MakeZombatarButtonsTable() {
    ButtonListenerTable table = kButtonListenerTable.Ours();
    table.Press = Ours<ZombatarDialog_ButtonPress>;
    return table;
}

void FillScreenTables() {
    kAchievementsTable.Fill();
    kAwardTable.Fill();
    kOverlayTable.Fill();
    kSeedChooserTable.Fill();
    kAlmanacTable.Fill();
    kAlmanacScrollTable.Fill();
    kAlmanacSliderTable.Fill();
    kAlmanacSliderButtonsTable.Fill();
    kChallengeTable.Fill();
    kChallengeButtonsTable.Fill();
    kCreditsTable.Fill();
    kCreditsButtonsTable.Fill();
    kMenuTable.Fill();
    kMenuButtonsTable.Fill();
    kStoreTable.Fill();
    kStoreButtonsTable.Fill();
    kTitleTable.Fill();
    kTitleButtonsTable.Fill();
    kBoardTable.Fill();
    kBoardButtonsTable.Fill();
    kZombatarColoursTable.Fill();
    kZombatarTable.Fill();
    kZombatarButtonsTable.Fill();
}
}  // namespace pvzre
