#ifndef BUTTON_H
#define BUTTON_H
#include "head.h"
using namespace std;
class Button
{
public:
    SDL_FRect rect;
    std::string text;
    Uint8 r, g, b, a;
    Button(std::string text, float x, float y, float w, float h,Uint8 r_, Uint8 g_, Uint8 b_, Uint8 a_, void (*press)());
    ~Button();
    void (*onPress)();
    bool Hit(float mx, float my) const;
    void Draw(SDL_Renderer *ren, TTF_Font *font);
};
#endif