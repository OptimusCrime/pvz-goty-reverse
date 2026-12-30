#pragma once
// Places in the tables of virtual functions, in bytes, for CallVirtual (re/vtables.tsv has the tables, re/framework.md what the functions do).

namespace pvzre {
enum ObjectCall : int { kDelete = 0 };  // the argument: 1 with its memory
// Every widget; the first ones are those of anything that holds widgets.
enum WidgetCall : int {
    kWidgetAdd = 0xC, kWidgetRemove = 0x10, kWidgetToFront = 0x2C, kWidgetMark = 0x44, kWidgetUpdate = 0x58, kWidgetDraw = 0x68, kWidgetShow = 0x7C, kWidgetColours = 0x80, kWidgetSetColour = 0x88,
    kWidgetColour = 0x90, kWidgetDisable = 0x94, kWidgetPlace = 0xA0, kWidgetMove = 0xA4, kWidgetLetter = 0xBC, kWidgetContains = 0x110
};
enum WindowCall : int { kWindowAdd = 0xC, kWindowRemove = 0x10, kWindowFocus = 0x20, kWindowMarkAll = 0x28, kWindowToFront = 0x2C, kWindowToBack = 0x30 };
enum DialogCall : int { kDialogHeight = 0x124, kDialogWait = 0x12C };
enum CheckboxCall : int { kCheckboxSet = 0x118, kCheckboxIsOn = 0x11C };
enum SeedChoiceCall : int { kSeedChoicePress = 0x11C };
enum ScrollbarCall : int { kScrollbarPage = 0x120, kScrollbarValue = 0x124, kScrollbarPlace = 0x144 };
enum ListCall : int { kListSetLine = 0x128 };
enum ListenerCall : int { kListenerFirst = 0, kListenerSecond = 4 };  // a listener's functions have a table of their own
enum AppCall : int {
    kAppDeleteLater = 0x88, kAppShutDown = 0xA8, kAppPlaySample = 0xD8, kAppSwitchMode = 0x110, kAppAsk = 0x120, kAppFindDialog = 0x124, kAppAddDialog = 0x12C, kAppEndDialog = 0x134,
    kAppDialogCount = 0x13C, kAppDrawMarked = 0x16C
};
enum FontCall : int {
    kFontAscent = 4, kFontAscentPadding = 8, kFontDescent = 0xC, kFontHeight = 0x10, kFontLineSpacing = 0x18, kFontWidth = 0x1C, kFontLetterWidth = 0x20, kFontLetterWidthAfter = 0x24, kFontDraw = 0x28
};
enum PlayingCall : int { kPlayingRelease = 4, kPlayingPitch = 0x10, kPlayingVolume = 0x14, kPlayingStart = 0x1C, kPlayingStop = 0x20, kPlayingPlays = 0x24 };
enum SoundOutputCall : int { kSoundOutputVoice = 0x20 };
enum MusicOutputCall : int { kMusicPlay = 8, kMusicStop = 0xC, kMusicVolume = 0x38 };
enum StoneButtonCall : int { kStoneShow = 4, kStonePlace = 0xC, kStoneLabel = 0x10 };  // no widgets: a table of their own
enum TargetCall : int { kTargetTriangles = 0x38 };  // the picture that is drawn on
enum StorageCall : int { kStorageFiles = 0x10 };    // Steam's: how many files the cloud holds
enum UserCall : int { kUserIsLoggedOn = 4 };
enum StatisticsCall : int { kStatisticsAskFor = 0, kStatisticsIsReached = 0x18, kStatisticsReach = 0x1C, kStatisticsKeep = 0x28 };  // Steam's achievements
}  // namespace pvzre
