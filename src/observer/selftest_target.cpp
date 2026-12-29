// A program of our own to check the observer without the game: calls one function 1000 times,
// while another thread calls a second one all the time, also while the observer is being loaded.
#include <windows.h>
#include <cstdio>
__declspec(noinline) int __cdecl Work(int x) { volatile int y = x * 3; return y + 1; }
__declspec(noinline) int __cdecl Busy(int x) { volatile int y = x ^ 0x55; return y - 2; }
static volatile long g_stop, g_wrong;
static DWORD WINAPI Loop(void*) {
    for (int i = 0; !g_stop; ++i) if (Busy(i) != (i ^ 0x55) - 2) ++g_wrong;
    return 0;
}
int main() {
    printf("%p %p\n", reinterpret_cast<void*>(&Work), reinterpret_cast<void*>(&Busy)); fflush(stdout);
    HANDLE t = CreateThread(nullptr, 0, Loop, nullptr, 0, nullptr);
    getchar();
    int sum = 0;
    for (int i = 0; i < 1000; ++i) sum += Work(i);
    g_stop = 1; WaitForSingleObject(t, INFINITE);
    printf("%d %ld\n", sum, g_wrong); fflush(stdout);
    Sleep(3500);
}
