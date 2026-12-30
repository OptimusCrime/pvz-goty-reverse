// What is on the screen as a file, numbered on from those already there (re/framework_app.md).
#include "framework/app/program_shared.h"
#include "framework/graphics/blit_surface.h"
#include "framework/misc/resource_files.h"

namespace pvzre {
using namespace misc;
using namespace windows;
Text* AppData_GetFolder(Text* result);
void File_MakeFolders(const Text* path);
SurfacePicture* DDImage_Construct(SurfacePicture* picture, ScreenInterface* screen);
void DDImage_Destruct(SurfacePicture* picture);
void DDImage_SetSurface(SurfacePicture* picture, void* surface);
void DDImage_DeleteSurface(SurfacePicture* picture);
std::uint32_t* DDImage_GetBits(SurfacePicture* picture);
void ImageLib_DestructImage(FilePicture* picture);
namespace {
ORIGINAL(0x607010, Text*, Text_FormatNumber, (Text* result, const char* pattern, int number), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6A0B5D, int, Library_Scan, (const char* text, const char* pattern, int* number), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x636360, bool, ImageLib_WritePng, (const Text* path, const FilePicture* picture, int dotsPerInch), STACK(2) STACK(1) STACK(0))
constexpr const char* kNumbered = "%d.png";

struct LocalSurfacePicture : SurfacePicture {
    explicit LocalSurfacePicture(DrawDevice* device) { DDImage_Construct(this, reinterpret_cast<ScreenInterface*>(device)); }
    LocalSurfacePicture(const LocalSurfacePicture&) = delete; LocalSurfacePicture& operator=(const LocalSurfacePicture&) = delete;
    ~LocalSurfacePicture() { DDImage_Destruct(this); }
};
struct LocalFilePicture : FilePicture {
    LocalFilePicture() { ImageLib_ConstructImage(this); }
    LocalFilePicture(const LocalFilePicture&) = delete; LocalFilePicture& operator=(const LocalFilePicture&) = delete;
    ~LocalFilePicture() { ImageLib_DestructImage(this); }
};

int LargestNumber(const Text& folder, const Text& start) {
    int largest = 0;
    FoundFile found;
    Handle search;
    {
        LocalText pattern([&folder](Text* t) { String_Concat(t, &folder, "*.png"); });
        search = Call<Handle>(kFindFirst, Letters(pattern), &found);
    }
    if (search == kNoFile) return largest;
    do {
        int number = 0;
        LocalText pattern([&start](Text* t) { String_Concat(t, &start, kNumbered); });
        if (Library_Scan(found.name, Letters(pattern), &number) == 1 && number > largest) largest = number;
    } while (Call<int>(kFindNext, search, &found));
    Call<int>(kFindClose, search);
    return largest;
}
}  // namespace

void SexyAppBase_TakeScreenshot(Program* program) {
    if (!program->device || !program->device->shown) return;
    LocalText folder([](Text* t) {
        LocalText start([](Text* s) { AppData_GetFolder(s); });
        String_Concat(t, &start, "_screenshots");
    });
    File_MakeFolders(&folder);
    String_AppendC(&folder, "/");
    LocalText start("image");
    const int number = LargestNumber(folder, start) + 1;
    LocalText path([&](Text* t) {
        LocalText ending([number](Text* e) { Text_FormatNumber(e, kNumbered, number); }), withStart([&](Text* w) { String_ConcatText(w, &folder, &start); });
        String_ConcatText(t, &withStart, &ending);
    });
    void* const shown = program->device->shown;
    program->device->shown = nullptr;  // the device has none while the picture holds it
    LocalSurfacePicture picture(program->device);
    DDImage_SetSurface(&picture, shown);
    DDImage_GetBits(&picture);
    DDImage_DeleteSurface(&picture);
    program->device->shown = shown;
    if (!picture.bits) return;
    LocalFilePicture file;
    file.bits = picture.bits;
    file.width = picture.width;
    file.height = picture.height;
    ImageLib_WritePng(&path, &file, 0);
    file.bits = nullptr;  // they belong to the other picture
    SexyAppBase_ForgetLateTime(program, false);
}
REPLACE_VOID(0x5CEAF0, 0, SexyAppBase_TakeScreenshot, ecx)
}  // namespace pvzre
