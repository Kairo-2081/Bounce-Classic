/***
 * iFont.h: v0.1.3
 * A simple font rendering system using FreeType and OpenGL.
 * Provides functions to initialize the font system, render text at specified positions,
 * and free resources.
 * This library is designed to be easy to use for beginners and supports basic text rendering operations.
 * It includes features like loading fonts, rendering text with OpenGL textures, and managing font resources.
 *
 * Author: Mahir Labib Dihan
 * Email: mahirlabibdihan@gmail.com
 * GitHub: https://github.com/mahirlabibdihan
 * Date: July 11, 2025
 */

#include "glut.h"
#include <ft2build.h>
#include FT_FREETYPE_H

FT_Library g_ftLibrary;
FT_Face g_ftFace;
bool g_ftInitialized = false;

bool iInitializeFont()
{
    if (g_ftInitialized)
    {
        // printf("Font system already initialized.\n");
        return true;
    }
    if (FT_Init_FreeType(&g_ftLibrary))
    {
        printf("Failed to initialize FreeType.\n");
        return false;
    }

    g_ftInitialized = true;
    return true;
}

// Freetype: https://gnuwin32.sourceforge.net/packages/freetype.htm
// Draw text at position (x, y) using font file `fontName`

uint32_t getNextUTF8Codepoint(const char *&p)
{
    uint32_t codepoint = 0;
    const unsigned char *ptr = (const unsigned char *)p;

    if (*ptr < 0x80)
    {
        codepoint = *ptr;
        p += 1;
    }
    else if ((*ptr & 0xE0) == 0xC0)
    {
        codepoint = (*ptr & 0x1F) << 6;
        codepoint |= (ptr[1] & 0x3F);
        p += 2;
    }
    else if ((*ptr & 0xF0) == 0xE0)
    {
        codepoint = (*ptr & 0x0F) << 12;
        codepoint |= (ptr[1] & 0x3F) << 6;
        codepoint |= (ptr[2] & 0x3F);
        p += 3;
    }
    else if ((*ptr & 0xF8) == 0xF0)
    {
        codepoint = (*ptr & 0x07) << 18;
        codepoint |= (ptr[1] & 0x3F) << 12;
        codepoint |= (ptr[2] & 0x3F) << 6;
        codepoint |= (ptr[3] & 0x3F);
        p += 4;
    }
    else
    {
        p += 1; // invalid byte, skip
    }

    return codepoint;
}

/* Fonts and rendered letters are cached: the first time a font is used it is opened once, and
   each letter at each size is rendered once into a texture. Without this, every call reopened the
   font file and rebuilt every letter, every frame, which cost a lot of CPU for a few words. */
#include <map>
#include <string>

struct iGlyph
{
    GLuint tex;
    int w, h, left, top, advance;
    float yoff;
};

static std::map<std::string, FT_Face> g_ftFaces;
static std::map<std::string, iGlyph> g_ftGlyphs;

static FT_Face iFontFace(const char *fontPath)
{
    auto it = g_ftFaces.find(fontPath);
    if (it != g_ftFaces.end())
        return it->second;
    FT_Face face = NULL;
    if (FT_New_Face(g_ftLibrary, fontPath, 0, &face))
    {
        printf("Failed to load font: %s\n", fontPath);
        face = NULL;
    }
    else
        FT_Select_Charmap(face, FT_ENCODING_UNICODE);
    g_ftFaces[fontPath] = face;   // remember failures too, so a missing font isn't retried each frame
    return face;
}

static const iGlyph *iFontGlyph(const char *fontPath, int fontSize, uint32_t codepoint)
{
    char key[600];
    snprintf(key, sizeof key, "%s|%d|%u", fontPath, fontSize, (unsigned)codepoint);
    auto it = g_ftGlyphs.find(key);
    if (it != g_ftGlyphs.end())
        return &it->second;
    FT_Face face = iFontFace(fontPath);
    if (!face)
        return NULL;
    FT_Set_Pixel_Sizes(face, 0, fontSize);
    if (FT_Load_Glyph(face, FT_Get_Char_Index(face, codepoint), FT_LOAD_RENDER))
        return NULL;
    FT_GlyphSlot g = face->glyph;
    iGlyph gl;
    gl.w = g->bitmap.width;
    gl.h = g->bitmap.rows;
    gl.left = g->bitmap_left;
    gl.top = g->bitmap_top;
    gl.advance = g->advance.x >> 6;
    gl.yoff = g->metrics.height / 64.0 - g->bitmap_top;
    gl.tex = 0;
    if (gl.w > 0 && gl.h > 0)
    {
        glGenTextures(1, &gl.tex);
        glBindTexture(GL_TEXTURE_2D, gl.tex);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA, gl.w, gl.h, 0, GL_ALPHA, GL_UNSIGNED_BYTE, g->bitmap.buffer);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    }
    return &(g_ftGlyphs[key] = gl);
}

/* Width in pixels of text drawn with iShowText, for centring and right-aligning. */
int iTextWidth(const char *text, const char *fontPath, int fontSize = 32)
{
    if (!iInitializeFont())
        return 0;
    int w = 0;
    const char *p = text;
    while (*p)
    {
        const iGlyph *g = iFontGlyph(fontPath, fontSize, getNextUTF8Codepoint(p));
        if (g)
            w += g->advance;
    }
    return w;
}

void iShowText(double x, double y, const char *text, const char *fontPath, int fontSize = 32)
{
    if (!iInitializeFont())
    {
        printf("Font system not initialized.\n");
        return;
    }
    glEnable(GL_TEXTURE_2D);
    float originX = x;
    const char *p = text;
    while (*p)
    {
        const iGlyph *g = iFontGlyph(fontPath, fontSize, getNextUTF8Codepoint(p));
        if (!g)
            continue;
        if (g->tex)
        {
            float xpos = originX + g->left, ypos = y - g->yoff, w = g->w, h = g->h;
            glBindTexture(GL_TEXTURE_2D, g->tex);
            glBegin(GL_QUADS);
            glTexCoord2f(0, 1); glVertex2f(xpos, ypos);
            glTexCoord2f(1, 1); glVertex2f(xpos + w, ypos);
            glTexCoord2f(1, 0); glVertex2f(xpos + w, ypos + h);
            glTexCoord2f(0, 0); glVertex2f(xpos, ypos + h);
            glEnd();
        }
        originX += g->advance;
    }
    glDisable(GL_TEXTURE_2D);
}

void iFreeFont()
{
    if (g_ftInitialized)
    {
        FT_Done_FreeType(g_ftLibrary);
        g_ftInitialized = false;
    }
}