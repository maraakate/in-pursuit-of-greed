/****************************************************************************
*
*                   Digital Sound Interface Kit (DSIK)
*                            Version 2.00
*
*                           by Carlos Hasan
*
* Filename:     timer.c
* Version:      Revision 1.1
*
* Language:     WATCOM C
* Environment:  IBM PC (DOS/4GW)
*
* Description:  Timer interrupt services.
*
* Revision History:
* ----------------
*
* Revision 1.1  94/11/16  10:48:42  chv
* Added VGA vertical retrace synchronization code
*
* Revision 1.0  94/10/28  22:45:47  chv
* Initial revision
*
****************************************************************************/

#ifdef _WIN32
#include <windows.h>
#else
#include <STDLIB.H>
#include <CONIO.H>
#include <DOS.H>
#endif // _WIN32
#include "timer.h"

#ifdef __WATCOMC__
static void (interrupt far *BiosTimer)(void) = NULL;
static long TimerCount, TimerSpeed, TimerSync;
#endif // __WATCOMC__
static void (*UserTimer)(void);
#ifdef _WIN32
UINT	Timer_Event;
#endif // __WIN32

void timerstub1(void)
{
}

static void WaitVR(void)
{
#ifdef __WATCOMC__
	while (inp(0x3da) & 8) ;
	while (!(inp(0x3da) & 8)) ;
#endif // __WATCOMC__
}

static void StartTimer2(void)
{
#ifdef __WATCOMC__
	outp(0x61,inp(0x61) | 0x01);
	outp(0x43,0xb4);
	outp(0x42,0x00);
	outp(0x42,0x00);
#endif // __WATCOMC__
}

static int ReadTimer2(void)
{
#ifdef __WATCOMC__
	int n;

	outp(0x43,0xb0);
	n = inp(0x42);
	n += inp(0x42) << 8;
	return 0x10000L - n;
#endif // __WATCOMC__
}

static int GetSyncTicks(void)
{
#ifdef __WATCOMC__
	int n,Ticks,Delta;

	for (n = 0; n < 16; n++)
	{
		_disable();
		WaitVR();
		StartTimer2();
		WaitVR();
		Ticks = Delta = ReadTimer2();
		WaitVR();
		StartTimer2();
		WaitVR();
		Delta -= ReadTimer2();
		_enable();
		if (Delta >= -64 && Delta <= +64)
			return Ticks;
	}
	return TICKS(70);
#else
	return 0;
#endif // __WATCOMC__
}

#ifdef _WIN32
void CALLBACK TimerHandler(UINT uTimerID, UINT uMsg, DWORD dwUser, DWORD dw1, DWORD dw2)
{
	(*UserTimer)();
}
#else
static void interrupt TimerHandler(void)
{
    static int TimerSem = 0;
    if (TimerSem)
	{
        outp(0x20,0x20);
    }
    else
	{
        TimerSem++;
        if (TimerSync)
		{
            WaitVR();
            outp(0x43,0x30);
            outp(0x40,TimerSpeed & 0xff);
            outp(0x40,TimerSpeed >> 8);
        }
        (*UserTimer)();
        if ((TimerCount += TimerSpeed) >= 0x10000)
		{
            TimerCount -= 0x10000;
            (*BiosTimer)();
        }
        else
		{
            outp(0x20,0x20);
        }
        TimerSem--;
    }
}
#endif // _WIN32

static void IdleTimer(void)
{
}

void dInitTimer(void)
{
#ifdef __WATCOMC__
	if (!BiosTimer)
	{
		UserTimer = IdleTimer;
		BiosTimer = _dos_getvect(0x08);
		_dos_setvect(0x08,TimerHandler);
		dSetTimerSpeed(0x10000);
	}
#endif // __WATCOMC__
}

void dDoneTimer(void)
{
#ifdef _WIN32
		timeKillEvent(Timer_Event);
#else
#ifdef __WATCOMC__
	if (BiosTimer)
	{
		dSetTimerSpeed(0x10000);
		_dos_setvect(0x08,BiosTimer);
		BiosTimer = NULL;
	}
#endif // __WATCOMC__
#endif // _WIN32
}

void dSetTimerSpeed(int Speed)
{
#ifdef __WATCOMC__
	if (BiosTimer)
	{
		TimerSync = !(TimerSpeed = Speed);
		if (TimerSync)
		{
			TimerSpeed = GetSyncTicks() - 1024;
			outp(0x43,0x30);
		}
		else
		{
			outp(0x43,0x36);
		}
		outp(0x40,TimerSpeed & 0xff);
		outp(0x40,TimerSpeed >> 8);
	}
#endif // __WATCOMC__
}

void dStartTimer(TimerProc Timer, int Speed)
{
#ifdef _WIN32
	UserTimer = Timer;
	Timer_Event = timeSetEvent(1000 / Speed,10,TimerHandler,0,TIME_PERIODIC);
#else
#ifdef __WATCOMC__
	if (BiosTimer)
	{
		UserTimer = Timer;
		dSetTimerSpeed(Speed);
	}
#endif // __WATCOMC__
#endif // _WIN32
}

void dStopTimer(void)
{
#ifdef __WATCOMC__
	if (BiosTimer)
	{
		UserTimer = IdleTimer;
		dSetTimerSpeed(0x10000);
	}
#endif // __WATCOMC__
}

void timerstub2(void)
{
}
