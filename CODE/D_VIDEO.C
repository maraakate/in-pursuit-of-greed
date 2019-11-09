/***************************************************************************/
/*                                                                         */
/*                                                                         */
/* Raven 3D Engine                                                         */
/* Copyright (C) 1996 by Softdisk Publishing                               */
/*                                                                         */
/* Original Design:                                                        */
/*  John Carmack of id Software                                            */
/*                                                                         */
/* Enhancements by:                                                        */
/*  Robert Morgan of Channel 7............................Main Engine Code */
/*  Todd Lewis of Softdisk Publishing......Tools,Utilities,Special Effects */
/*  John Bianca of Softdisk Publishing..............Low-level Optimization */
/*  Carlos Hasan..........................................Music/Sound Code */
/*                                                                         */
/*                                                                         */
/***************************************************************************/

#ifdef __WATCOMC__
#include <BIOS.H>
#include <I86.H>
#endif // __WATCOMC__
#include <STRING.H>
#ifdef __WATCOMC__
#include <MALLOC.H>
#endif // __WATCOMC__
#include <STDLIB.H>
#include <CONIO.H>
#include "d_global.h"
#include "d_ints.h"
#include "d_video.h"
#include "d_misc.h"
#include "d_disk.h"
#include "r_public.h"
#include "r_refdef.h"
#include "audio.h"


/**** CONSTANTS ****/

#define CRTCOFF (inbyte(STATUS_REGISTER_1)&1)


/**** VARIABLES ****/

#ifdef __WATCOMC__
byte *screen=(byte *)SCREEN;
#else
byte *		screen;
#endif // __WATCOMC__
byte *		ylookup[MAXHEIGHT];
byte *		transparency;
byte *		translookup[255];
#ifdef _WIN32
HBITMAP		Bitmap;
HDC			Memory_DC;
HPALETTE	Palette;
#endif // _WIN32

#ifdef _WIN32
int screenwidth = 640;
int screenheight = 400;
#else
int screenwidth = 320;
int screenheight = 200;
#endif // _WIN32
extern SoundCard SC;


/**** FUNCTIONS ****/

void VI_SetTextMode(void)
{
#ifdef __WATCOMC__
	union REGS r;

	r.w.ax = 3;
	int386(0x10,&r,&r);
#endif // __WATCOMC__
}

void VI_SetVGAMode(void)
{
#ifdef __WATCOMC__
	union REGS r;

	r.w.ax = 0x13;
	int386(0x10,&r,&r);
#endif // __WATCOMC__
}

void VI_WaitVBL(int vbls)
{
#ifdef __WATCOMC__
	while (vbls--)
	{
		while (inp(0x3da) & 0x08) ;
		while (!(inp(0x3da) & 0x08)) ;
		while (!(inp(0x3da) & 0x01)) ;
	}
#endif // __WATCOMC__
}

void VI_FillPalette(int red, int green, int blue)
{
#ifdef __WATCOMC__
	int i;

	outbyte(PEL_WRITE_ADR,0);
	for (i=0;i<256;i++)
	{
		outbyte(PEL_DATA,red);
		outbyte(PEL_DATA,green);
		outbyte(PEL_DATA,blue);
	}
#endif // __WATCOMC__
}

void VI_SetColor(int color,int red,int green,int blue)
{
#ifdef __WATCOMC__
	outbyte(PEL_WRITE_ADR,color);
	outbyte(PEL_DATA,red);
	outbyte(PEL_DATA,green);
	outbyte(PEL_DATA,blue);
#endif // __WATCOMC__
}

void VI_GetColor(int color,int *red,int *green,int *blue)
{
#ifdef __WATCOMC__
	outbyte(PEL_READ_ADR,color);
	*red=inbyte(PEL_DATA);
	*green=inbyte(PEL_DATA);
	*blue=inbyte(PEL_DATA);
#endif // __WATCOMC__
}

void VI_SetPalette(byte *palette)
{
#ifdef _WIN32
	HDC				dc;
	int				i;
	int				j = 0;
	PALETTEENTRY	entries[256];

	for ( i = 0 ; i < 256 ; i++ )
	{
		entries[i].peRed = palette[j++] << 2;
		entries[i].peGreen = palette[j++] << 2;
		entries[i].peBlue = palette[j++] << 2;
		entries[i].peFlags = PC_NOCOLLAPSE;
	}	
	
	dc = GetDC(Window_Handle);

	SetPaletteEntries(Palette,0,256,entries);

	VI_BlitView();

	SelectPalette(Memory_DC,Palette,TRUE);
	SelectPalette(dc,Palette,TRUE);

	RealizePalette(Memory_DC);
	RealizePalette(dc);

	ReleaseDC(Window_Handle,dc);
#else
	int i;

	while (inp(0x3da) & 0x08) ;
	while (!(inp(0x3da) & 0x08)) ;
	while (!(inp(0x3da) & 0x01)) ;

	outbyte(PEL_WRITE_ADR,0);

	for (i=0;i<768;i++)
		outbyte(PEL_DATA,*palette++);
#endif
}


void VI_ResetPalette()
{
#ifdef _WIN32
	HDC	dc;

	dc = GetDC(Window_Handle);

	RealizePalette(dc);

	ReleaseDC(Window_Handle,dc);
#endif
}


void VI_GetPalette(byte *palette)
{
#ifdef __WATCOMC__
	int i;

	outbyte (PEL_READ_ADR,0);
	for (i=0;i<768;i++)
		*palette++=inbyte(PEL_DATA);
#endif // __WATCOMC__
}

void VI_FadeOut(int start,int end,int red,int green,int blue,int steps)
{
 byte        basep[768];
 signed char px[768], pdx[768], dx[768];
 int         i, j;

 VI_GetPalette(basep);
 memset(dx,0,768);
 for(j=start;j<end;j++)
  {
   pdx[j*3]=(basep[j*3]-red)%steps;
   px[j*3]=(basep[j*3]-red)/steps;
   pdx[j*3+1]=(basep[j*3+1]-green)%steps;
   px[j*3+1]=(basep[j*3+1]-green)/steps;
   pdx[j*3+2]=(basep[j*3+2]-blue)%steps;
   px[j*3+2]=(basep[j*3+2]-blue)/steps;
   }
 start*=3;
 end*=3;
 for (i=0;i<steps;i++)
  {
   for (j=start;j<end;j++)
    {
     basep[j]-=px[j];
     dx[j]+=pdx[j];
     if (dx[j]>=steps)
      {
       dx[j]-=steps;
       --basep[j];
       }
     else if (dx[j]<=-steps)
      {
       dx[j]+=steps;
       ++basep[j];
       }
     }
   Wait(1);
   VI_SetPalette(basep);
   }
 VI_FillPalette(red,green,blue);
 }


void VI_FadeIn(int start,int end,byte *palette,int steps)
{
 byte        basep[768], work[768];
 signed char px[768], pdx[768], dx[768];
 int         i, j;

 VI_GetPalette(basep);
 memset(dx,0,768);
 memset(work,0,768);
 start*=3;
 end*=3;
 for(j=start;j<end;j++)
  {
   pdx[j]=(palette[j]-basep[j])%steps;
   px[j]=(palette[j]-basep[j])/steps;
   }
 for (i=0;i<steps;i++)
  {
   for (j=start;j<end;j++)
    {
     work[j]+=px[j];
     dx[j]+=pdx[j];
     if (dx[j]>=steps)
      {
       dx[j]-=steps;
       ++work[j];
       }
     else if (dx[j]<=-steps)
      {
       dx[j]+=steps;
       --work[j];
       }
     }
   Wait(1);
   VI_SetPalette(work);
   }
 VI_SetPalette(palette);
}

void VI_ColorBorder(int color)
{
#ifdef __WATCOMC__
	if (SC.vrhelmet==1)
		return;

	inbyte(STATUS_REGISTER_1);
	outbyte(ATR_INDEX,ATR_OVERSCAN);
	outbyte(ATR_INDEX,color);
	outbyte(ATR_INDEX,0x20);
#endif // __WATCOMC__
}

void VI_Plot(int x,int y,int color)
{
#ifdef __WATCOMC__
	*(ylookup[y]+x)=color;
#endif // __WATCOMC__
}

void VI_Hlin(int x,int y,int width,int color)
{
#ifdef __WATCOMC__
	memset(ylookup[y]+x,color,(size_t)width);
#endif // __WATCOMC__
}

void VI_Vlin(int x,int y,int height,int color)
{
#ifdef __WATCOMC__
	byte *dest;

	dest=ylookup[y]+x;
	while (height--)
	{
		*dest=color;
		dest+=screenwidth;
	}
#endif // __WATCOMC__
}

void VI_Bar(int x,int y,int width,int height,int color)
{
#ifdef __WATCOMC__
	byte *dest;

	dest=ylookup[y]+x;
	while (height--)
	{
		memset(dest,color,(size_t)width);
		dest+=screenwidth;
	}
#endif // __WATCOMC__
}

void VI_DrawPic(int x,int y,pic_t *pic)
{
	byte *dest, *source;
	int  width, height;

	width = pic->width;
	height = pic->height;
	source = &pic->data;
	dest = ylookup[y] + x;

	while ( height-- )
	{
		memcpy(dest,source,width);
		dest += screenwidth;
		source += width;
	}
}

void VI_DrawMaskedPic(int x, int y, pic_t  *pic)
/* Draws a formatted image to the screen, masked with zero */
{
 byte *dest, *source;
 int  width, height, xcor;

 x -= pic->orgx;
 y -= pic->orgy;
 height=pic->height;
 source=&pic->data;
 while (y<0)
  {
   source+=pic->width;
   height--;
   y++;
   }
 while (height--)
  {
   if (y<screenheight)
    {
     dest=ylookup[y]+x;
     xcor=x;
     width=pic->width;
     while (width--)
      {
       if (xcor>=0 && xcor<=screenwidth-1 && *source) *dest=*source;
       xcor++;
       source++;
       dest++;
       }
     }
   y++;
   }
}

void VI_DrawTransPicToBuffer(int x,int y,pic_t *pic)
/* Draws a transpartent, masked pic to the view buffer */
{
 byte *dest,*source;
 int  width,height;

 x -= pic->orgx;
 y -= pic->orgy;
 height=pic->height;
 source=&pic->data;
 while (y<0)
  {
   source+=pic->width;
   height--;
   y++;
   }
 while (height-->0)
  {
   if (y<screenheight)
    {
     dest=viewylookup[y]+x;
     width=pic->width;
     while (width--)
      {
       if (*source) *dest=*(translookup[*source-1]+*dest);
       source++;
       dest++;
       }
     }
   y++;
   }
}

void VI_DrawMaskedPicToBuffer2(int x,int y,pic_t *pic)
/* Draws a masked pic to the view buffer */
{
 byte *dest, *source, *colormap;
 int  width, height, maplight;

// x-=pic->orgx;
// y-=pic->orgy;
 height=pic->height;
 source=&pic->data;

 wallshadow=mapeffects[player.mapspot];
 if (wallshadow==0)
  {
   maplight=((int)maplights[player.mapspot]<<3)+reallight[player.mapspot];
   if (maplight<0) colormap=zcolormap[0];
    else if (maplight>MAXZLIGHT) colormap=zcolormap[MAXZLIGHT];
    else colormap=zcolormap[maplight];
   }
 else if (wallshadow==1) colormap=colormaps+(wallglow<<8);
 else if (wallshadow==2) colormap=colormaps+(wallflicker1<<8);
 else if (wallshadow==3) colormap=colormaps+(wallflicker2<<8);
 else if (wallshadow==4) colormap=colormaps+(wallflicker3<<8);
 else if (wallshadow>=5 && wallshadow<=8)
  {
   if (wallcycle==wallshadow-5) colormap=colormaps;
   else
    {
     maplight=((int)maplights[player.mapspot]<<3)+reallight[player.mapspot];
     if (maplight<0) colormap=zcolormap[0];
      else if (maplight>MAXZLIGHT) colormap=zcolormap[MAXZLIGHT];
      else colormap=zcolormap[maplight];
     }
   }
 else if (wallshadow==9)
  {
   maplight=((int)maplights[player.mapspot]<<3)+reallight[player.mapspot]+wallflicker4;
   if (maplight<0) colormap=zcolormap[0];
    else if (maplight>MAXZLIGHT) colormap=zcolormap[MAXZLIGHT];
    else colormap=zcolormap[maplight];
   }
 if (height+y>windowHeight)
  height=windowHeight-y;
 while (height-->0)
  {
   dest=viewylookup[y]+x;
   width=pic->width;
   while (width--)
    {
     if (*source) *dest=*(colormap + *(source));
     source++;
     dest++;
     }
   y++;
   }
}

#ifdef _WIN32
void WinError (void)
{
	LPVOID lpMsgBuf;

	FormatMessage( 
		FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM,
		NULL,
		GetLastError(),
		MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), // Default language
		(LPTSTR) &lpMsgBuf,
		0,
		NULL 
	);

	// Display the string.
	MessageBox( NULL, (const char *)lpMsgBuf, "GetLastError", MB_OK|MB_ICONINFORMATION );

	// Free the buffer.
	LocalFree( lpMsgBuf );
}
#endif // _WIN32

void VI_Init(int specialbuffer)
{
#ifdef _WIN32
	HDC				dc;
	int				y;
	int				i;
	int				j;
	BITMAPINFO *	bmi;
	LOGPALETTE *	pal;
	byte *			pal_data;
	DEVMODE dm;

	dc = GetDC(NULL);
	Memory_DC = CreateCompatibleDC(dc);
	ReleaseDC( 0, dc );

	bmi = malloc(sizeof(BITMAPINFO) + sizeof(RGBQUAD) * 256);
	memset(bmi,0,sizeof(BITMAPINFO) + sizeof(RGBQUAD) * 256);

	memset( &dm, 0, sizeof( dm ) );

	dm.dmSize = sizeof( dm );

	dm.dmPelsWidth  = screenwidth;
	dm.dmPelsHeight = screenheight;
	dm.dmFields     = DM_PELSWIDTH | DM_PELSHEIGHT;

	if ( ChangeDisplaySettings( &dm, CDS_FULLSCREEN ) != DISP_CHANGE_SUCCESSFUL )
	{
		WinError();
	}

	bmi->bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
	bmi->bmiHeader.biWidth = screenwidth;   
	bmi->bmiHeader.biHeight = screenheight;    
	bmi->bmiHeader.biPlanes = 1;
	bmi->bmiHeader.biBitCount = 8;
	bmi->bmiHeader.biCompression = BI_RGB;

	for ( i = 0 ; i < 256 ; i++ )
	{
		(WORD)*((WORD*)(bmi->bmiColors) + i) = i;
	}

	pal = malloc(sizeof(LOGPALETTE) + 256 * sizeof(PALETTEENTRY));
	memset(pal,0,sizeof(LOGPALETTE) + 256 * sizeof(PALETTEENTRY));

	pal->palVersion = 0x300;
	pal->palNumEntries = 256;

	pal_data = CA_CacheLump(CA_GetNamedNum("palette"));

	for ( i = 0,j = 0 ; i < 256 ; i++ )
	{
		pal->palPalEntry[i].peRed = pal_data[j++] << 2;
		pal->palPalEntry[i].peGreen = pal_data[j++] << 2;
		pal->palPalEntry[i].peBlue = pal_data[j++] << 2;
		pal->palPalEntry[i].peFlags = PC_NOCOLLAPSE;
	}

	Palette = CreatePalette(pal);
	SelectPalette(dc,Palette,TRUE);
	SelectPalette(Memory_DC,Palette,TRUE);
	RealizePalette(dc);
	RealizePalette(Memory_DC);
	
	free(pal);

	Bitmap = CreateDIBSection(
		Memory_DC,
		bmi,
		DIB_PAL_COLORS, 
		&screen,
		NULL,
		0 );

	StretchDIBits(Memory_DC, 0, 0, bmi->bmiHeader.biWidth, 
     bmi->bmiHeader.biHeight, 0, 0, bmi->bmiHeader.biWidth, 
	 bmi->bmiHeader.biHeight, NULL, bmi, DIB_PAL_COLORS, 
     0);

	free(bmi);

	SelectObject(Memory_DC,Bitmap);

	ReleaseDC(Window_Handle,dc);

	if ( screen == NULL )
		MS_Error("VI_Init: Out of memory for screen");
#else
	int				y;

	if (specialbuffer)
	{
		screen=(byte *)malloc(screenwidth*screenheight);
		if (screen==NULL)
		{
			MS_Error("VI_Init: Out of memory for vrscreen");
		}
	}
	else
	{
		screen=(byte *)SCREEN;
	}
#endif // _WIN32

	for (y=0;y<screenheight;y++)
	{
		ylookup[y]=screen + y*screenwidth;
	}

	transparency=CA_CacheLump(CA_GetNamedNum("TRANSPARENCY"));

	for(y=0;y<255;y++)
	{
		translookup[y]=transparency+256*y;
	}

	VI_SetVGAMode();
}

void RF_BlitView(void)
{
#ifdef _WIN32
	int i = 0;
	int j = screenheight - 1;

	for ( ; i < screenheight ; i++,j-- )
		memcpy(ylookup[i],viewylookup[j],screenwidth);
#endif // _WIN32
}

void VI_BlitView()
{
#ifdef _WIN32
	HDC dc;

	dc = GetDC(Window_Handle);
	BitBlt(dc,0,0,screenwidth,screenheight,Memory_DC,0,0,SRCCOPY);
	ReleaseDC(Window_Handle,dc);
#endif // _WIN32
}

void VI_DrawMaskedPicToBuffer(int x,int y,pic_t *pic)
/* Draws a masked pic to the view buffer */
{
#ifdef _WIN32
	BYTE *	dest;
	BYTE *	source;
	int		width,height,xcor;

	x -= pic->orgx;
	y -= pic->orgy;
	height = pic->height;
	source = &pic->data;
	while (y<0) 
	{
		source += pic->width;
		height--;
	}
	while (height--) 
	{
		if (y<screenheight) 
		{
			dest = viewbuffer + (y * MAX_VIEW_WIDTH + x);     
			xcor = x;
			width = pic->width;
			while (width--) 
			{
				if ( ( xcor >= 0 ) && ( xcor <= screenwidth-1 ) ) 
				{
					if (*source) 
						*dest = *source;
				}
				xcor++;
				source++;
				dest++;
			}
		}
		y++;
	}
#endif // _WIN32
}
