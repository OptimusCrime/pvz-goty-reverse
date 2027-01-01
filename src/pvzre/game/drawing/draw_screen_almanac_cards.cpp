// The cards of the almanac: their words are looked up and laid out when a plant or zombie is chosen (re/almanac.md).
#include "framework/tables/font_tables.h"
#include "framework/tables/widget_tables.h"
#include "game_data.h"
#include "framework/misc/text_print.h"
#include "game/drawing/draw_screen_almanac.h"

namespace pvzre {
bool Almanac_ZombieReadable(AlmanacScreen* almanac, ZombieKind kind);

namespace {
constexpr GameTextAt g_patternHeading{0x6EB354}, g_patternDescription{0x6EB36C}, g_patternCost{0x6EB380}, g_patternName{0x6EB498};
void* Font() { return PictureAt(0x72F440); }
int Spacing() { return CallVirtual(Font(), &FontTable::GetHeight); }

template <class Make> void Become(Text& text, Make make) {
    MadeText made;
    String_AssignPart(&text, make(&made), 0, -1);
}
void Replace(Text& text, const char* mark, const char* by) {
    const OwnText words(by);
    Become(text, [&](Text* made) { return Text_ReplaceName(made, &text, mark, &words); });
}
int DrawInk(Graphics* g, const Text& text, const Rect& frame, int how, bool all) {  // nothing is drawn: how high would it be
    return Text_DrawLines(g, &text, &frame, Font(), how, false, all, kInk.red, kInk.green, kInk.blue, kInk.alpha);
}
void Clear(AlmanacCardWords& card) {
    for (Text* text : {&card.name, &card.heading, &card.describedAs, &card.description, &card.cost, &card.recharge}) String_AssignLetters(text, g_noText, 0);
}
void TakeHeading(Graphics* g, AlmanacCardWords& card, const Rect& frame) {
    const int height = DrawInk(g, card.heading, frame, card.how, false);
    card.words.y += height;
    card.words.height -= height;
}
// The words of these two marks set colours, they take no room.
struct Unmarked : MadeText {
    explicit Unmarked(const Text& text) {
        {
            const OwnText nothing(g_noText);
            Text_ReplaceName(this, &text, GameText(0x6EB448), &nothing);
        }
        Replace(*this, GameText(0x6EB454), g_noText);
    }
};
int WidthOf(const Text& text) {
    MadeText shown;
    const Text* const words = Text_Lookup(&shown, &text);
    return CallVirtual(Font(), &FontTable::StringWidth, words);
}

// The slider stands beside the words if they are higher than their frame.
void PlaceSlider(AlmanacScreen* almanac, AlmanacCardWords& card, const Rect& frame, const void* colours) {
    constexpr double kWhole = 100;
    const double kPart = GameVariable<const double>(0x72CF90);
    CallVirtual(almanac->slider, &ScrollbarTable::SetValue, 0.0);
    card.scroll = 0;
    if (card.height <= card.words.height) {
        CallVirtual(almanac->slider, &WidgetTable::SetVisible, false);
        return;
    }
    card.words = frame;
    CallVirtual(almanac->slider, &WidgetTable::SetColors, colours, 7);
    CallVirtual(almanac->slider, &WidgetTable::SetVisible, true);
    CallVirtual(almanac->slider, &ScrollbarTable::ResizeWithButtons, card.words.width + card.words.x - 6, card.words.y, 8, card.words.height);
    card.words.width -= 7;
    CallVirtual(almanac->slider, &ScrollbarTable::SetPageSize, static_cast<double>(card.words.height) / card.height * kPart * kWhole);
}
void SetRecharge(AlmanacCardWords& card, int recharge) {
    constexpr int kShort = 750, kLong = 3000;
    String_AssignLetters(&card.recharge, GameText(0x6EB3AC), 46);
    Replace(card.recharge, GameText(0x6EB3F0), GameText(recharge == kShort ? 0x6EB3DC : recharge == kLong ? 0x6EB404 : 0x6EB418));
    Replace(card.recharge, GameText(0x6EB43C), GameText(0x6EB430));
}
// Cost and recharge stand side by side if each has the room, else below each other.
void PlaceCostAndRecharge(AlmanacCardWords& card) {
    const Unmarked cost(card.cost), recharge(card.recharge);
    const int costWidth = WidthOf(cost), rechargeWidth = WidthOf(recharge);
    card.rechargeHow = 1;
    if (costWidth <= card.costPlace.width && rechargeWidth <= card.rechargePlace.width) {
        card.words.height -= Spacing();
        return;
    }
    card.costPlace.width = card.rechargePlace.width = card.rechargePlace.width + card.costPlace.width;
    card.costPlace.y -= Spacing();
    card.words.height -= 2 * Spacing();
    card.rechargePlace.x = card.costPlace.x;
    card.rechargeHow = 0;
}
}  // namespace

void Almanac_DrawZombieCard(AlmanacScreen* almanac, Graphics* g) {
    AlmanacCardWords& card = WordsOf(almanac);
    const ZombieRow& row = g_zombieRows[static_cast<int>(almanac->zombie)];
    card.headingPlace = {485, 377, 258, 230};
    card.words = {485, 377, 258, 160};
    Clear(card);
    if (Almanac_ZombieReadable(almanac, almanac->zombie)) {
        MadeText heading;
        Text_Format(&heading, g_patternHeading, row.name);
        Become(card.describedAs, [&](Text* made) { return Text_Format(made, g_patternDescription, row.name); });
        Become(card.heading, [&](Text* made) { return Text_Translate(made, Letters(&heading)); });
        Become(card.description, [&](Text* made) { return Text_Translate(made, Letters(&card.describedAs)); });
        card.how = 0;
    } else {
        constexpr int kMiddle = 5;
        String_AssignLetters(&card.description, GameText(0x6EB45C), 33);
        card.how = kMiddle;
    }
    if (almanac->zombie == ZombieKind::Yeti && IsYetiSecret(almanac->ownApp->player)) String_AssignLetters(&card.name, GameText(0x6EB480), 21);
    else Become(card.name, [&](Text* made) { return Text_Format(made, g_patternName, row.name); });
    TakeHeading(g, card, card.words);
    GraphicsCopy page(g);
    Graphics_ClipRectOf(&page, &card.words);
    page.y = card.scroll;
    card.height = DrawInk(&page, card.description, card.words, card.how, true);
    PlaceSlider(almanac, card, card.words, GameText(0x72C8F8));
    card.placed = true;
}
REPLACE_VOID(0x403610, 4, Almanac_DrawZombieCard, edi, s0)

void Almanac_DrawPlantCard(AlmanacScreen* almanac, Graphics* g) {
    AlmanacCardWords& card = WordsOf(almanac);
    const PlantRow& row = g_plantRows[static_cast<int>(almanac->plant)];
    card.headingPlace = card.words = {485, 309, 258, 230};
    card.costPlace = {485, 520, 134, 50};
    card.rechargePlace = {600, 520, 139, 50};
    Clear(card);
    Become(card.name, [&](Text* made) { return Plant_Name(made, almanac->plant, PlantKind::None); });
    Become(card.heading, [&](Text* made) { return Text_Format(made, g_patternHeading, row.name); });
    Become(card.heading, [&](Text* made) { return Text_Translate(made, Letters(&card.heading)); });
    Become(card.describedAs, [&](Text* made) { return Text_Format(made, g_patternDescription, row.name); });
    Become(card.describedAs, [&](Text* made) { return Text_Translate(made, Letters(&card.describedAs)); });
    Become(card.description, [&](Text* made) { return Text_Translate(made, Letters(&card.describedAs)); });
    const int heading = DrawInk(g, card.heading, card.headingPlace, 0, false);
    card.words.y += heading;
    card.words.height -= heading;
    if (almanac->plant != PlantKind::Imitater) {
        Become(card.cost, [&](Text* made) { return Text_Format(made, g_patternCost, row.cost); });
        Replace(card.cost, GameText(0x6EB3A4), GameText(0x6EB39C));
        SetRecharge(card, row.recharge);
        PlaceCostAndRecharge(card);
    }
    GraphicsCopy page(g);
    Graphics_ClipRectOf(&page, &card.words);
    page.y = card.scroll;
    const Rect frame{card.words.x, card.words.y, card.words.width, card.words.height - 4};
    card.height = DrawInk(&page, card.description, frame, 0, true);
    PlaceSlider(almanac, card, frame, GameText(0x72C898));
    card.placed = true;
}
REPLACE_VOID(0x402930, 8, Almanac_DrawPlantCard, s0, s1)
}  // namespace pvzre
