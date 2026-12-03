// ID_VL.C

#include <string.h>
#include "wl_def.h"
#pragma hdrstop

// Uncomment the following line, if you get destination out of bounds
// assertion errors and want to ignore them during debugging
//#define IGNORE_BAD_DEST

#ifdef IGNORE_BAD_DEST
#undef assert
#define assert(x) if(!(x)) return
#define assert_ret(x) if(!(x)) return 0
#else
#define assert_ret(x) assert(x)
#endif

boolean fullscreen = true;
unsigned screenWidth = 640;
unsigned screenHeight = 400;

SDL_Window   *window = NULL;
SDL_Renderer *renderer = NULL;
static SDL_Texture *screenTexture = NULL;

SDL_Surface *screenBuffer = NULL;
unsigned bufferPitch;

SDL_Surface *curSurface = NULL;
unsigned curPitch;

unsigned scaleFactor;

boolean	 screenfaded;
unsigned bordercolor;

SDL_Color palette1[256], palette2[256];
SDL_Color curpal[256];


#define CASSERT(x) extern int ASSERT_COMPILE[((x) != 0) * 2 - 1];
#define RGB(r, g, b) {(r)*255/63, (g)*255/63, (b)*255/63, 255}

SDL_Color gamepal[]={
#ifdef SPEAR
    #include "sodpal.inc"
#else
    #include "wolfpal.inc"
#endif
};

CASSERT(lengthof(gamepal) == 256)

//===========================================================================


/*
=======================
=
= VL_Shutdown
=
=======================
*/

void	VL_Shutdown (void)
{
    if(screenBuffer) SDL_DestroySurface(screenBuffer);
    if(frontBuffer) SDL_DestroySurface(frontBuffer);
    if(screenTexture) SDL_DestroyTexture(screenTexture);
    if(renderer) SDL_DestroyRenderer(renderer);
    if(window) SDL_DestroyWindow(window);
    screenBuffer = frontBuffer = curSurface = NULL;
    screenTexture = NULL;
    renderer = NULL;
    window = NULL;
}


//
// The game always renders into the 8-bit surface screenBuffer
// (screenWidth x screenHeight). To present a frame, it is copied into
// frontBuffer (which always holds the frame currently shown, so that
// FizzleFade, palette changes and window redraws can work on it),
// converted to 32-bit with the current palette into a streaming texture
// and drawn into the largest 4:3 rectangle that fits the window. The
// remaining area is black (letterbox/pillarbox).
//

SDL_Surface *frontBuffer = NULL;

static Uint32 colorMap[256];

static void VL_UpdateColorMap (void)
{
    for(int i = 0; i < 256; i++)
        colorMap[i] = 0xff000000u | ((Uint32) curpal[i].r << 16) | ((Uint32) curpal[i].g << 8) | curpal[i].b;
}

/*
=======================
=
= VL_CreateSurface8
=
= Creates an 8-bit surface with the game palette
=
=======================
*/

SDL_Surface *VL_CreateSurface8 (int width, int height)
{
    SDL_Surface *surf = SDL_CreateSurface(width, height, SDL_PIXELFORMAT_INDEX8);
    if(!surf)
        return NULL;
    SDL_Palette *pal = SDL_CreateSurfacePalette(surf);
    if(pal)
        SDL_SetPaletteColors(pal, gamepal, 0, 256);
    return surf;
}

/*
=======================
=
= VL_PresentFrontBuffer
=
= Shows frontBuffer in a 4:3 rectangle centered in the window.
=
=======================
*/

void VL_PresentFrontBuffer (void)
{
    if(!renderer)
        return;

    void *pixels;
    int pitch;
    if(SDL_LockTexture(screenTexture, NULL, &pixels, &pitch))
    {
        const byte *src = (const byte *) frontBuffer->pixels;
        for(unsigned y = 0; y < screenHeight; y++)
        {
            const byte *srcrow = src + y * frontBuffer->pitch;
            Uint32 *dest = (Uint32 *) ((byte *) pixels + y * pitch);
            for(unsigned x = 0; x < screenWidth; x++)
                dest[x] = colorMap[srcrow[x]];
        }
        SDL_UnlockTexture(screenTexture);
    }

    int outw, outh;
    SDL_GetCurrentRenderOutputSize(renderer, &outw, &outh);

    float w = (float) outw;
    float h = w * 3.0f / 4.0f;
    if(h > outh)
    {
        h = (float) outh;
        w = h * 4.0f / 3.0f;
    }
    SDL_FRect dest = { SDL_floorf((outw - w) / 2), SDL_floorf((outh - h) / 2), SDL_floorf(w), SDL_floorf(h) };

    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    SDL_RenderTexture(renderer, screenTexture, NULL, &dest);
    SDL_RenderPresent(renderer);
}

/*
=======================
=
= VL_UpdateScreen
=
= Shows the contents of screenBuffer.
=
=======================
*/

void VL_UpdateScreen (void)
{
    byte *src = VL_LockSurface(screenBuffer);
    if(src)
    {
        byte *dest = (byte *) frontBuffer->pixels;
        for(unsigned y = 0; y < screenHeight; y++)
            memcpy(dest + y * frontBuffer->pitch, src + y * screenBuffer->pitch, screenWidth);
        VL_UnlockSurface(screenBuffer);
    }
    VL_PresentFrontBuffer();
}

/*
=======================
=
= VL_ToggleFullscreen
=
=======================
*/

void VL_ToggleFullscreen (void)
{
    if(!window)
        return;
    fullscreen = !fullscreen;
    SDL_SetWindowFullscreen(window, fullscreen);
    SDL_SyncWindow(window);
    VL_PresentFrontBuffer();
}

/*
=======================
=
= VL_SetVGAPlaneMode
=
=======================
*/

void	VL_SetVGAPlaneMode (void)
{
#ifdef SPEAR
    const char *title = "Spear of Destiny";
#else
    const char *title = "Wolfenstein 3D";
#endif

    // The window is resizable and always shows the game at 4:3. Fullscreen
    // uses the desktop resolution (no video mode change).
    SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
    if(fullscreen)
        flags |= SDL_WINDOW_FULLSCREEN;

    if(!SDL_CreateWindowAndRenderer(title, screenWidth, screenWidth * 3 / 4, flags, &window, &renderer))
    {
        printf("Unable to create a %ix%i window: %s\n", screenWidth, screenWidth * 3 / 4, SDL_GetError());
        exit(1);
    }
    SDL_SetWindowMinimumSize(window, 320, 240);
    SDL_HideCursor();

    screenTexture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_XRGB8888,
        SDL_TEXTUREACCESS_STREAMING, screenWidth, screenHeight);
    if(!screenTexture)
    {
        printf("Unable to create screen texture: %s\n", SDL_GetError());
        exit(1);
    }
    // The texture is stretched non-uniformly (the original game had
    // non-square pixels), so use pixel art scaling to keep the pixels sharp
    // but evenly sized.
#if SDL_VERSION_ATLEAST(3, 4, 0)
    if(!SDL_SetTextureScaleMode(screenTexture, SDL_SCALEMODE_PIXELART))
#endif
        SDL_SetTextureScaleMode(screenTexture, SDL_SCALEMODE_NEAREST);

    memcpy(curpal, gamepal, sizeof(SDL_Color) * 256);
    VL_UpdateColorMap();

    screenBuffer = VL_CreateSurface8(screenWidth, screenHeight);
    if(!screenBuffer)
    {
        printf("Unable to create screen buffer surface: %s\n", SDL_GetError());
        exit(1);
    }

    frontBuffer = VL_CreateSurface8(screenWidth, screenHeight);
    if(!frontBuffer)
    {
        printf("Unable to create front buffer surface: %s\n", SDL_GetError());
        exit(1);
    }
    SDL_FillSurfaceRect(frontBuffer, NULL, 0);
    VL_PresentFrontBuffer();

    bufferPitch = screenBuffer->pitch;

    curSurface = screenBuffer;
    curPitch = bufferPitch;

    scaleFactor = screenWidth/320;
    if(screenHeight/200 < scaleFactor) scaleFactor = screenHeight/200;

    pixelangle = (short *) malloc(screenWidth * sizeof(short));
    CHECKMALLOCRESULT(pixelangle);
    wallheight = (int *) malloc(screenWidth * sizeof(int));
    CHECKMALLOCRESULT(wallheight);
}

/*
=============================================================================

						PALETTE OPS

		To avoid snow, do a WaitVBL BEFORE calling these

=============================================================================
*/

/*
=================
=
= VL_ConvertPalette
=
=================
*/

void VL_ConvertPalette(byte *srcpal, SDL_Color *destpal, int numColors)
{
    for(int i=0; i<numColors; i++)
    {
        destpal[i].r = *srcpal++ * 255 / 63;
        destpal[i].g = *srcpal++ * 255 / 63;
        destpal[i].b = *srcpal++ * 255 / 63;
        destpal[i].a = 255;
    }
}

/*
=================
=
= VL_FillPalette
=
=================
*/

void VL_FillPalette (int red, int green, int blue)
{
	int	i;
	SDL_Color pal[256];

	for(i=0; i<256; i++)
	{
	    pal[i].r = red;
	    pal[i].g = green;
	    pal[i].b = blue;
	}

	VL_SetPalette(pal);
}

//===========================================================================

/*
=================
=
= VL_SetColor
=
=================
*/

void VL_SetColor	(int color, int red, int green, int blue)
{
    SDL_Color col = { (Uint8)red, (Uint8)green, (Uint8)blue };
    curpal[color] = col;

    VL_UpdateColorMap();
    VL_UpdateScreen();
}

//===========================================================================

/*
=================
=
= VL_GetColor
=
=================
*/

void VL_GetColor	(int color, int *red, int *green, int *blue)
{
    SDL_Color *col = &curpal[color];
    *red = col->r;
    *green = col->g;
    *blue = col->b;
}

//===========================================================================

/*
=================
=
= VL_SetPalette
=
=================
*/

void VL_SetPalette (SDL_Color *palette)
{
    memcpy(curpal, palette, sizeof(SDL_Color) * 256);

    VL_UpdateColorMap();
    VL_UpdateScreen();
}


//===========================================================================

/*
=================
=
= VL_GetPalette
=
=================
*/

void VL_GetPalette (SDL_Color *palette)
{
    memcpy(palette, curpal, sizeof(SDL_Color) * 256);
}


//===========================================================================

/*
=================
=
= VL_FadeOut
=
= Fades the current palette to the given color in the given number of steps
=
=================
*/

void VL_FadeOut (int start, int end, int red, int green, int blue, int steps)
{
	int		    i,j,orig,delta;
	SDL_Color   *origptr, *newptr;

    red = red * 255 / 63;
    green = green * 255 / 63;
    blue = blue * 255 / 63;

	VL_WaitVBL(1);
	VL_GetPalette(palette1);
	memcpy(palette2, palette1, sizeof(SDL_Color) * 256);

//
// fade through intermediate frames
//
	for (i=0;i<steps;i++)
	{
		origptr = &palette1[start];
		newptr = &palette2[start];
		for (j=start;j<=end;j++)
		{
			orig = origptr->r;
			delta = red-orig;
			newptr->r = orig + delta * i / steps;
			orig = origptr->g;
			delta = green-orig;
			newptr->g = orig + delta * i / steps;
			orig = origptr->b;
			delta = blue-orig;
			newptr->b = orig + delta * i / steps;
			origptr++;
			newptr++;
		}

		VL_WaitVBL(1);
		VL_SetPalette (palette2);
	}

//
// final color
//
	VL_FillPalette (red,green,blue);

	screenfaded = true;
}


/*
=================
=
= VL_FadeIn
=
=================
*/

void VL_FadeIn (int start, int end, SDL_Color *palette, int steps)
{
	int i,j,delta;

	VL_WaitVBL(1);
	VL_GetPalette(palette1);
	memcpy(palette2, palette1, sizeof(SDL_Color) * 256);

//
// fade through intermediate frames
//
	for (i=0;i<steps;i++)
	{
		for (j=start;j<=end;j++)
		{
			delta = palette[j].r-palette1[j].r;
			palette2[j].r = palette1[j].r + delta * i / steps;
			delta = palette[j].g-palette1[j].g;
			palette2[j].g = palette1[j].g + delta * i / steps;
			delta = palette[j].b-palette1[j].b;
			palette2[j].b = palette1[j].b + delta * i / steps;
		}

		VL_WaitVBL(1);
		VL_SetPalette(palette2);
	}

//
// final color
//
	VL_SetPalette (palette);
	screenfaded = false;
}

/*
=============================================================================

							PIXEL OPS

=============================================================================
*/

byte *VL_LockSurface(SDL_Surface *surface)
{
    if(SDL_MUSTLOCK(surface))
    {
        if(!SDL_LockSurface(surface))
            return NULL;
    }
    return (byte *) surface->pixels;
}

void VL_UnlockSurface(SDL_Surface *surface)
{
    if(SDL_MUSTLOCK(surface))
    {
        SDL_UnlockSurface(surface);
    }
}

/*
=================
=
= VL_Plot
=
=================
*/

void VL_Plot (int x, int y, int color)
{
    assert(x >= 0 && (unsigned) x < screenWidth
            && y >= 0 && (unsigned) y < screenHeight
            && "VL_Plot: Pixel out of bounds!");

    VL_LockSurface(curSurface);
	((byte *) curSurface->pixels)[y * curPitch + x] = color;
    VL_UnlockSurface(curSurface);
}

/*
=================
=
= VL_GetPixel
=
=================
*/

byte VL_GetPixel (int x, int y)
{
    assert_ret(x >= 0 && (unsigned) x < screenWidth
            && y >= 0 && (unsigned) y < screenHeight
            && "VL_GetPixel: Pixel out of bounds!");

    VL_LockSurface(curSurface);
	byte col = ((byte *) curSurface->pixels)[y * curPitch + x];
    VL_UnlockSurface(curSurface);
	return col;
}


/*
=================
=
= VL_Hlin
=
=================
*/

void VL_Hlin (unsigned x, unsigned y, unsigned width, int color)
{
    assert(x >= 0 && x + width <= screenWidth
            && y >= 0 && y < screenHeight
            && "VL_Hlin: Destination rectangle out of bounds!");

    VL_LockSurface(curSurface);
    Uint8 *dest = ((byte *) curSurface->pixels) + y * curPitch + x;
    memset(dest, color, width);
    VL_UnlockSurface(curSurface);
}


/*
=================
=
= VL_Vlin
=
=================
*/

void VL_Vlin (int x, int y, int height, int color)
{
	assert(x >= 0 && (unsigned) x < screenWidth
			&& y >= 0 && (unsigned) y + height <= screenHeight
			&& "VL_Vlin: Destination rectangle out of bounds!");

	VL_LockSurface(curSurface);
	Uint8 *dest = ((byte *) curSurface->pixels) + y * curPitch + x;

	while (height--)
	{
		*dest = color;
		dest += curPitch;
	}
	VL_UnlockSurface(curSurface);
}


/*
=================
=
= VL_Bar
=
=================
*/

void VL_BarScaledCoord (int scx, int scy, int scwidth, int scheight, int color)
{
	assert(scx >= 0 && (unsigned) scx + scwidth <= screenWidth
			&& scy >= 0 && (unsigned) scy + scheight <= screenHeight
			&& "VL_BarScaledCoord: Destination rectangle out of bounds!");

	VL_LockSurface(curSurface);
	Uint8 *dest = ((byte *) curSurface->pixels) + scy * curPitch + scx;

	while (scheight--)
	{
		memset(dest, color, scwidth);
		dest += curPitch;
	}
	VL_UnlockSurface(curSurface);
}

/*
============================================================================

							MEMORY OPS

============================================================================
*/

/*
=================
=
= VL_MemToLatch
=
=================
*/

void VL_MemToLatch(byte *source, int width, int height,
    SDL_Surface *destSurface, int x, int y)
{
    assert(x >= 0 && (unsigned) x + width <= screenWidth
            && y >= 0 && (unsigned) y + height <= screenHeight
            && "VL_MemToLatch: Destination rectangle out of bounds!");

    VL_LockSurface(destSurface);
    int pitch = destSurface->pitch;
    byte *dest = (byte *) destSurface->pixels + y * pitch + x;
    for(int ysrc = 0; ysrc < height; ysrc++)
    {
        for(int xsrc = 0; xsrc < width; xsrc++)
        {
            dest[ysrc * pitch + xsrc] = source[(ysrc * (width >> 2) + (xsrc >> 2))
                + (xsrc & 3) * (width >> 2) * height];
        }
    }
    VL_UnlockSurface(destSurface);
}

//===========================================================================


/*
=================
=
= VL_MemToScreenScaledCoord
=
= Draws a block of data to the screen with scaling according to scaleFactor.
=
=================
*/

void VL_MemToScreenScaledCoord (byte *source, int width, int height, int destx, int desty)
{
    assert(destx >= 0 && destx + width * scaleFactor <= screenWidth
            && desty >= 0 && desty + height * scaleFactor <= screenHeight
            && "VL_MemToScreenScaledCoord: Destination rectangle out of bounds!");

    VL_LockSurface(curSurface);
    byte *vbuf = (byte *) curSurface->pixels;
    for(int j=0,scj=0; j<height; j++, scj+=scaleFactor)
    {
        for(int i=0,sci=0; i<width; i++, sci+=scaleFactor)
        {
            byte col = source[(j*(width>>2)+(i>>2))+(i&3)*(width>>2)*height];
            for(unsigned m=0; m<scaleFactor; m++)
            {
                for(unsigned n=0; n<scaleFactor; n++)
                {
                    vbuf[(scj+m+desty)*curPitch+sci+n+destx] = col;
                }
            }
        }
    }
    VL_UnlockSurface(curSurface);
}

/*
=================
=
= VL_MemToScreenScaledCoord
=
= Draws a part of a block of data to the screen.
= The block has the size origwidth*origheight.
= The part at (srcx, srcy) has the size width*height
= and will be painted to (destx, desty) with scaling according to scaleFactor.
=
=================
*/

void VL_MemToScreenScaledCoord (byte *source, int origwidth, int origheight, int srcx, int srcy,
                                int destx, int desty, int width, int height)
{
    assert(destx >= 0 && destx + width * scaleFactor <= screenWidth
            && desty >= 0 && desty + height * scaleFactor <= screenHeight
            && "VL_MemToScreenScaledCoord: Destination rectangle out of bounds!");

    VL_LockSurface(curSurface);
    byte *vbuf = (byte *) curSurface->pixels;
    for(int j=0,scj=0; j<height; j++, scj+=scaleFactor)
    {
        for(int i=0,sci=0; i<width; i++, sci+=scaleFactor)
        {
            byte col = source[((j+srcy)*(origwidth>>2)+((i+srcx)>>2))+((i+srcx)&3)*(origwidth>>2)*origheight];
            for(unsigned m=0; m<scaleFactor; m++)
            {
                for(unsigned n=0; n<scaleFactor; n++)
                {
                    vbuf[(scj+m+desty)*curPitch+sci+n+destx] = col;
                }
            }
        }
    }
    VL_UnlockSurface(curSurface);
}

//==========================================================================

/*
=================
=
= VL_LatchToScreen
=
=================
*/

void VL_LatchToScreenScaledCoord(SDL_Surface *source, int xsrc, int ysrc,
    int width, int height, int scxdest, int scydest)
{
	assert(scxdest >= 0 && scxdest + width * scaleFactor <= screenWidth
			&& scydest >= 0 && scydest + height * scaleFactor <= screenHeight
			&& "VL_LatchToScreenScaledCoord: Destination rectangle out of bounds!");

	if(scaleFactor == 1)
    {
        VL_LockSurface(source);
        byte *src = (byte *) source->pixels;
        unsigned srcPitch = source->pitch;

        VL_LockSurface(curSurface);
        byte *vbuf = (byte *) curSurface->pixels;
        for(int j=0; j<height; j++)
            memcpy(vbuf + (scydest+j)*curPitch + scxdest, src + (ysrc+j)*srcPitch + xsrc, width);
        VL_UnlockSurface(curSurface);
        VL_UnlockSurface(source);
    }
    else
    {
        VL_LockSurface(source);
        byte *src = (byte *) source->pixels;
        unsigned srcPitch = source->pitch;

        VL_LockSurface(curSurface);
        byte *vbuf = (byte *) curSurface->pixels;
        for(int j=0,scj=0; j<height; j++, scj+=scaleFactor)
        {
            for(int i=0,sci=0; i<width; i++, sci+=scaleFactor)
            {
                byte col = src[(ysrc + j)*srcPitch + xsrc + i];
                for(unsigned m=0; m<scaleFactor; m++)
                {
                    for(unsigned n=0; n<scaleFactor; n++)
                    {
                        vbuf[(scydest+scj+m)*curPitch+scxdest+sci+n] = col;
                    }
                }
            }
        }
        VL_UnlockSurface(curSurface);
        VL_UnlockSurface(source);
    }
}

//===========================================================================

/*
=================
=
= VL_ScreenToScreen
=
=================
*/

void VL_ScreenToScreen (SDL_Surface *source, SDL_Surface *dest)
{
    // Both surfaces are 8-bit with the same size: copy the raw indices
    byte *src = VL_LockSurface(source);
    byte *dst = VL_LockSurface(dest);
    if(src && dst)
    {
        int width = source->w < dest->w ? source->w : dest->w;
        int height = source->h < dest->h ? source->h : dest->h;
        for(int y = 0; y < height; y++)
            memcpy(dst + y * dest->pitch, src + y * source->pitch, width);
    }
    VL_UnlockSurface(dest);
    VL_UnlockSurface(source);
}
