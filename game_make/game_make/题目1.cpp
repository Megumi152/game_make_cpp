#include <graphics.h>
#include <conio.h>  // 需要包含这个头文件

int main()
{
    const int SIZE = 15;
    const int CELL = 40;
    const int MARGIN = 30;

    int boardSize = CELL * (SIZE - 1);
    int width = boardSize + 2 * MARGIN;
    int height = boardSize + 2 * MARGIN;

    initgraph(width, height);

    setbkcolor(RGB(240, 217, 181));
    cleardevice();

    setlinecolor(BLACK);
    setlinestyle(PS_SOLID, 2);

    for (int i = 0; i < SIZE; i++) {
        line(MARGIN, MARGIN + i * CELL,
            MARGIN + boardSize, MARGIN + i * CELL);
        line(MARGIN + i * CELL, MARGIN,
            MARGIN + i * CELL, MARGIN + boardSize);
    }

    setfillcolor(BLACK);
    int stars[5][2] = {
        {7, 7}, {3, 3}, {3, 11}, {11, 3}, {11, 11}
    };
    for (int i = 0; i < 5; i++) {
        int x = MARGIN + stars[i][1] * CELL;
        int y = MARGIN + stars[i][0] * CELL;
        solidcircle(x, y, 5);
    }

    setlinestyle(PS_SOLID, 3);
    rectangle(MARGIN - 2, MARGIN - 2,
        MARGIN + boardSize + 2, MARGIN + boardSize + 2);

    // 方法1：使用 _getch() 并忽略返回值
    (void)_getch();  // 显式忽略返回值，消除警告

    closegraph();
    return 0;
}