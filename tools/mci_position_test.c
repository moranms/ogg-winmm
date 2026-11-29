/*
 * mci_position_test.c - checks the CD position fixes on Windows.
 *
 * Build (Developer Command Prompt, x86):  cl /W3 mci_position_test.c winmm.lib
 * Run it in a folder that contains the new winmm.dll + winmm.ini and a Music
 * folder with Track02.ogg and Track03.ogg, each at least 12 seconds long.
 * Every line should end in OK. Takes about 20 seconds.
 */
#include <windows.h>
#include <mmsystem.h>
#include <stdio.h>

static MCIDEVICEID dev;
static DWORD t2, t3; /* absolute start of track 2 / 3 in ms */

static DWORD status(DWORD item, DWORD track, DWORD flags)
{
    MCI_STATUS_PARMS p = {0};
    p.dwItem = item; p.dwTrack = track;
    mciSendCommandA(dev, MCI_STATUS, MCI_STATUS_ITEM | flags, (DWORD_PTR)&p);
    return (DWORD)p.dwReturn;
}
static DWORD pos(void) { return status(MCI_STATUS_POSITION, 0, 0); }
static void play(int from_flag, DWORD from, DWORD to)
{
    MCI_PLAY_PARMS p = {0};
    DWORD f = 0;
    if (from_flag) { f |= MCI_FROM; p.dwFrom = from; }
    if (to) { f |= MCI_TO; p.dwTo = to; }
    mciSendCommandA(dev, MCI_PLAY, f, (DWORD_PTR)&p);
}
static void cmd(UINT m) { MCI_GENERIC_PARMS p = {0}; mciSendCommandA(dev, m, 0, (DWORD_PTR)&p); }
static void report(const char *what, long expect_track, long expect_ms)
{
    DWORD a = pos();
    int trk = a >= t3 ? 3 : 2;
    long ms = (long)a - (long)(trk == 3 ? t3 : t2);
    long d = ms - expect_ms;
    printf("%-44s track %d @ %6ld ms  (expect track %ld @ ~%6ld)  %s\n", what, trk, ms, expect_track, expect_ms,
           (trk == expect_track && d > -400 && d < 400) ? "OK" : "<<< MISMATCH");
}

int main(void)
{
    MCI_OPEN_PARMSA op = {0};
    op.lpstrDeviceType = (LPCSTR)MCI_DEVTYPE_CD_AUDIO;
    if (mciSendCommandA(0, MCI_OPEN, MCI_OPEN_TYPE | MCI_OPEN_TYPE_ID, (DWORD_PTR)&op)) { printf("open failed\n"); return 1; }
    dev = op.wDeviceID;
    MCI_SET_PARMS sp = {0}; sp.dwTimeFormat = MCI_FORMAT_MILLISECONDS;
    mciSendCommandA(dev, MCI_SET, MCI_SET_TIME_FORMAT, (DWORD_PTR)&sp);
    t2 = status(MCI_STATUS_POSITION, 2, MCI_TRACK);
    t3 = status(MCI_STATUS_POSITION, 3, MCI_TRACK);
    printf("device %04X, track2 @ %lu ms, track3 @ %lu ms\n", dev, t2, t3);

    /* 1. HoMM2 pattern: play, save position, stop, play from saved, twice */
    play(1, t2, t3);              Sleep(3000); report("play track 2, 3 s", 2, 3000);
    DWORD saved = pos(); cmd(MCI_STOP); Sleep(500);
    report("after STOP (position kept)", 2, 3000);
    play(1, saved, t3);           Sleep(2000); report("resume from saved, +2 s (backdate fix)", 2, 5000);
    saved = pos(); cmd(MCI_STOP);
    play(1, saved, t3);           Sleep(2000); report("second resume from saved, +2 s", 2, 7000);

    /* 2. PAUSE / RESUME / PLAY-as-resume */
    cmd(MCI_PAUSE);               Sleep(1500); report("PAUSE, wait 1.5 s (position frozen)", 2, 7000);
    cmd(MCI_RESUME);              Sleep(1000); report("RESUME, +1 s", 2, 8000);
    cmd(MCI_PAUSE);               Sleep(1000);
    play(0, 0, 0);                Sleep(1000); report("PAUSE, PLAY without FROM, +1 s", 2, 9000);

    /* 3. STOP then PLAY without FROM continues */
    cmd(MCI_STOP);                Sleep(1000);
    play(0, 0, 0);                Sleep(1000); report("STOP, PLAY without FROM, +1 s", 2, 10000);

    /* 4. SEEK (millisecond format) then PLAY without FROM */
    {
        MCI_SEEK_PARMS sk = {0}; sk.dwTo = t3 + 4000;
        mciSendCommandA(dev, MCI_SEEK, MCI_TO, (DWORD_PTR)&sk);
    }
    report("SEEK to track 3 + 4 s", 3, 4000);
    play(0, 0, 0);                Sleep(1000); report("PLAY without FROM after SEEK, +1 s", 3, 5000);

    cmd(MCI_STOP);
    cmd(MCI_CLOSE);
    return 0;
}
