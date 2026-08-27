#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <stdio.h>
#include <windows.h>

// 游戏常量
#define BLOCK_SIZE 32
#define GAME_W 10
#define GAME_H 20
#define WIN_W 480
#define WIN_H 640

// 7种方块形状
int shapes[7][4][2] = {
    {{0, 0}, {1, 0}, {2, 0}, {3, 0}}, // I
    {{0, 0}, {0, 1}, {1, 0}, {1, 1}}, // O
    {{1, 0}, {0, 1}, {1, 1}, {2, 1}}, // T
    {{0, 0}, {0, 1}, {1, 1}, {2, 1}}, // L
    {{2, 0}, {0, 1}, {1, 1}, {2, 1}}, // J
    {{1, 0}, {2, 0}, {0, 1}, {1, 1}}, // S
    {{0, 0}, {1, 0}, {1, 1}, {2, 1}}  // Z
};
// 方块颜色
SDL_Color blockColors[7] = {
    {0, 200, 255, 255},
    {255, 220, 0, 255},
    {180, 0, 255, 255},
    {255, 140, 0, 255},
    {0, 0, 255, 255},
    {0, 255, 0, 255},
    {255, 0, 0, 255}};

// 全局游戏数据
int map[GAME_H][GAME_W]; // 游戏地图
int curX, curY;          // 当前方块坐标
int curShape;            // 当前方块类型
int nextShape;
int score = 0;
Uint64 dropTimer;

// 工具函数：判断方块是否碰撞
bool IsCollision(int x, int y, int shape)
{
    for (int i = 0; i < 4; i++)
    {
        int nx = x + shapes[shape][i][0];
        int ny = y + shapes[shape][i][1];
        if (nx < 0 || nx >= GAME_W || ny >= GAME_H)
            return true;
        if (ny >= 0 && map[ny][nx] != 0)
            return true;
    }
    return false;
}

// 生成新方块
void SpawnBlock()
{
    curX = GAME_W / 2 - 2;
    curY = 0;
    curShape = nextShape;
    nextShape = SDL_rand(7);
    if (IsCollision(curX, curY, curShape))
    {
        printf("游戏结束！得分：%d\n", score);
        SDL_Delay(3000);
        SDL_Quit();
        exit(0);
    }
    // for (int i = 0; i < 4; i++)
    // {
    //     int x = curX + shapes[curShape][i][0];
    //     int y = curY + shapes[curShape][i][1];
    //     if (y >= 0)
    //         map[y][x] = curShape + 1;
    // }
}

// 旋转方块
void RotateBlock()
{
    int temp[4][2];
    // 复制原坐标
    for (int i = 0; i < 4; i++)
    {
        temp[i][0] = shapes[curShape][i][0];
        temp[i][1] = shapes[curShape][i][1];
    }
    // 旋转矩阵
    for (int i = 0; i < 4; i++)
    {
        int x = temp[i][0];
        int y = temp[i][1];
        temp[i][0] = -y;
        temp[i][1] = x;
    }
    // 临时替换检测碰撞
    int bak[4][2];
    for (int i = 0; i < 4; i++)
    {
        bak[i][0] = shapes[curShape][i][0];
        bak[i][1] = shapes[curShape][i][1];
        shapes[curShape][i][0] = temp[i][0];
        shapes[curShape][i][1] = temp[i][1];
    }
    if (IsCollision(curX, curY, curShape))
    {
        // 碰撞恢复
        for (int i = 0; i < 4; i++)
        {
            shapes[curShape][i][0] = bak[i][0];
            shapes[curShape][i][1] = bak[i][1];
        }
    }
}

// 锁定方块到地图
void LockBlock()
{
    for (int i = 0; i < 4; i++)
    {
        int x = curX + shapes[curShape][i][0];
        int y = curY + shapes[curShape][i][1];
        if (y >= 0)
            map[y][x] = curShape + 1;
    }
    // 消行检测
    int clearLines = 0;
    for (int y = GAME_H - 1; y >= 0; y--)
    {
        bool full = true;
        for (int x = 0; x < GAME_W; x++)
        {
            if (map[y][x] == 0)
                full = false;
        }
        if (full)
        {
            clearLines++;
            // 整行下落
            for (int yy = y; yy > 0; yy--)
            {
                for (int x = 0; x < GAME_W; x++)
                    map[yy][x] = map[yy - 1][x];
            }
            for (int x = 0; x < GAME_W; x++)
                map[0][x] = 0;
            y++;
        }
    }
    score += clearLines * 100;
    SpawnBlock();
}

int main(int argc, char *argv[])
{
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        printf("SDL初始化失败：%s\n", SDL_GetError());
        printf("按回车退出");
        getchar();
        return 1;
    }
    if (!TTF_Init())
    {
        printf("TTF字体库初始化失败：%s\n", SDL_GetError());
        SDL_Quit();
        printf("按回车退出");
        getchar();
        return 1;
    }

    SDL_Window *win = SDL_CreateWindow("俄罗斯方块", WIN_W, WIN_H, 0);
    SDL_Renderer *ren = SDL_CreateRenderer(win, NULL);

    TTF_Font *font = TTF_OpenFont("font/simhei.ttf", 32);
    if (!font)
    {
        printf("字体加载失败：%s\n", SDL_GetError());
        TTF_Quit();
        SDL_DestroyRenderer(ren);
        SDL_DestroyWindow(win);
        SDL_Quit();
        printf("按回车退出");
        getchar();
        return 1;
    }

    // 初始化地图
    SDL_zero(map);
    nextShape = SDL_rand(7);
    SpawnBlock();
    dropTimer = SDL_GetTicks();

    int running = 1;
    SDL_Event e;
    while (running)
    {
        while (SDL_PollEvent(&e))
        {
            if (e.type == SDL_EVENT_QUIT)
                running = 0;
            if (e.type == SDL_EVENT_KEY_DOWN)
            {
                switch (e.key.key)
                {
                case SDLK_LEFT:
                    if (!IsCollision(curX - 1, curY, curShape))
                        curX--;
                    break;
                case SDLK_RIGHT:
                    if (!IsCollision(curX + 1, curY, curShape))
                        curX++;
                    break;
                case SDLK_DOWN:
                    if (!IsCollision(curX, curY + 1, curShape))
                        curY++;
                    else
                        LockBlock();
                    break;
                case SDLK_UP:
                    RotateBlock();
                    break;
                case SDLK_SPACE:
                    while (!IsCollision(curX, curY + 1, curShape))
                        curY++;
                    LockBlock();
                    break;
                }
            }
        }
        // 自动下落
        Uint64 now = SDL_GetTicks();
        if (now - dropTimer > 600)
        {
            if (!IsCollision(curX, curY + 1, curShape))
                curY++;
            else
                LockBlock();
            dropTimer = now;
        }

        // 清屏灰色
        SDL_SetRenderDrawColor(ren, 40, 40, 40, 255);
        SDL_RenderClear(ren);

        // 绘制地图格子
        for (int y = 0; y < GAME_H; y++)
        {
            for (int x = 0; x < GAME_W; x++)
            {
                int idx = map[y][x];
                SDL_FRect rect = {
                    (float)(x * BLOCK_SIZE),
                    (float)(y * BLOCK_SIZE),
                    BLOCK_SIZE - 1, BLOCK_SIZE - 1};
                if (idx > 0)
                    SDL_SetRenderDrawColor(ren, blockColors[idx - 1].r, blockColors[idx - 1].g, blockColors[idx - 1].b, 255);
                else
                    SDL_SetRenderDrawColor(ren, 80, 80, 80, 255);
                SDL_RenderFillRect(ren, &rect);
            }
        }
        curShape = 1;
        // 绘制当前下落方块
        SDL_SetRenderDrawColor(ren, blockColors[curShape].r, blockColors[curShape].g, blockColors[curShape].b, 255);
        for (int i = 0; i < 4; i++)
        {
            int x = 11 + shapes[nextShape][i][0];
            int y = 2 + shapes[nextShape][i][1];
            SDL_FRect rect = {
                (float)(x * BLOCK_SIZE),
                (float)((y)*BLOCK_SIZE),
                BLOCK_SIZE - 1, BLOCK_SIZE - 1};
            SDL_RenderFillRect(ren, &rect);
        }

        // 绘制分数文字
        char buf[64];
        SDL_snprintf(buf, sizeof(buf), "得分：%d", score);
        size_t len = SDL_strlen(buf);
        SDL_Surface *textSurf = TTF_RenderText_Solid(font, buf, len, (SDL_Color){255, 255, 255, 255});
        SDL_Texture *tex = SDL_CreateTextureFromSurface(ren, textSurf);
        SDL_FRect textRect = {(float)(11 * BLOCK_SIZE), (float)((4) * BLOCK_SIZE), (float)textSurf->w, (float)textSurf->h};
        SDL_RenderTexture(ren, tex, NULL, &textRect);
        SDL_DestroyTexture(tex);
        SDL_DestroySurface(textSurf);

        SDL_RenderPresent(ren);
    }

    TTF_CloseFont(font);
    TTF_Quit();
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();

    // 程序结束阻塞，防止一闪而过

    printf("程序正常结束，按回车键关闭窗口\n");
    getchar();
    return 0;
}