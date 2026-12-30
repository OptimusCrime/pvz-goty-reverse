#pragma once
// Hooks of recording and playing back. Some sit on functions that are ours by now, and two attachments to one place in one go do not add up: one is lost in silence.
// So a hook goes through here: where the function is ours, the hook takes its place at the front and calls ours behind it.
namespace pvzre {
void Hook(void** original, void* hook);  // *original: where the function is; afterwards what the hook calls to go on
}
