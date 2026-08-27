#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <stdio.h>
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <vector>
#include "Door.cpp"
#include "Button.cpp"
using namespace std;
class Door;
const int bit_r1 = 20;
const int bit_R = 40;
const int bit_r = 12;
const int dorR = 5;
const int rightSide = 200;
const int rightSize = 10;




// 用SDL_Renderer绘制实心圆
void RenderFillCircle(SDL_Renderer *ren, float cx, float cy, float r, Uint8 r_col, Uint8 g_col, Uint8 b_col, Uint8 a_col)
{
    SDL_SetRenderDrawColor(ren, r_col, g_col, b_col, a_col);
    for (float dy = -r; dy <= r; dy += 1.0f)
    {
        float dx = sqrtf(r * r - dy * dy);
        SDL_RenderLine(ren, cx - dx, cy + dy, cx + dx, cy + dy);
    }
}
// SDL3 绘制粗直线，两点(x1,y1)到(x2,y2)，width为线条粗细
// SDL3 兼容版粗线，无 SDL_RenderFillPolygon
void DrawThickLine(SDL_Renderer *ren, float x1, float y1, float x2, float y2, float thickness, Uint8 r, Uint8 g, Uint8 b, Uint8 a)
{
    SDL_SetRenderDrawColor(ren, r, g, b, a);

    float dx = x2 - x1;
    float dy = y2 - y1;
    float len = sqrtf(dx * dx + dy * dy);
    if (len < 0.0001f)
        return;

    // 法线方向
    float nx = -dy / len;
    float ny = dx / len;

    float half = thickness * 0.5f;
    int step = (int)thickness;

    // 偏移多根细线叠加模拟粗线
    for (int i = 0; i < step; i++)
    {
        float off = half * (-1.0f + 2.0f * (i / (step - 1.0f)));
        SDL_RenderLine(ren,
                       x1 + nx * off, y1 + ny * off,
                       x2 + nx * off, y2 + ny * off);
    }
}

// 在SDL_Surface位图上绘制空心圆
// surf: 目标位图, cx/cy:圆心, r:半径, color:Uint32打包色值
void SurfaceDrawCircle(SDL_Surface *surf, int cx, int cy, int r, Uint32 color)
{
    Uint32 *pixels = (Uint32 *)surf->pixels;
    int rowCount = surf->pitch / 4; // 一行有多少个Uint32像素
    int w = surf->w;
    int h = surf->h;

    int x = 0;
    int y = r;
    int d = 1 - r;

    // 内部画点辅助函数，边界检测
    auto PutPixel = [&](int px, int py)
    {
        if (px >= 0 && px < w && py >= 0 && py < h)
        {
            pixels[py * rowCount + px] = color;
        }
    };

    while (x <= y)
    {
        // 8对称点
        PutPixel(cx + x, cy + y);
        PutPixel(cx - x, cy + y);
        PutPixel(cx + x, cy - y);
        PutPixel(cx - x, cy - y);
        PutPixel(cx + y, cy + x);
        PutPixel(cx - y, cy + x);
        PutPixel(cx + y, cy - x);
        PutPixel(cx - y, cy - x);

        if (d < 0)
            d += 2 * x + 3;
        else
        {
            d += 2 * (x - y) + 5;
            y--;
        }
        x++;
    }
}
// 位图实心圆
void SurfaceFillCircle(SDL_Surface *surf, int cx, int cy, int r, Uint32 color)
{
    Uint32 *pixels = (Uint32 *)surf->pixels;
    int row = surf->pitch / 4;
    int w = surf->w, h = surf->h;
    int x = 0, y = r;
    int d = 1 - r;
    auto DrawLine = [&](int x1, int y1, int x2, int y2)
    {
        if (y1 < 0 || y1 >= h)
            return;
        if (y2 < 0 || y2 >= h)
            return;
        for (int px = x1; px <= x2; px++)
        {
            if (px >= 0 && px < w)
                pixels[y1 * row + px] = color;
        }
    };
    while (x <= y)
    {
        DrawLine(cx - x, cy + y, cx + x, cy + y);
        DrawLine(cx - x, cy - y, cx + x, cy - y);
        DrawLine(cx - y, cy + x, cx + y, cy + x);
        DrawLine(cx - y, cy - x, cx + y, cy - x);
        if (d < 0)
            d += 2 * x + 3;
        else
        {
            d += 2 * (x - y) + 5;
            y--;
        }
        x++;
    }
}
static void PutPixel(SDL_Surface *surf, int x, int y, Uint32 color)
{
    int w = surf->w, h = surf->h;
    if (x < 0 || x >= w || y < 0 || y >= h)
        return;
    Uint32 *pixels = (Uint32 *)surf->pixels;
    int pitch = surf->pitch / 4;
    pixels[y * pitch + x] = color;
}

static void DrawLine(SDL_Surface *surf, int x0, int y0, int x1, int y1, Uint32 color)
{
    int dx = abs(x1 - x0);
    int dy = abs(y1 - y0);
    int sx = x0 < x1 ? 1 : -1;
    int sy = y0 < y1 ? 1 : -1;
    int err = dx - dy;
    int x = x0, y = y0;
    while (true)
    {
        PutPixel(surf, x, y, color);
        if (x == x1 && y == y1)
            break;
        int e2 = 2 * err;
        if (e2 > -dy)
        {
            err -= dy;
            x += sx;
        }
        if (e2 < dx)
        {
            err += dx;
            y += sy;
        }
    }
}

void SurfaceDrawTriangle(SDL_Surface *surf, int x1, int y1, int x2, int y2, int x3, int y3, Uint32 color)
{
    DrawLine(surf, x1, y1, x2, y2, color);
    DrawLine(surf, x2, y2, x3, y3, color);
    DrawLine(surf, x3, y3, x1, y1, color);
}

// 改内部数组变量名，不再和形参x1/y1/x2/y2/x3/y3重名
void SurfaceFillTriangle(SDL_Surface *surf, int x1, int y1, int x2, int y2, int x3, int y3, Uint32 color)
{
    int w = surf->w, h = surf->h;
    // 内部点数组改名 ptsA，内部变量px/py，不遮蔽参数
    int ptsA[3][2] = {{x1, y1}, {x2, y2}, {x3, y3}};
    if (ptsA[0][1] > ptsA[1][1])
        std::swap(ptsA[0], ptsA[1]);
    if (ptsA[0][1] > ptsA[2][1])
        std::swap(ptsA[0], ptsA[2]);
    if (ptsA[1][1] > ptsA[2][1])
        std::swap(ptsA[1], ptsA[2]);

    int px0 = ptsA[0][0], py0 = ptsA[0][1];
    int px1 = ptsA[1][0], py1 = ptsA[1][1];
    int px2 = ptsA[2][0], py2 = ptsA[2][1];

    float dx01 = (float)(px1 - px0) / (py1 - py0 + 1);
    float dx02 = (float)(px2 - px0) / (py2 - py0 + 1);
    float dx12 = (float)(px2 - px1) / (py2 - py1 + 1);

    float l = px0, r = px0;
    for (int y = py0; y <= py1; y++)
    {
        int xl = (int)std::min(l, r);
        int xr = (int)std::max(l, r);
        for (int x = xl; x <= xr; x++)
            PutPixel(surf, x, y, color);
        l += dx01;
        r += dx02;
    }
    l = px1;
    for (int y = py1; y <= py2; y++)
    {
        int xl = (int)std::min(l, r);
        int xr = (int)std::max(l, r);
        for (int x = xl; x <= xr; x++)
            PutPixel(surf, x, y, color);
        l += dx12;
        r += dx02;
    }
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

    SDL_Window *win = SDL_CreateWindow("门电路绘图", 1200, 800, 0);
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

    SDL_Surface *bit[13];
    {
        bit[0] = SDL_CreateSurface(bit_R * 2.5, bit_R * 2, SDL_PIXELFORMAT_RGBA8888);
        bit[1] = SDL_CreateSurface(bit_R * 2.5, bit_R * 2, SDL_PIXELFORMAT_RGBA8888);
        bit[2] = SDL_CreateSurface(bit_R * 2.5 + bit_r, bit_R * 2, SDL_PIXELFORMAT_RGBA8888);
        bit[3] = SDL_CreateSurface(bit_R * sqrt(3), bit_R * 2, SDL_PIXELFORMAT_RGBA8888);
        bit[4] = SDL_CreateSurface(bit_R * 2.5 + bit_r1, bit_R * 2, SDL_PIXELFORMAT_RGBA8888);
        bit[5] = SDL_CreateSurface(bit_R * 2.5 + bit_r1, bit_R * 2, SDL_PIXELFORMAT_RGBA8888);
        bit[6] = SDL_CreateSurface(bit_R * 2.5 + bit_r + bit_r1, bit_R * 2, SDL_PIXELFORMAT_RGBA8888);
        bit[7] = SDL_CreateSurface(bit_R * sqrt(3) + bit_r1 - bit_r * (sqrt(3) - 1), bit_R * 2, SDL_PIXELFORMAT_RGBA8888);
        bit[8] = SDL_CreateSurface(bit_R * 2, bit_R * 2, SDL_PIXELFORMAT_RGBA8888);
        bit[9] = SDL_CreateSurface(bit_R * 2, bit_R * 2, SDL_PIXELFORMAT_RGBA8888);
        bit[10] = SDL_CreateSurface(bit_R * 2, bit_R * 2, SDL_PIXELFORMAT_RGBA8888);
        bit[11] = SDL_CreateSurface(bit_R * 2, bit_R * 2, SDL_PIXELFORMAT_RGBA8888);
        bit[12] = SDL_CreateSurface(bit_R, bit_R, SDL_PIXELFORMAT_RGBA8888);
    }
    for (int i = 0; i < 13; i++)
    {

        if (!bit[i])
        {
            printf("创建位图失败: %s\n", SDL_GetError());
            getchar();
            return 1;
        }
    }
    const SDL_PixelFormatDetails *fmt;
    {
        fmt = SDL_GetPixelFormatDetails(bit[0]->format);
        SurfaceFillCircle(bit[0], bit_R * 1.5, bit_R, bit_R, SDL_MapRGBA(fmt, 0, 0, 0, 0, 255));
        SDL_FillSurfaceRect(bit[0], &(SDL_Rect){0, 0, bit_R * 1.5, bit_R * 2}, SDL_MapRGBA(fmt, 0, 0, 0, 0, 255));
        SurfaceFillCircle(bit[0], bit_R * 1.5, bit_R, bit_R - bit_r, SDL_MapRGBA(fmt, 0, 0, 255, 0, 255));
        SDL_FillSurfaceRect(bit[0], &(SDL_Rect){bit_r, bit_r, bit_R * 1.5 - bit_r, bit_R * 2 - bit_r * 2}, SDL_MapRGBA(fmt, 0, 0, 255, 0, 255));

        fmt = SDL_GetPixelFormatDetails(bit[1]->format);
        SurfaceFillCircle(bit[1], bit_R * 1.5, bit_R, bit_R, SDL_MapRGBA(fmt, 0, 0, 0, 0, 255));
        SDL_FillSurfaceRect(bit[1], &(SDL_Rect){0, 0, bit_R * 1.5, bit_R * 2}, SDL_MapRGBA(fmt, 0, 0, 0, 0, 255));
        SurfaceFillCircle(bit[1], bit_R * 1.5, bit_R, bit_R - bit_r, SDL_MapRGBA(fmt, 0, 0, 255, 0, 255));
        SDL_FillSurfaceRect(bit[1], &(SDL_Rect){bit_r, bit_r, bit_R * 1.5 - bit_r, bit_R * 2 - bit_r * 2}, SDL_MapRGBA(fmt, 0, 0, 255, 0, 255));
        SurfaceFillCircle(bit[1], bit_r, bit_R, bit_R, SDL_MapRGBA(fmt, 0, 0, 0, 0, 255));
        SurfaceFillCircle(bit[1], 0, bit_R, bit_R, SDL_MapRGBA(fmt, 0, 0, 0, 0, 0));
        SDL_FillSurfaceRect(bit[1], &(SDL_Rect){0, bit_R * 2 / 3 - bit_r, bit_R, bit_r}, SDL_MapRGBA(fmt, 0, 0, 0, 0, 255));
        SDL_FillSurfaceRect(bit[1], &(SDL_Rect){0, bit_R * 4 / 3, bit_R, bit_r}, SDL_MapRGBA(fmt, 0, 0, 0, 0, 255));

        fmt = SDL_GetPixelFormatDetails(bit[2]->format);
        SurfaceFillCircle(bit[2], bit_R * 1.5 + bit_r, bit_R, bit_R, SDL_MapRGBA(fmt, 0, 0, 0, 0, 255));
        SDL_FillSurfaceRect(bit[2], &(SDL_Rect){0, 0, bit_R * 1.5 + bit_r, bit_R * 2}, SDL_MapRGBA(fmt, 0, 0, 0, 0, 255));
        SurfaceFillCircle(bit[2], bit_R * 1.5 + bit_r, bit_R, bit_R - bit_r, SDL_MapRGBA(fmt, 0, 0, 255, 0, 255));
        SDL_FillSurfaceRect(bit[2], &(SDL_Rect){bit_r * 3, bit_r, bit_R * 1.5 - bit_r * 2, bit_R * 2 - bit_r * 2}, SDL_MapRGBA(fmt, 0, 0, 255, 0, 255));
        SurfaceFillCircle(bit[2], bit_r * 3, bit_R, bit_R, SDL_MapRGBA(fmt, 0, 0, 0, 0, 255));
        SurfaceFillCircle(bit[2], bit_r * 2, bit_R, bit_R, SDL_MapRGBA(fmt, 0, 0, 0, 0, 0));
        SurfaceFillCircle(bit[2], bit_r * 1, bit_R, bit_R, SDL_MapRGBA(fmt, 0, 0, 0, 0, 255));
        SurfaceFillCircle(bit[2], bit_r * 0, bit_R, bit_R, SDL_MapRGBA(fmt, 0, 0, 0, 0, 0));
        SDL_FillSurfaceRect(bit[2], &(SDL_Rect){0, bit_R * 2 / 3 - bit_r, bit_R + bit_r * 2, bit_r}, SDL_MapRGBA(fmt, 0, 0, 0, 0, 255));
        SDL_FillSurfaceRect(bit[2], &(SDL_Rect){0, bit_R * 4 / 3, bit_R + bit_r * 2, bit_r}, SDL_MapRGBA(fmt, 0, 0, 0, 0, 255));

        fmt = SDL_GetPixelFormatDetails(bit[3]->format);
        SurfaceFillTriangle(bit[3], 0, 0, bit_R * sqrt(3), bit_R, 0, bit_R * 2, SDL_MapRGBA(fmt, 0, 0, 0, 0, 255));
        SurfaceFillTriangle(bit[3], bit_r, bit_r * sqrt(3), (bit_R - bit_r) * sqrt(3), bit_R, bit_r, bit_R * 2 - bit_r * sqrt(3), SDL_MapRGBA(fmt, 0, 0, 255, 0, 255));

        for (int i = 0; i < 3; i++)
        {
            SDL_BlitSurface(bit[i], NULL, bit[4 + i], NULL);
            SurfaceFillCircle(bit[4 + i], bit[i]->w, bit_R, bit_r1, SDL_MapRGBA(fmt, 0, 0, 0, 0, 255));
            SurfaceFillCircle(bit[4 + i], bit[i]->w, bit_R, bit_r1 - bit_r, SDL_MapRGBA(fmt, 0, 255, 255, 0, 255));
        }
        SDL_BlitSurface(bit[3], NULL, bit[7], NULL);
        SurfaceFillCircle(bit[7], bit[3]->w - bit_r * (sqrt(3) - 1), bit_R, bit_r1, SDL_MapRGBA(fmt, 0, 0, 0, 0, 255));
        SurfaceFillCircle(bit[7], bit[3]->w - bit_r * (sqrt(3) - 1), bit_R, bit_r1 - bit_r, SDL_MapRGBA(fmt, 0, 255, 255, 0, 255));
        SDL_FillSurfaceRect(bit[3], &(SDL_Rect){bit_R * sqrt(3) - bit_r, 0, bit_R * sqrt(3), bit_R * 2}, SDL_MapRGBA(fmt, 0, 0, 0, 0, 255));

        SDL_FillSurfaceRect(bit[8], &(SDL_Rect){0, 0, bit_R * 2, bit_R * 2}, SDL_MapRGBA(fmt, 0, 0, 0, 0, 255));
        SDL_FillSurfaceRect(bit[8], &(SDL_Rect){bit_r, bit_r, bit_R * 2 - bit_r * 2, bit_R * 2 - bit_r * 2}, SDL_MapRGBA(fmt, 0, 255, 255, 255, 255));
        SDL_FillSurfaceRect(bit[9], &(SDL_Rect){0, 0, bit_R * 2, bit_R * 2}, SDL_MapRGBA(fmt, 0, 0, 0, 0, 255));
        SDL_FillSurfaceRect(bit[9], &(SDL_Rect){bit_r, bit_r, bit_R * 2 - bit_r * 2, bit_R * 2 - bit_r * 2}, SDL_MapRGBA(fmt, 0, 255, 255, 255, 255));
        SurfaceFillCircle(bit[8], bit_R, bit_R, bit_R / 2, SDL_MapRGBA(fmt, 0, 0, 0, 255, 255));
        SurfaceFillCircle(bit[9], bit_R, bit_R, bit_R / 2, SDL_MapRGBA(fmt, 0, 255, 0, 0, 255));

        SDL_FillSurfaceRect(bit[10], &(SDL_Rect){0, 0, bit_R * 2, bit_R * 2}, SDL_MapRGBA(fmt, 0, 0, 0, 0, 255));
        SDL_FillSurfaceRect(bit[10], &(SDL_Rect){bit_r, bit_r, bit_R * 2 - bit_r * 2, bit_R * 2 - bit_r * 2}, SDL_MapRGBA(fmt, 0, 128, 128, 128, 255));
        SDL_FillSurfaceRect(bit[11], &(SDL_Rect){0, 0, bit_R * 2, bit_R * 2}, SDL_MapRGBA(fmt, 0, 0, 0, 0, 255));
        SDL_FillSurfaceRect(bit[11], &(SDL_Rect){bit_r, bit_r, bit_R * 2 - bit_r * 2, bit_R * 2 - bit_r * 2}, SDL_MapRGBA(fmt, 0, 255, 255, 255, 255));

        SurfaceFillCircle(bit[12], bit_R / 2, bit_R / 2, bit_R / 2, SDL_MapRGBA(fmt, 0, 0, 0, 0, 255));
        // SurfaceFillCircle(bit[12], bit_R/2, bit_R/2, bit_R/2-8, SDL_MapRGBA(fmt, 0, 255, 255, 0, 255));
    }

    // 位图显示位置大小
    SDL_FRect showRect = {-0, 30, bit_R * 1.25, bit_R};

    SDL_Color textColor = {255, 255, 255, 255}; // 白色

    // 生成文字surface
    // SDL_Color textColor = {255, 255, 255, 255};
    SDL_Texture *labelTex = 0;
    // 用完释放surface，texture保留
    //  SDL_DestroySurface(textSurf);

    bool place = false;
    uint64_t lastClickTime = 0; // 上次点击的时间戳
    Uint64 lastSimTime = 0;
    const Uint64 SIM_INTERVAL = 200; // 0.2秒 = 200ms
    bool needSimulate = false;
    bool mouseDown = false; // 鼠标左键是否按下
    const Uint64 LONG_PRESS_MS = 250;
    int lastMouseX = 0, lastMouseY = 0;                     // 上次鼠标位置
    int place_type = 0;                                     // 0:二极管,1:与门,2:或门,3:非门,4:与非门,5:或非门,6:异或门,7:同或门
    Door *selectedDoor = nullptr;                           // 当前选中的门电路对象
    float offsetX = 0, offsetY = 0;                         // 拖动时的偏移量
    int mapDoor[] = {3, 0, 1, 7, 4, 5, 2, 6, 8, 10, 12};    // 映射到bit数组的索引
    Dor *selectedDor = nullptr, *selectedDorMove = nullptr; // 当前选中的Dor对象

    int running = 1;
    SDL_Event e;
    while (running)
    {
        float mx, my;
        Uint32 btn = SDL_GetMouseState(&mx, &my);
        while (SDL_PollEvent(&e))
        {
            if (e.type == SDL_EVENT_QUIT)
                running = 0;
            if (e.type == SDL_EVENT_KEY_DOWN)
            {
                switch (e.key.key)
                {
                case SDLK_0:
                    place_type = 0;
                    break;
                case SDLK_1:
                    place_type = 1;
                    break;
                case SDLK_2:
                    place_type = 2;
                    break;
                case SDLK_3:
                    place_type = 3;
                    break;
                case SDLK_4:
                    place_type = 4;
                    break;
                case SDLK_5:
                    place_type = 5;
                    break;
                case SDLK_6:
                    place_type = 6;
                    break;
                case SDLK_7:
                    place_type = 7;
                    break;
                case SDLK_8:
                    place_type = 8;
                    break;
                case SDLK_9:
                    place_type = 9;
                    break;
                case SDLK_GRAVE:
                    place_type = 10;
                    break;
                case SDLK_P:
                    place = !place;
                    // printf("qqq");
                    break;
                }
            }
            // =========鼠标左键按下=========
            if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN)
            {
                if (e.button.button == SDL_BUTTON_LEFT)
                {
                    lastClickTime = SDL_GetTicks();
                    mouseDown = true;
                    lastMouseX = e.button.x;
                    lastMouseY = e.button.y;
                }
            }
            // =========鼠标左键松开=========
            if (e.type == SDL_EVENT_MOUSE_BUTTON_UP)
            {
                if (e.button.button == SDL_BUTTON_LEFT && mouseDown)
                {
                    mouseDown = false;
                    Uint64 now = SDL_GetTicks();
                    Uint64 delta = now - lastClickTime;

                    if (delta < LONG_PRESS_MS)
                    {
                        // ======普通单击（按一次）======
                        //     printf("单击\n");
                        float mx = e.button.x;
                        float my = e.button.y;
                        Dor *selectedDorNow = nullptr;
                        for (Dor *d : dors)
                        {
                            if (d->x - dorR < lastMouseX && lastMouseX < d->x + dorR && d->y - dorR < lastMouseY && lastMouseY < d->y + dorR)
                            {
                                selectedDorNow = d;
                                selectedDoor = nullptr;
                                break;
                            }
                        }
                        if (selectedDor)
                        {
                            Dor *d;
                            if (selectedDorNow)
                            {
                                d = selectedDorNow;
                            }
                            else
                            {
                                d = new Dor(mx, my);
                            }
                            *selectedDor += *d;
                            selectedDor = d;
                        }
                        else
                        {
                            selectedDor = selectedDorNow;
                        }

                        if (place && (!selectedDor))
                        {
                            doors.push_back(new Door(place_type, mx, my, bit[mapDoor[place_type]]->w / 2, bit[mapDoor[place_type]]->h / 2));
                        }
                        for (Door *d : doors)
                        {
                            if (d->type == 8)
                                if (d->x < mx && mx < d->x + d->w && d->y < my && my < d->y + d->h)
                                {
                                    d->output->out = !d->output->out;
                                    break;
                                }
                        }
                    }
                    else
                    {
                        selectedDoor = nullptr; // 松开时取消选中
                        selectedDorMove = nullptr;
                        //  selectedDor = nullptr;
                        // ======长按松开======
                        //     printf("长按\n");
                        // 这里写长按释放逻辑，比如开始拉线
                    }
                }
            }
            // ==========右键按下瞬间==========
            if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN)
            {
                if (e.button.button == SDL_BUTTON_RIGHT)
                {
                    float mx = e.button.x;
                    float my = e.button.y;
                    if (selectedDor)
                    {
                        selectedDor = nullptr;
                    }
                    else
                    {
                        for (Door *d : doors)
                        {
                            if (d->x < mx && mx < d->x + d->w && d->y < my && my < d->y + d->h)
                            {
                                // printf("删除门电路对象\n");
                                // doors.erase(std::remove(doors.begin(), doors.end(), d), doors.end());
                                delete d;
                                break;
                            }
                        }
                        for (Dor *d : dors)
                        {
                            if (d->x - dorR < mx && mx < d->x + dorR && d->y - dorR < my && my < d->y + dorR)
                            {
                                // printf("删除Dor对象\n");

                                // dors.erase(std::remove(dors.begin(), dors.end(), d), dors.end());
                                if (d->binding)
                                {
                                    d->DeleteLine(); // 删除与其他Dor的连线
                                }
                                else
                                {
                                    delete d;
                                }
                                break;
                            }
                        }
                    }
                }
            }
        }
        if (mouseDown)
        {
            Uint64 now = SDL_GetTicks();
            Uint64 delta = now - lastClickTime;
            if (delta >= LONG_PRESS_MS)
            {
                // 已经进入长按状态，每帧执行
                float mx, my;
                SDL_GetMouseState(&mx, &my);
                if (selectedDoor)
                {
                    //     printf("x=%f,y=%f\n", mx, my);
                    selectedDoor->move(mx - offsetX - selectedDoor->x, my - offsetY - selectedDoor->y);
                }
                else
                {

                    for (Door *d : doors)
                    {
                        // int N[] = {3, 0, 1, 7, 4, 5, 2, 6};
                        if (d->x < lastMouseX && lastMouseX < d->x + d->w && d->y < lastMouseY && lastMouseY < d->y + d->h)
                        {
                            // printf("选中门电路对象\n");
                            // selectedDor = nullptr;
                            selectedDoor = d;
                            offsetX = lastMouseX - d->x;
                            offsetY = lastMouseY - d->y;
                            break;
                        }
                    }
                }
                if (!selectedDoor)
                {
                    for (Dor *d : dors)
                    {
                        if (d->binding)
                            continue; // 如果Dor已经绑定门电路对象，则不允许移动
                        if (d->x - dorR < lastMouseX && lastMouseX < d->x + dorR && d->y - dorR < lastMouseY && lastMouseY < d->y + dorR)
                        {
                            selectedDorMove = d;
                            break;
                        }
                    }
                    if (selectedDorMove)
                    {
                        if (!selectedDorMove->binding)
                        {
                            selectedDorMove->x = mx;
                            selectedDorMove->y = my;
                        }
                    }
                    else
                    {
                    }
                }
            }
        }

        Uint64 now = SDL_GetTicks();
        // 条件：到时间 或者 电路发生改动
        if ((now - lastSimTime >= SIM_INTERVAL))
        {
            for (Door *d : doors)
            {
                d->calc();
            }
            for (Dor *d : dors)
            {
                d->have_old = d->have;
            }
            lastSimTime = now;
            needSimulate = false;
        }

        // 清屏白色
        SDL_SetRenderDrawColor(ren, 255, 255, 255, 255);
        SDL_RenderClear(ren);
        int in = 7;
        // Surface转纹理才能渲染

        // 绘制
        if (place)
        {
            char buf[256], ss[][24] = {"二极管", "与门", "或门", "非门", "与非门", "或非门", "异或门", "同或门", "输出", "LED", "触点"};
            sprintf(buf, "放置：%s", ss[place_type]);

            SDL_Color c = {0, 0, 0, 255};
            SDL_Surface *s = TTF_RenderText_Blended(font, buf, 0, c);

            // 销毁旧纹理，赋值新的
            if (s)
            {
                if (labelTex)
                    SDL_DestroyTexture(labelTex);
                labelTex = SDL_CreateTextureFromSurface(ren, s);
                SDL_DestroySurface(s);
            }
            SDL_Texture *bitTex = SDL_CreateTextureFromSurface(ren, bit[mapDoor[place_type]]);
            if (bitTex)
            {
                SDL_RenderTexture(ren, bitTex, NULL, &(SDL_FRect){140, 10, bit[mapDoor[place_type]]->w / 4, bit[mapDoor[place_type]]->h / 4});
                SDL_DestroyTexture(bitTex); // 每帧用完销毁纹理
            }
        }
        else
        {
            // place关闭，释放文字纹理，不显示
            if (labelTex != nullptr)
            {
                SDL_DestroyTexture(labelTex);
                labelTex = nullptr;
            }
        }
        // 渲染循环内
        // SDL_FRect textDst = {10.0f, 10.0f, (float)textSurf->w, (float)textSurf->h};
        //  SDL_RenderTexture(ren, textTex, nullptr, &textDst);

        if (labelTex != nullptr)
        {
            SDL_FRect textDst = {10.0f, 10.0f, 120.0f, 20.0f};
            SDL_RenderTexture(ren, labelTex, nullptr, &textDst);
        }
        for (auto d : doors)
        {
            SDL_Texture *bitTex;
            if (d->type == 8)
            {
                if (d->output->out)
                    bitTex = SDL_CreateTextureFromSurface(ren, bit[9]);
                else
                    bitTex = SDL_CreateTextureFromSurface(ren, bit[mapDoor[d->type]]);
            }
            else if (d->type == 9)
            {
                if (d->input[0]->have)
                    bitTex = SDL_CreateTextureFromSurface(ren, bit[11]);
                else
                    bitTex = SDL_CreateTextureFromSurface(ren, bit[mapDoor[d->type]]);
            }
            else
            {
                bitTex = SDL_CreateTextureFromSurface(ren, bit[mapDoor[d->type]]);
            }
            if (bitTex)
            {
                SDL_RenderTexture(ren, bitTex, NULL, &(SDL_FRect){d->x, d->y, d->w, d->h});
                SDL_DestroyTexture(bitTex); // 每帧用完销毁纹理
            }
        }
        for (auto d : dors)
        {
            // 直接传ren(SDL_Renderer*)，红色实心圆点，半径5
            if (d->have)
                RenderFillCircle(ren, d->x, d->y, dorR, 255, 0, 0, 255);
            else
                RenderFillCircle(ren, d->x, d->y, dorR, 128, 128, 128, 255);
            for (auto l : d->line)
            {
                if (d < l)
                {
                    if (d->have)
                        DrawThickLine(ren, d->x, d->y, l->x, l->y, 3.0f, 255, 0, 0, 255);
                    else
                        DrawThickLine(ren, d->x, d->y, l->x, l->y, 3.0f, 0, 0, 0, 255);
                }
            }
        }
        if (selectedDor)
        {
            RenderFillCircle(ren, selectedDor->x, selectedDor->y, dorR, 0, 0, 255, 255);
        }
        // 左侧菜单
        SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
        SDL_RenderFillRect(ren, &(SDL_FRect){1200-rightSide, 0, rightSize, 800});
        new Button("新建电路", 1200-rightSide+10, 10,100,50,0,0,0,255, [](){
            Door *d = new Door(0,0,0,0,0);
        });
        for(auto b:buttons){
            b->Draw(ren, font);;;
        }
        SDL_RenderPresent(ren);
    }
    if (labelTex != nullptr)
    {
        SDL_DestroyTexture(labelTex);
    }
    for (int i = 0; i < 6; i++)
    {
        SDL_DestroySurface(bit[i]);
    }
    // SDL_DestroyTexture(textTex);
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