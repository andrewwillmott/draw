#ifndef DD_DRAW_FONT_H
#define DD_DRAW_FONT_H

namespace DD
{
    class Draw;

    void SetupFontTable(Draw* draw);  // Set up given draw instance to target the font texture from CreateFontTexture()
    const char* CreateFontTexture(int* w, int* h);  // Returns pointer to w x h L8 font texture data
}

#endif