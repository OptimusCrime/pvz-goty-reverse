// The records of the errors that the library throws.
#include "framework/library.h"
#include "game_vector.h"

namespace pvzre::containers {
ExceptionRecord* NoMemory_Construct(ExceptionRecord* error, const char* text) { Library_ErrorConstructWithWords(error, &text); error->table = kBadAllocTable; return error; }
REPLACE(0x405AF0, 4, NoMemory_Construct, ecx, s0)
ExceptionRecord* NoMemory_Copy(ExceptionRecord* error, const ExceptionRecord* other) { Library_ErrorCopy(error, other); error->table = kBadAllocTable; return error; }
REPLACE(0x405B50, 4, NoMemory_Copy, ecx, s0)
void NoMemory_Destruct(ExceptionRecord* error) { error->table = kBadAllocTable; Library_ErrorDestruct(error); }
REPLACE_VOID(0x405B10, 0, NoMemory_Destruct, ecx)
ExceptionRecord* NoMemory_Delete(ExceptionRecord* error, int flags) {
    error->table = kBadAllocTable;
    Library_ErrorDestruct(error);
    if (flags & kFreeBlock) Library_Delete(error);
    return error;
}
REPLACE(0x405B20, 4, NoMemory_Delete, ecx, s0)
LogicError* LogicError_Construct(LogicError* error, const String* message) { return ConstructError(error, *message, kLogicErrorTable); }
REPLACE(0x40AF10, 4, LogicError_Construct, ecx, s0)
LogicError* LogicError_Copy(LogicError* error, const LogicError* other) { return CopyError(error, *other, kLogicErrorTable); }
REPLACE(0x40AE70, 4, LogicError_Copy, ecx, s0)
void LogicError_Destruct(LogicError* error) { DestructError(error); }
REPLACE_VOID(0x40AE30, 0, LogicError_Destruct, ecx)
LogicError* LogicError_Delete(LogicError* error, int flags) {
    DestructError(error);
    if (flags & kFreeBlock) Library_Delete(error);
    return error;
}
REPLACE(0x40AF70, 4, LogicError_Delete, ecx, s0)
const char* LogicError_What(const LogicError* error) { return error->message.Letters(); }
REPLACE(0x40AFC0, 0, LogicError_What, ecx)
LogicError* LengthError_Construct(LogicError* error, const String* message) { return ConstructError(error, *message, kLengthErrorTable); }
REPLACE(0x40AFD0, 4, LengthError_Construct, ecx, s0)
LogicError* RangeError_Construct(LogicError* error, const String* message) { return ConstructError(error, *message, kOutOfRangeTable); }
REPLACE(0x447AC0, 4, RangeError_Construct, ecx, s0)
void Vector_ThrowTooLong() { ThrowTooLong(kVectorTooLong); }
REPLACE_VOID(0x40AB30, 0, Vector_ThrowTooLong, eax)
void Vector_ThrowTooLongAgain() { ThrowTooLong(kVectorTooLong); }
REPLACE_VOID(0x5C2990, 0, Vector_ThrowTooLongAgain, eax)
}  // namespace pvzre::containers
