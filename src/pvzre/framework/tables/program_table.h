#pragma once
// The program: the framework's entries, the game's among them. It hears from buttons too, so its table begins with a listener's. See virtual_call.h.
#include <cstdint>
#include "framework/tables/widget_tables.h"
#include "framework/tables/virtual_call.h"

namespace pvzre {
namespace misc { template <class Value, class Key> struct Map; }
struct Text;
struct Buffer;
struct Dialog;
struct PictureRef;
struct WideText;

struct ProgramTable : ButtonListenerTable {
    Entry<bool(bool mayWait)> RunUpdates;                                                                       // 0x1c
    Entry<void()> UpdateFrame;                                                                                  // 0x20
    Entry<bool()> UpdateFrames;                                                                                 // 0x24
    Entry<void(float part)> UpdateFramesF;                                                                      // 0x28
    Entry<void()> MakeWindow;                                                                                   // 0x2c
    Entry<void()> UpdatePointer;                                                                                // 0x30
    Entry<void()> ReInitImages;                                                                                 // 0x34
    Entry<void()> DeleteNativeImageData;                                                                        // 0x38
    Entry<void()> DeleteExtraImageData;                                                                         // 0x3c
    Entry<void()> LoadingCompleted;                                                                                 // 0x40
    Entry<void*(int how)> Delete;                                                                               // 0x44
    Entry<void*(void* window)> CreateMusicInterface;                                                            // 0x48
    Entry<void()> LoadSettings;                                                                                 // 0x4c
    Entry<void()> ShutdownHook;                                                                                 // 0x50
    Entry<void()> MaybeShowAd;                                                                                  // 0x54
    Entry<void()> LoadingThread;                                                                                // 0x58
    Entry<void()> WriteRegistry;                                                                                // 0x5c
    Entry<void()> ReadRegistry;                                                                                 // 0x60
    Entry<void*(int number, bool modal, const Text* heading, const Text* words, const Text* foot, int buttons)> NewDialog;  // 0x64
    Entry<void()> DeveloperSlot26;                                                                              // 0x68
    Entry<void()> BeginPopup;                                                                                   // 0x6c
    Entry<void()> EndPopup;                                                                                     // 0x70
    Entry<int(const WideText* words, const WideText* heading, int kind)> MsgBoxText;                            // 0x74
    Entry<int(const Text* words, const Text* heading, int kind)> MessageBox;                                    // 0x78
    Entry<void(const WideText* words)> PopupWide;                                                               // 0x7c
    Entry<void(const Text* words)> Popup;                                                                       // 0x80
    Entry<void(const Text* error)> LogScreenSaverError;                                                         // 0x84
    Entry<void(void* widget)> SafeDeleteWidget;                                                                 // 0x88
    Entry<void(const Text* page)> OpenBrowser;                                                                  // 0x8c
    Entry<void(const Text* address)> BrowserOpened;                                                             // 0x90
    Entry<bool(const Text* page, bool ends)> ShowOpeningBrowser;                                                // 0x94
    Entry<Text*(Text* result, const Text* path)> GetProductVersion;                                             // 0x98
    Entry<void()> CrashHappened;                                                                                // 0x9c
    Entry<void()> GetCrashInfo;                                                                                 // 0xa0
    Entry<void()> GetCrashWebParams;                                                                            // 0xa4
    Entry<void()> Shutdown;                                                                                     // 0xa8
    Entry<void()> ReadCommandLine;                                                                              // 0xac
    Entry<void(const Text* line)> SplitCommandLine;                                                             // 0xb0
    Entry<void(Text* name, Text* value)> CommandLineArgument;                                                   // 0xb4
    Entry<void(int what, std::uint32_t message)> HandleNotifyGameMessage;                                       // 0xb8
    Entry<void()> HandleGameAlreadyRunning;                                                                     // 0xbc
    Entry<void()> Start;                                                                                        // 0xc0
    Entry<void()> Init;                                                                                         // 0xc4
    Entry<void()> PreDirectDrawHook;                                                                            // 0xc8
    Entry<void()> PostDirectDrawHook;                                                                           // 0xcc
    Entry<bool(const char* folder)> ChangeFolderHook;                                                                             // 0xd0
    Entry<void(int number, int pan)> PlaySamplePanned;                                                          // 0xd4
    Entry<void(int sound)> PlaySample;                                                                          // 0xd8
    Entry<double()> GetMasterVolume;                                                                            // 0xdc
    Entry<double()> GetMusicVolume;                                                                             // 0xe0
    Entry<double()> GetSfxVolume;                                                                               // 0xe4
    Entry<bool()> IsMuted;                                                                                      // 0xe8
    Entry<void(double volume)> SetMasterVolume;                                                                 // 0xec
    Entry<void(double volume)> SetMusicVolume;                                                                  // 0xf0
    Entry<void(double volume)> SetSfxVolume;                                                                    // 0xf4
    Entry<void(bool byItself)> Mute;                                                                            // 0xf8
    Entry<void(bool byItself)> Unmute;                                                                          // 0xfc
    Entry<double()> GetLoadingThreadProgress;                                                                   // 0x100
    Entry<void*(const Text* path, bool keepsBits)> GetImage;                                                    // 0x104
    Entry<PictureRef*(PictureRef* result, const Text* name, const Text* variant, void* picture, bool* isNew)> SetSharedImage;  // 0x108
    Entry<PictureRef*(PictureRef* result, const Text* name, const Text* variant, bool* isNew)> GetSharedImage;  // 0x10c
    Entry<void(bool window, bool in3D, bool force)> SwitchWindowMode;                                           // 0x110
    Entry<void(bool windowed)> SwitchWindowed;                                                                  // 0x114
    Entry<void()> SwitchScreenModeAgain;                                                                        // 0x118
    Entry<void(bool off)> SetAlphaDisabled;                                                                     // 0x11c
    Entry<void*(int number, bool modal, const Text* heading, const Text* words, const Text* foot, int buttons)> ShowDialogText;  // 0x120
    Entry<Dialog*(int number)> GetDialog;                                                                       // 0x124
    Entry<void(Dialog* dialog)> AddDialog;                                                                      // 0x128
    Entry<void(int number, Dialog* dialog)> AddDialogWithId;                                                    // 0x12c
    Entry<bool(const Dialog* dialog)> KillDialogRemove;                                                         // 0x130
    Entry<bool(int number)> CloseDialog;                                                                        // 0x134
    Entry<bool(int number, bool removes, bool deletes)> KillDialogDelete;                                       // 0x138
    Entry<int()> GetDialogCount;                                                                                // 0x13c
    Entry<void()> DialogAdded;                                                                                  // 0x140
    Entry<void()> ModalDialogClosed;                                                                            // 0x144
    Entry<void()> GotFocus;                                                                                     // 0x148
    Entry<void()> PauseOnFocusLoss;                                                                             // 0x14c
    Entry<bool(int key)> IsAltKeyUsed;                                                                          // 0x150
    Entry<bool(int key)> DebugKey;                                                                              // 0x154
    Entry<bool(int, bool, bool)> DebugKeyDownAsync;                                                             // 0x158
    Entry<bool()> CloseAsked;                                                                                   // 0x15c
    Entry<void()> Slot88;                                                                                       // 0x160
    Entry<Text*(Text* result)> GetCrashText;                                                                    // 0x164
    Entry<bool(Buffer* buffer, const Text* path)> CheckSignature;                                               // 0x168
    Entry<bool()> DrawDirtyStuff;                                                                               // 0x16c
    Entry<void(const void* clip)> Redraw;                                                                       // 0x170
    Entry<void()> InitProperties;                                                                               // 0x174
    Entry<void()> RunMessages;                                                                                  // 0x178
    Entry<bool(bool* updated)> UpdateStep;                                                                        // 0x17c
    Entry<bool()> Loop;                                                                                     // 0x180
    Entry<bool()> MayRestoreWindow;                                                                             // 0x184
    Entry<bool(void* window, std::uint32_t kind, std::uintptr_t what, std::uintptr_t where, int* answer)> HandleCopyData;  // 0x188
    Entry<void()> Licence99;                                                                                    // 0x18c
    Entry<void()> Licence100;                                                                                   // 0x190
    Entry<void()> Licence101;                                                                                   // 0x194
    Entry<void()> Licence102;                                                                                   // 0x198
    Entry<bool(const Text* path, const misc::Map<Text, Text>* values)> OpenHtmlTemplate;                                      // 0x19c
    Entry<void()> OpenDownloadedAd;                                                                             // 0x1a0
    Entry<void(const WideText* words)> WordsFromNeighbour;                                                                            // 0x1a4
    Entry<void()> LeaveTitle;                                                                                   // 0x1a8
    Entry<void(bool ends)> ResourceError;                                                                       // 0x1ac
    Entry<void(int dialog, int button)> ButtonPress;                                                            // 0x1b0
    Entry<void(int dialog, int button)> ButtonDepress;                                                          // 0x1b4
};
// What looked after the adverts.
struct InternetManagerTable {
    Entry<void(const Text* words)> AddPopupFromText;  // 0x0
    Entry<void*(int how)> Delete;                     // 0x4
};
}  // namespace pvzre
