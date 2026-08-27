#include "head.h"
using namespace std;
Button::Button(std::string text, float x, float y, float w, float h,
       Uint8 r_, Uint8 g_, Uint8 b_, Uint8 a_, void (*press)())
    : text(text), r(r_), g(g_), b(b_), a(a_), onPress(press)
{
    rect.x = x;
    rect.y = y;
    rect.w = w;
    rect.h = h;
    buttons.push_back(this);
}
Button::~Button(){
    buttons.erase(std::remove(buttons.begin(), buttons.end(), this), buttons.end());
}
bool Button::Hit(float mx, float my) const
{
    return mx >= rect.x && my >= rect.y && mx <= rect.x + rect.w && my <= rect.y + rect.h;
}
// 绘制按钮
void Button::Draw(SDL_Renderer *ren, TTF_Font *font)
{
    SDL_SetRenderDrawColor(ren, r, g, b, a);
    SDL_RenderFillRect(ren, &rect);

    SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
    SDL_RenderRect(ren, &rect);

    SDL_Color white{255, 255, 255, 255};
    SDL_Surface *surf = TTF_RenderText_Solid(font, text.c_str(), text.size(), white);
    if (surf)
    {
        SDL_Texture *tex = SDL_CreateTextureFromSurface(ren, surf);
        if (tex)
        {
            SDL_FRect tr;
            tr.w = (float)surf->w;
            tr.h = (float)surf->h;
            tr.x = rect.x + (rect.w - tr.w) / 2.0f;
            tr.y = rect.y + (rect.h - tr.h) / 2.0f;
            SDL_RenderTexture(ren, tex, nullptr, &tr);
            SDL_DestroyTexture(tex);
        }
        SDL_DestroySurface(surf);
    }
}