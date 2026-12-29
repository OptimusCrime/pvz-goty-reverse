// To the shop from the garden and from the tree, and back (re/garden_life.md, re/shop.md).
#include "game/garden_shared.h"

namespace pvzre {
void TreeOfWisdom_TakeFood(Challenge* challenge);
void ZenGarden_AddSnail(Garden* garden);
void ZenGarden_LeaveGarden(Garden* garden);
void ZenGarden_Start(Garden* garden);

namespace {
enum BackTo { kToGarden = 2, kToTree = 3 };
constexpr int kLessonShop = 0x19, kLessonFeed = 0x1A;

void LabelBack(StoreScreen* shop) {
    NamedText text(names::shopBack);
    Button_SetText(shop->back, &text);
}
// Returns when the shop is closed.
void WaitFor(StoreScreen* shop, int backTo) {
    constexpr int kWaitForResult = 0x12C;
    shop->page = backTo;
    CallVirtual<void>(shop, kWaitForResult, 1);
}
void PlayGardenTune(App* app) {
    constexpr int kGardenTune = 8, kFromStart = -1, kNoDrums = -1;
    if (app->music->tune == kGardenTune) return;
    Music_Stop(app->music);
    Music_Play(app->music, kGardenTune, kFromStart, kNoDrums);
}
}  // namespace

void TreeOfWisdom_OpenStore(Challenge* challenge) {
    TreeOfWisdom_TakeFood(challenge);
    StoreScreen* shop = GameApp_ShowStoreScreen(challenge->app);
    LabelBack(shop);
    WaitFor(shop, kToTree);
    PlayGardenTune(challenge->app);
}
REPLACE_VOID(0x431650, 4, TreeOfWisdom_OpenStore, s0)

void ZenGarden_OpenStore(Garden* garden) {
    constexpr int kFirstVisitLine = 2600, kFoodInShop = 14, kFiveGiven = 1005, kUntilFed = 17;
    ZenGarden_LeaveGarden(garden);
    StoreScreen* shop = GameApp_ShowStoreScreen(garden->app);
    if (garden->board->lesson == kLessonShop) {
        StoreScreen_StartWithLine(shop, kFirstVisitLine);
        garden->app->player->bought[kFoodInShop] = kFiveGiven;
    }
    LabelBack(shop);
    WaitFor(shop, kToGarden);
    if (shop->toTree) {
        App_RemoveBoard(garden->app);
        App_StartMode(garden->app, Mode::Tree, false);
        return;
    }
    PlayGardenTune(garden->app);
    if (garden->board->lesson == kLessonShop) {
        {
            NamedText text(names::gardenFeedNow);
            Message_Show(garden->board->message, &text, kUntilFed);
            garden->board->advice = -1;
        }
        garden->board->lesson = kLessonFeed;
    }
    ZenGarden_AddSnail(garden);
}
REPLACE_VOID(0x530BF0, 4, ZenGarden_OpenStore, s0)

// The tree as high as it has grown, and six clouds, each somewhere on its way or still to come.
void TreeOfWisdom_Construct(Challenge* challenge) {
    constexpr int kAnimationTree = 0x75, kAnimationClouds = 0x76, kLooksUpTo = 50, kNoFood = 1000, kStays = 3, kIsSilent = 13;
    static const struct { const char* prefix; int group; } kLayers[] = {
        {names::treeGroup1, 1}, {names::treeGroup2, 2}, {names::treeGroup3, 3}, {names::treeGroup4a, 4}, {names::treeGroup4b, 4}, {names::treeGroup4c, 4}};
    Reanim_EnsureLoaded(kAnimationTree, 1);
    Animation* tree = Reanim_AddToPool(challenge->app->effects->animations, kAnimationTree, 0.5f, 0.5f, 0);
    tree->hanging = true;
    for (const auto& layer : kLayers) Reanim_SetGroupByPrefix(tree, layer.prefix, layer.group);
    Reanim_KeepUntilGone(tree, nullptr);
    challenge->animation = tree->id;
    const int grown = challenge->app->player->best[static_cast<int>(challenge->app->mode)], height = grown <= 1 ? 1 : grown >= kLooksUpTo ? kLooksUpTo : grown;
    Text part;
    Text_FormatNumber(&part, names::partTreeAtHeight, height);
    Reanim_PlayAndStart(tree, CharactersOf(part), kStays, 0, 18);
    if (height == 1 && challenge->app->player->treeFood < kNoFood) {  // never fed: it comes out of the ground first
        tree->frameCount += tree->firstFrame;
        tree->firstFrame = 0;
    } else tree->at = 0.99f;

    for (int i = 0; i < 6; ++i) {
        Animation* cloud = Reanim_AddToPool(challenge->app->effects->animations, kAnimationClouds, 0, 0, 0);
        Text name;
        Text_FormatNumber(&name, names::partCloud, i + 1);
        cloud->loop = kStays;
        cloud->loops = 0;
        Reanim_SetPart(cloud, CharactersOf(name));
        challenge->clouds[i] = cloud->id;
        int& wait = challenge->cloudWait[i];
        wait = RandomBelow(8001) - 6000;
        if (wait < 0) {
            cloud->at = static_cast<float>(-wait / 6000.0);
            cloud->rate = 0.2f;
            wait = 0;
        } else cloud->rate = 0;
        String_Free(&name);
    }
    challenge->state = kIsSilent;
    challenge->stateTime = RandomBelow(801) + 700;
    String_Free(&part);
}
REPLACE_VOID(0x430C50, 4, TreeOfWisdom_Construct, s0)

namespace {
constexpr int kBoughtMushrooms = 18, kBoughtWheelbarrow = 19, kBoughtAquarium = 25, kBoughtTree = 27;
constexpr int kAmongMushrooms = 1, kTree = -2;
constexpr Scene kSceneMushrooms{6}, kSceneGreenhouse{7}, kSceneAquarium{8};  // by the pictures loaded for them; Scene names them otherwise

void LoadPictures(const char* group) {
    NamedText name(group);
    Pictures_LoadGroup(g_newRecordsApp->resources, &name);
}
// Greenhouse, mushrooms, aquarium, tree and again: the next one the player has.
int NextOf(const Player& player, int shown) {
    if (shown == kInGreenhouse && player.bought[kBoughtMushrooms] != 0) return kAmongMushrooms;
    if (IsOneOf(shown, kInGreenhouse, kAmongMushrooms) && player.bought[kBoughtAquarium] != 0) return kInAquarium;
    if (IsOneOf(shown, kInGreenhouse, kAmongMushrooms, kInAquarium) && player.bought[kBoughtTree] != 0) return kTree;
    return IsOneOf(shown, kAmongMushrooms, kInAquarium) ? kInGreenhouse : shown;
}
}  // namespace

void ZenGarden_NextGarden(Garden* garden) {
    constexpr int kAdviceWheelbarrow = 0x41, kUntilClicked = 9;
    ZenGarden_LeaveGarden(garden);
    EndMessage(garden->board);
    PlantPool_Clear(&garden->board->plants);
    CoinPool_Clear(&garden->board->coins);
    Effects_FreeAll(garden->app->effects);
    const int next = NextOf(*garden->app->player, garden->shown);
    if (next == kTree) {
        App_RemoveBoard(garden->app);
        App_StartMode(garden->app, Mode::Tree, false);
        return;
    }
    if (next != garden->shown) {
        garden->shown = next;
        garden->board->scene = next == kAmongMushrooms ? kSceneMushrooms : next == kInAquarium ? kSceneAquarium : kSceneGreenhouse;
    }
    switch (garden->board->scene) {
        case kSceneMushrooms: LoadPictures(names::picturesMushrooms); break;
        case kSceneGreenhouse: LoadPictures(names::picturesGreenhouse); LoadPictures(names::picturesOfGardens); break;
        case kSceneAquarium: LoadPictures(names::picturesAquarium); LoadPictures(names::picturesOfGardens); break;
        default: break;
    }
    if (IsOneOf(garden->board->scene, kSceneMushrooms, kSceneAquarium) && garden->app->player->bought[kBoughtWheelbarrow] == 0)
        ShowAdviceOnce(garden->board, kAdviceWheelbarrow, names::gardenNeedsWheelbarrow, kUntilClicked);
    ZenGarden_Start(garden);
}
REPLACE_VOID(0x52F790, 4, ZenGarden_NextGarden, s0)
}  // namespace pvzre
