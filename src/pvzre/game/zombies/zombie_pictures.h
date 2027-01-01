#pragma once
// Where the original keeps the pictures that the zombies change to, once they are loaded.
#include "game_data.h"
#include <cstdint>

namespace pvzre {
enum class PictureName : std::uint32_t {
    BackupInnerarmHand = 0x72F3AC, BackupOuterarmUpper2 = 0x72F8E0, Backupdancerhead = 0x72F438, BalloonOuterarmUpper2 = 0x72F78C, Blank = 0x72F3F4, Bobsled1 = 0x72EED8,
    Bobsled2 = 0x72F678, Bobsled3 = 0x72F7A4, Bobsled4 = 0x72F5D4, BobsledInside = 0x72F4BC, BobsledOuterarmHand = 0x72F628, BobsledOuterarmUpper2 = 0x72F76C,
    Bobsledhead = 0x72F3DC, BossEyeglowBlue = 0x72F540, BossFootDamage1 = 0x72F7A8, BossFootDamage2 = 0x72EF14, BossHeadDamage1 = 0x72F7C0, BossHeadDamage2 = 0x72EBBC,
    BossIceballParticles = 0x72F724, BossJawDamage1 = 0x72F4C0, BossJawDamage2 = 0x72EBDC, BossMouthglowBlue = 0x72F368, BossOuterarmHandDamage1 = 0x72EBF8,
    BossOuterarmHandDamage2 = 0x72EEDC, BossOuterarmThumbDamage1 = 0x72F0DC, BossOuterarmThumbDamage2 = 0x72F7BC, Bucket2 = 0x72F860, Bucket3 = 0x72ED78,
    Bungeecord = 0x72F4AC, Bungeetarget = 0x72F720, CatapultPole = 0x72F86C, CatapultPoleDamage = 0x72F0FC, CatapultPoleDamageWithball = 0x72EE94,
    CatapultPoleWithball = 0x72EC48, CatapultSidingDamage = 0x72F8F4, Cone2 = 0x72EE68, Cone3 = 0x72F410, CornpultButterSplat = 0x72F55C, Dancerhead = 0x72F88C,
    DiggerHardhat2 = 0x72EC7C, DiggerHardhat3 = 0x72F03C, DiggerOuterarmUpper2 = 0x72EFB4, Diggerarm = 0x72F5B0, Diggerhead = 0x72F844, DiscoOuterarmHand = 0x72EEC4,
    DiscoOuterarmUpper2 = 0x72F788, DolphinriderOuterarmUpper2 = 0x72EE28, Dolphinriderhead = 0x72ED5C, Flag3 = 0x72F464, FootballHelmet2 = 0x72EDDC,
    FootballHelmet3 = 0x72F784, FootballLeftarmHand = 0x72EF70, FootballLeftarmUpper2 = 0x72F568, Footballhead = 0x72EFD8, GargantuarBody12 = 0x72F134,
    GargantuarBody13 = 0x72EE18, GargantuarDuckxing = 0x72EFC8, GargantuarFoot2 = 0x72F2A8, GargantuarHead2 = 0x72F46C, GargantuarHead2Redeye = 0x72F24C,
    GargantuarHeadRedeye = 0x72F39C, GargantuarOuterarmLower2 = 0x72EF6C, GargantuarZombie = 0x72F034, HeadGrossout = 0x72F624, HeadSunglasses1 = 0x72F21C,
    HeadSunglasses2 = 0x72F40C, HeadSunglasses3 = 0x72F644, HeadSunglasses4 = 0x72EBEC, Icetrap = 0x72F790, Icetrap2 = 0x72F670, ImpArm1Bone = 0x72EBB0,
    ImpArm2 = 0x72EF30, Imphead = 0x72EC54, JackboxOuterarmLower2 = 0x72EB9C, Jackboxarm = 0x72F570, Ladder1Damage1 = 0x72F1BC, Ladder1Damage2 = 0x72F408,
    LadderOuterarmUpper2 = 0x72F0F0, Ladderhead = 0x72F460, Mustache2 = 0x72F890, Mustache3 = 0x72EF50, OuterarmHand = 0x72EE24, OuterarmUpper2 = 0x72F2A4,
    PaperLeftarmLower = 0x72F524, PaperLeftarmUpper2 = 0x72EC44, PaperMadhead = 0x72F8A8, PaperPaper2 = 0x72EC68, PaperPaper3 = 0x72EF3C, Plantshadow = 0x72F574,
    Plantshadow2 = 0x72EDB0, PogoOuterarmUpper2 = 0x72F050, PogoStickDamage2A = 0x72F4E0, PogoStickDamage2B = 0x72F1B8, PogoStickhands2 = 0x72F008,
    PolevaulterOuterarmUpper2 = 0x72EF80, Polevaulterhead = 0x72F110, Screendoor2 = 0x72F404, Screendoor3 = 0x72F248, SnorkleHead = 0x72F61C,
    SnorkleOuterarmUpper2 = 0x72EFA8, Spotlight = 0x72F6E4, Spotlight2 = 0x72F324, TallnutCracked1 = 0x72EBC0, TallnutCracked2 = 0x72F414, WallnutCracked1 = 0x72ED24,
    WallnutCracked2 = 0x72F078, WhitewaterShadow = 0x72EF60, YetiOuterarmHand = 0x72F2E4, YetiOuterarmUpper2 = 0x72ED48, Yetihead = 0x72EE08, Zamboni1Damage1 = 0x72EDA4,
    Zamboni1Damage2 = 0x72F494, Zamboni2Damage1 = 0x72EDF4, Zamboni2Damage2 = 0x72EC34,
};
inline void* PictureOf(PictureName picture) { return GameVariable<void*>(static_cast<std::uint32_t>(picture)); }
}  // namespace pvzre
