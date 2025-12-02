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
#include "Character.h"

class InputManager {
public:
    // Initialize terminal for non-canonical, non-echo, non-blocking input.
    // Call once before using getKey/keyPressed in an interactive session.
    static bool init();
    // Restore terminal state (call when done).
    static void restore();
    // 是否有按鍵被按下（非阻塞）
    static bool keyPressed();

    // 取得按鍵（非阻塞），無按鍵時回傳 '\0'
    static char getKey();

    static int classifyKey(char key);
};

