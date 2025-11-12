// ...existing code...
#pragma once

#ifdef _WIN32
#include <conio.h>  // Windows
#else
// Linux / POSIX 實作 (non-blocking, non-canonical)
#include <termios.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/select.h>
#include <cstdio>
#endif

class InputManager {
public:
    // 是否有按鍵被按下（非阻塞）
    static bool keyPressed() {
#ifdef _WIN32
        return _kbhit();
#else
        // 暫時切換為 non-canonical、non-echo，且 non-blocking read
        struct termios oldt, newt;
        if (tcgetattr(STDIN_FILENO, &oldt) == -1) return false;
        newt = oldt;
        newt.c_lflag &= ~(ICANON | ECHO);
        newt.c_cc[VMIN] = 0;
        newt.c_cc[VTIME] = 0;
        if (tcsetattr(STDIN_FILENO, TCSANOW, &newt) == -1) return false;

        int oldf = fcntl(STDIN_FILENO, F_GETFL, 0);
        fcntl(STDIN_FILENO, F_SETFL, oldf | O_NONBLOCK);

        int c = getchar();
        if (c != EOF) {
            ungetc(c, stdin); // 推回輸入緩衝，讓後續 getKey() 可取到
            fcntl(STDIN_FILENO, F_SETFL, oldf);
            tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
            return true;
        }

        fcntl(STDIN_FILENO, F_SETFL, oldf);
        tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
        return false;
#endif
    }

    // 取得按鍵（非阻塞），無按鍵時回傳 '\0'
    static char getKey() {
#ifdef _WIN32
        if (_kbhit()) return static_cast<char>(_getch());
        return '\0';
#else
        struct termios oldt, newt;
        if (tcgetattr(STDIN_FILENO, &oldt) == -1) return '\0';
        newt = oldt;
        newt.c_lflag &= ~(ICANON | ECHO);
        newt.c_cc[VMIN] = 0;   // non-blocking
        newt.c_cc[VTIME] = 0;
        if (tcsetattr(STDIN_FILENO, TCSANOW, &newt) == -1) return '\0';

        int oldf = fcntl(STDIN_FILENO, F_GETFL, 0);
        fcntl(STDIN_FILENO, F_SETFL, oldf | O_NONBLOCK);

        char c = '\0';
        ssize_t n = read(STDIN_FILENO, &c, 1);
        if (n <= 0) c = '\0';

        fcntl(STDIN_FILENO, F_SETFL, oldf);
        tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
        return c;
#endif
    }
};