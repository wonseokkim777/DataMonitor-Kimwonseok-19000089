#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include <conio.h>
#include "DataStore.h"
#include "ConsoleUI.h"

int main() {
    DataStore ds;
    ConsoleUI ui;

    ui.render(ds);

    while (true) {
        // 2초 동안 100ms 단위로 키 입력 확인
        for (int i = 0; i < 20; ++i) {
            if (_kbhit()) {
                int ch = _getch();
                if (ch == 'q' || ch == 'Q') {
                    // 커서를 화면 끝으로 이동 후 종료
                    CONSOLE_SCREEN_BUFFER_INFO csbi;
                    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
                    GetConsoleScreenBufferInfo(h, &csbi);
                    COORD pos{ 0, (SHORT)(csbi.srWindow.Bottom) };
                    SetConsoleCursorPosition(h, pos);
                    SetConsoleTextAttribute(h, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
                    printf("\n  모니터링 종료.\n");
                    return 0;
                }
            }
            Sleep(100);
        }
        ds.tick();
        ui.render(ds);
    }
}
