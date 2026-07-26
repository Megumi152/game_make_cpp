#include <graphics.h>
#include <conio.h>
#include <vector>
#include <windows.h>
#include <mmsystem.h>
#include <ctime>
#pragma comment(lib, "winmm.lib")
using namespace std;

const int BLOCK_SIZE = 20;
const int WIN_W = 800;
const int WIN_H = 600;
const int WIDTH_CNT = WIN_W / BLOCK_SIZE;
const int HEIGHT_CNT = WIN_H / BLOCK_SIZE;

// 全局按键状态
bool keyW = false, keyA = false, keyS = false, keyD = false;
bool keyR = false, keyESC = false;

// 全局BGM状态
bool bgmPlaying = false;

struct Pos
{
    int x, y;
    Pos(int px = 0, int py = 0) : x(px), y(py) {}
    bool operator==(const Pos& p) const
    {
        return x == p.x && y == p.y;
    }
};

class Food
{
public:
    enum FoodType { NORMAL, FAST, SLOW };
    FoodType type;
    Pos pos;

    Food()
    {
        pos = Pos(15, 15);
        type = NORMAL;
    }

    void randomSpawn(const vector<Pos>& snakeBody, const vector<Pos>& obsPos)
    {
        if (snakeBody.empty()) return;

        int maxAttempts = 1000;
        while (maxAttempts-- > 0)
        {
            pos.x = rand() % WIDTH_CNT;
            pos.y = rand() % HEIGHT_CNT;
            bool bad = false;
            for (auto& s : snakeBody)
                if (s == pos) { bad = true; break; }
            if (!bad) {
                for (auto& o : obsPos)
                    if (o == pos) { bad = true; break; }
            }
            if (!bad) break;
        }

        int r = rand() % 10;
        if (r < 6) type = NORMAL;
        else if (r < 8) type = FAST;
        else type = SLOW;
    }

    void draw()
    {
        COLORREF fill;
        switch (type)
        {
        case NORMAL: fill = YELLOW; break;
        case FAST: fill = RGB(255, 60, 60); break;
        case SLOW: fill = RGB(60, 160, 255); break;
        default: fill = WHITE;
        }
        setfillcolor(fill);
        fillroundrect(pos.x * BLOCK_SIZE, pos.y * BLOCK_SIZE,
            (pos.x + 1) * BLOCK_SIZE, (pos.y + 1) * BLOCK_SIZE, 6, 6);
    }
};

class Obstacle
{
public:
    vector<Pos> blocks;

    void initObstacle(const vector<Pos>& snakeBody, const Pos& foodPos)
    {
        blocks.clear();
        int cnt = 12;
        int maxAttempts = 2000;

        while (cnt > 0 && maxAttempts-- > 0)
        {
            Pos p(rand() % WIDTH_CNT, rand() % HEIGHT_CNT);
            bool conflict = false;

            for (auto& s : snakeBody)
                if (s == p) { conflict = true; break; }

            if (!conflict && p == foodPos) conflict = true;

            if (!conflict) {
                for (auto& ob : blocks)
                    if (ob == p) { conflict = true; break; }
            }

            if (!conflict)
            {
                blocks.push_back(p);
                cnt--;
            }
        }
    }

    void draw()
    {
        for (auto& p : blocks)
        {
            setfillcolor(RGB(60, 60, 60));
            fillroundrect(p.x * BLOCK_SIZE, p.y * BLOCK_SIZE,
                (p.x + 1) * BLOCK_SIZE, (p.y + 1) * BLOCK_SIZE, 4, 4);
        }
    }

    bool hit(const Pos& head)
    {
        for (auto& p : blocks)
            if (p == head) return true;
        return false;
    }
};

class Snake
{
public:
    vector<Pos> body;
    enum Dir { UP, DOWN, LEFT, RIGHT } dir;
    bool gameOver;
    int score;

    Snake()
    {
        reset();
    }

    void reset()
    {
        body.clear();
        body.emplace_back(15, 15);
        body.emplace_back(14, 15);
        body.emplace_back(13, 15);
        dir = RIGHT;
        gameOver = false;
        score = 0;
    }

    void changeDir(char key)
    {
        if ((key == 'w' || key == 'W') && dir != DOWN) dir = UP;
        else if ((key == 's' || key == 'S') && dir != UP) dir = DOWN;
        else if ((key == 'a' || key == 'A') && dir != RIGHT) dir = LEFT;
        else if ((key == 'd' || key == 'D') && dir != LEFT) dir = RIGHT;
    }

    bool move(Food& food, Obstacle& obs)
    {
        if (body.empty()) return false;

        Pos head = body[0];
        Pos newHead = head;
        switch (dir)
        {
        case UP: newHead.y--; break;
        case DOWN: newHead.y++; break;
        case LEFT: newHead.x--; break;
        case RIGHT: newHead.x++; break;
        }

        if (newHead.x < 0 || newHead.x >= WIDTH_CNT || newHead.y < 0 || newHead.y >= HEIGHT_CNT)
        {
            gameOver = true;
            return false;
        }

        for (int i = 0; i < (int)body.size() - 1; i++)
        {
            if (body[i] == newHead)
            {
                gameOver = true;
                return false;
            }
        }

        if (obs.hit(newHead))
        {
            gameOver = true;
            return false;
        }

        body.insert(body.begin(), newHead);
        bool eat = false;
        if (newHead == food.pos)
        {
            eat = true;
            if (food.type == Food::NORMAL) score += 10;
            else if (food.type == Food::FAST) score += 20;
            else if (food.type == Food::SLOW) score += 15;
            food.randomSpawn(body, obs.blocks);
        }
        else
        {
            body.pop_back();
        }
        return eat;
    }

    void draw()
    {
        for (int i = 0; i < body.size(); i++)
        {
            setfillcolor(i == 0 ? LIGHTGREEN : RGB(0, 150, 0));
            fillroundrect(body[i].x * BLOCK_SIZE, body[i].y * BLOCK_SIZE,
                (body[i].x + 1) * BLOCK_SIZE, (body[i].y + 1) * BLOCK_SIZE, 3, 3);
        }
    }
};

int calcSleep(int score, int slow)
{
    int t = 130 - score / 4;
    if (slow > 0) t += 45;
    if (t < 40) t = 40;
    if (t > 200) t = 200;
    return t;
}

// ============ 音频管理函数（使用PlaySound）============

// 播放背景音乐
void PlayBGM()
{
    // 使用PlaySound循环播放
    PlaySoundA("sound\\bgm.wav", NULL, SND_FILENAME | SND_ASYNC | SND_LOOP);
    bgmPlaying = true;
}

// 播放吃到食物音效
void PlayEatSound()
{
    // 播放吃豆音效（会短暂中断BGM）
    PlaySoundA("sound\\eat.wav", NULL, SND_FILENAME | SND_ASYNC);
    // 延迟一点点让音效播放
    Sleep(50);
    // 立即恢复BGM循环
    PlaySoundA("sound\\bgm.wav", NULL, SND_FILENAME | SND_ASYNC | SND_LOOP);
}

// 播放游戏结束音效
void PlayGameOverSound()
{
    // 停止BGM
    PlaySoundA(NULL, NULL, 0);
    // 播放结束音效
    PlaySoundA("sound\\gameover.wav", NULL, SND_FILENAME | SND_ASYNC);
    bgmPlaying = false;
}

// 处理键盘消息
void HandleKeyMessage()
{
    keyW = (GetAsyncKeyState('W') & 0x8000) != 0;
    keyA = (GetAsyncKeyState('A') & 0x8000) != 0;
    keyS = (GetAsyncKeyState('S') & 0x8000) != 0;
    keyD = (GetAsyncKeyState('D') & 0x8000) != 0;
    keyR = (GetAsyncKeyState('R') & 0x8000) != 0;
    keyESC = (GetAsyncKeyState(VK_ESCAPE) & 0x8000) != 0;
}

int main()
{
    srand((unsigned)time(NULL));
    initgraph(WIN_W, WIN_H);
    BeginBatchDraw();
    setbkcolor(BLACK);
    cleardevice();

    Snake snake;
    Food food;
    Obstacle obs;

    obs.initObstacle(snake.body, food.pos);
    food.randomSpawn(snake.body, obs.blocks);
    int slowBuf = 0;

    // 播放背景音乐
    PlayBGM();

    while (true)
    {
        while (!snake.gameOver)
        {
            int sleepTime = calcSleep(snake.score, slowBuf);
            Sleep(sleepTime);
            if (slowBuf > 0) slowBuf--;

            cleardevice();

            // 处理键盘输入
            HandleKeyMessage();

            // 应用按键
            if (keyW) snake.changeDir('w');
            else if (keyS) snake.changeDir('s');
            else if (keyA) snake.changeDir('a');
            else if (keyD) snake.changeDir('d');

            bool isEat = snake.move(food, obs);
            if (isEat)
            {
                PlayEatSound();  // 播放吃豆音效并立即恢复BGM
                if (food.type == Food::SLOW)
                    slowBuf = 7;
            }

            obs.draw();
            food.draw();
            snake.draw();

            settextcolor(WHITE);
            settextstyle(20, 0, _T("宋体"));
            TCHAR s[32];
            _stprintf_s(s, _T("得分：%d"), snake.score);
            outtextxy(10, 10, s);

            settextcolor(RGB(100, 100, 100));
            settextstyle(16, 0, _T("宋体"));
            outtextxy(10, 40, _T("WASD控制方向"));

            FlushBatchDraw();
        }

        // 游戏结束
        PlayGameOverSound();
        cleardevice();

        setfillcolor(RGB(20, 20, 20));
        fillrectangle(150, 120, WIN_W - 150, WIN_H - 120);
        setlinecolor(RED);
        rectangle(150, 120, WIN_W - 150, WIN_H - 120);

        settextcolor(RED);
        settextstyle(56, 0, _T("宋体"));
        outtextxy(WIN_W / 2 - 160, WIN_H / 2 - 100, _T("游戏结束！"));

        settextcolor(WHITE);
        settextstyle(32, 0, _T("宋体"));
        TCHAR finalTxt[64];
        _stprintf_s(finalTxt, _T("最终得分：%d"), snake.score);
        outtextxy(WIN_W / 2 - 120, WIN_H / 2 - 30, finalTxt);

        settextcolor(LIGHTGRAY);
        settextstyle(26, 0, _T("宋体"));
        outtextxy(WIN_W / 2 - 200, WIN_H / 2 + 40, _T("R重新开始 | ESC退出"));
        FlushBatchDraw();

        bool wait = true;
        while (wait)
        {
            Sleep(30);
            HandleKeyMessage();

            if (keyR)
            {
                snake.reset();
                slowBuf = 0;
                obs.initObstacle(snake.body, food.pos);
                food.randomSpawn(snake.body, obs.blocks);

                PlayBGM();

                wait = false;
                break;
            }
            if (keyESC)
            {
                PlaySoundA(NULL, NULL, 0);
                EndBatchDraw();
                closegraph();
                return 0;
            }
        }
    }

    EndBatchDraw();
    closegraph();
    return 0;
}