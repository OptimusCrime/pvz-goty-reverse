// The shop out of the neighbour's car (re/shop.md, re/drawing_details.md).
#include "game/drawing/draw_screens.h"
#include "game/object_calls.h"

namespace pvzre {
int Store_ItemOnPage(StoreScreen* store, int place);
bool Store_ItemComingSoon(StoreScreen* store, int item);
bool Store_ItemSoldOut(StoreScreen* store, int item);
bool Store_ItemNotOffered(StoreScreen* store, int item);
int Store_ItemPrice(int item);
bool Store_PageShown(StoreScreen* store, int page);
int Curve_WholeNumber(int start, int end, int now, int from, int to, CurveKind curve);
void ZenGarden_DrawPotSmall(Garden* garden, Graphics* g, PottedPlant* potted, float x, float y);
void CrazyDave_DrawTalk(App* app, Graphics* g);

namespace {
enum Item { kLastPlantItem = 8, kGolden = 9, kFirstMarigold = 10, kLastMarigold = 12, kPlantFood = 14, kSprays = 15, kPacketPlaces = 21, kPremium = 30 };
constexpr int kPlaces = 8, kInFirstRow = 3, kPages = 4, kMiddle = 5, kFirstUpgrade = 40;
constexpr struct { int item; std::uintptr_t picture; int x, y; } kPictures[] = {
    {22, 0x72ED60, 1, 7}, {24, 0x72F498, -5, 10}, {23, 0x72F69C, 0, 28}, {8, 0x72EDE0, 0, 0}, {18, 0x72F16C, -8, 2}, {25, 0x72EDE8, -8, 2}, {27, 0x72EC50, -8, 2}, {29, 0x72EEF4, -1, 13}, {30, 0x72F4D0, 0, -9},
    {28, 0x72EDD8, -11, -2}, {20, 0x72EF40, -24, 14}, {13, 0x72EFDC, -14, -4}, {kPlantFood, 0x72EB80, -11, -2}, {16, 0x72EEFC, -12, 3}, {kSprays, 0x72EF1C, -12, 3}, {17, 0x72F140, -12, 3}, {19, 0x72F058, -12, 3}};
const char* Key(std::uintptr_t at) { return reinterpret_cast<const char*>(at); }
Shift PlaceOf(int place) { return place <= kInFirstRow ? Shift{place * 74 + 422, 206} : Shift{place * 74 + 76, 310}; }

void Lighten(Graphics* g, int alpha) {
    const Colour light{kFull, kFull, kFull, alpha};
    Graphics_SetColor(g, &light);
}
// How many packets one can take after this was bought.
void DrawPacketPlaces(StoreScreen* store, Graphics* g, const Shift& at, bool pointed) {
    if (pointed) Lighten(g, 32);
    Graphics_DrawImage(g, PictureAt(0x72F004), at.x - 7, at.y + 7);
    if (pointed) {
        Graphics_SetDrawMode(g, kLaidOver);
        Graphics_SetColorizeImages(g, false);
    }
    const int places = FieldAt<int>(store->app->player, 0x240) + 7;
    MadeText words;
    {
        const OwnText pattern(Key(0x6F95B0));
        Text_ReplaceNumber(&words, &pattern, Key(0x6EE3D4), places);
    }
    const Rect frame{at.x, at.y + 6, 55, 70};
    Text_DrawWrapped(&words, &frame, &g_white, g, PictureAt(0x72EF94), kMiddle, false);
}
void DrawThing(int item, const Shift& at, Graphics* g, StoreScreen* store) {
    for (const auto& picture : kPictures) {
        if (picture.item != item) continue;
        Graphics_DrawImage(g, PictureAt(picture.picture), at.x + picture.x, at.y + picture.y);
        if (item != kPlantFood && item != kSprays) return;
        const OwnText amount(Key(0x6F95C8));
        Text_DrawCentred(&amount, PictureAt(0x72EF94), at.x + 54, g, at.y + 62, kTextBefore, g_white.red, g_white.green, g_white.blue, g_white.alpha);
        return;
    }
    if (item == kGolden) return;
    const float x = static_cast<float>(at.x), y = static_cast<float>(at.y);
    if (item >= kFirstMarigold && item <= kLastMarigold) ZenGarden_DrawPotSmall(store->app->garden, g, &store->marigold, x, y);
    else SeedPacket_Draw(g, x, y, static_cast<PlantKind>(item + kFirstUpgrade), PlantKind::None, 0, kFull, false, false);
}
void DrawAcross(Graphics* g, const char* words, const Rect& frame) {
    const OwnText text(words);
    const Colour red{kFull, 0, 0, kFull};
    Text_DrawWrapped(&text, &frame, &red, g, PictureAt(0x72EF94), kMiddle, false);
}
bool IsNight(const Player* player) { return player && ((player->level >= 11 && player->level <= 20) || (player->level >= 31 && player->level <= 40) || player->level == 50); }
}  // namespace

void Store_DrawItem(int item, int place, Graphics* g, StoreScreen* store, bool pointed) {
    if (pointed) {
        Graphics_SetDrawMode(g, kAdded);
        Lighten(g, 96);
        Graphics_SetColorizeImages(g, true);
    }
    const Shift at = PlaceOf(place);
    if (item == kPacketPlaces) DrawPacketPlaces(store, g, at, pointed);
    else DrawThing(item, at, g, store);
    Graphics_SetColorizeImages(g, false);
    Graphics_SetDrawMode(g, kLaidOver);
}
REPLACE_VOID(0x4997A0, 8, Store_DrawItem, ecx, edx, esi, s0, s1)

// One place in the car: the thing, its price, and across it that it is sold or not there yet.
void Store_DrawSlot(StoreScreen* store, Graphics* g, int place, int item) {
    if (Store_ItemNotOffered(store, item)) return;
    Store_DrawItem(item, place, g, store, false);
    const Shift at = PlaceOf(place);
    if (item != kPremium) {
        Graphics_DrawImage(g, PictureAt(0x72EB98), at.x - 3, at.y + 70);
        MadeText price;
        Text_FormatMoney(&price, Store_ItemPrice(item));
        DrawAbout(g, &price, PictureAt(0x72F440), at.x + 23, at.y + 85, {0, 0, 0, kFull});
    }
    if (Store_ItemComingSoon(store, item)) DrawAcross(g, Key(0x6F95CC), {at.x - (item == 1 || item == kPacketPlaces ? 4 : 0), at.y, 60, 70});
    else if (Store_ItemSoldOut(store, item)) DrawAcross(g, Key(0x6F95DC), {at.x, at.y, 50, 70});
    else if (store->pointed == item) {
        if (static_cast<unsigned>(item) <= kLastPlantItem) Graphics_DrawImage(g, PictureAt(0x72F868), at.x, at.y);
        else Store_DrawItem(item, place, g, store, true);
    }
}
REPLACE_VOID(0x499CE0, 16, Store_DrawSlot, s0, s1, s2, s3)

void StoreScreen_Draw(StoreScreen* store, Graphics* g) {
    const auto shaken = [&](std::uintptr_t picture, int x, int y) { Graphics_DrawImage(g, PictureAt(picture), store->shakeX + x, store->shakeY + y); };
    Graphics_SetLinearBlend(g, true);
    store->loaded = true;
    const int signY = Curve_WholeNumber(50, 110, store->time, -150, 0, static_cast<CurveKind>(4));
    Graphics_DrawImage(g, PictureAt(IsNight(store->app->player) ? 0x72F89C : 0x72F3B0), 0, 0);
    if (!store->shaking && store->open) {
        shaken(0x72F1D8, 196, 138);
        shaken(0x72EE54, 299, 0);
        if (IsNight(store->app->player)) shaken(0x72F444, 668, 193);
    } else {
        shaken(0x72EF84, 196, 138);
        if (IsNight(store->app->player)) {
            shaken(0x72F444, 668, 193);
            shaken(0x72F094, 337, 187);
        }
    }
    Graphics_DrawImage(g, PictureAt(0x72F224), 285, signY);
    GraphicsCopy page(g);
    page.x = static_cast<float>(page.x - 42.0);
    page.y = static_cast<float>(page.y + 68.0);
    CrazyDave_DrawTalk(store->app, &page);
    if (!store->shaking && store->open) {
        for (int place = 0; place < kPlaces; ++place) {
            const int item = Store_ItemOnPage(store, place);
            if (item != -1) Store_DrawSlot(store, g, place, item);
        }
    }
    Graphics_DrawImage(g, PictureAt(0x72F70C), 650, 559);
    const Colour green{180, kFull, 90, kFull};
    Graphics_SetColor(g, &green);
    Graphics_SetFont(g, PictureAt(0x72EDE4));
    MadeText money;
    Text_FormatMoney(&money, store->app->player->money);
    const int width = CallVirtual<int>(PictureAt(0x72EDE4), kFontWidth, static_cast<const Text*>(&money));
    Graphics_DrawString(g, &money, 766 - width, 583);
    if (FieldAt<bool>(store->pageBefore, 0x66)) return;
    int pages = 0;
    for (int i = 0; i < kPages; ++i) pages += Store_PageShown(store, i);
    OwnText line(g_noText);
    {
        const OwnText pattern(Key(0x6F95E8));
        MadeText made;
        String_AssignPart(&line, Text_ReplaceNumber(&made, &pattern, Key(0x6ED8B4), store->page + 1), 0, -1);
    }
    {
        MadeText made;
        String_AssignPart(&line, Text_ReplaceNumber(&made, &line, Key(0x6F95F8), pages), 0, -1);
    }
    DrawAbout(g, &line, PictureAt(0x72F440), 470, 500, {128, 128, 128, kFull});
}
REPLACE_VOID(0x49A030, 4, StoreScreen_Draw, ecx, s0)
}  // namespace pvzre
