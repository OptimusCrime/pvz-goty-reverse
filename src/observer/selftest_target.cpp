// A program of our own to check the observer without the game: calls one function 1000 times.
#include <windows.h>
#include <cstdio>
__declspec(noinline) int __cdecl Work(int x) { volatile int y = x * 3; return y + 1; }
int main() {
    printf("%p\n", reinterpret_cast<void*>(&Work)); fflush(stdout);
    getchar();
    int sum = 0;
    for (int i = 0; i < 1000; ++i) sum += Work(i);
    printf("%d\n", sum); fflush(stdout);
    Sleep(3500);
}
