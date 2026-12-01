//
// Copyright(C) 1993-1996 Id Software, Inc.
// Copyright(C) 2005-2014 Simon Howard
// Copyright(C) 2021-2022 Graham Sanderson
// Copyright(C) 2026 RadianceX (modified for micro-doom)
//
// This program is free software; you can redistribute it and/or
// modify it under the terms of the GNU General Public License
// as published by the Free Software Foundation; either version 2
// of the License, or (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// DESCRIPTION:
//	DOOM main program (D_DoomMain) and game loop (D_DoomLoop),
//	plus functions to determine game mode (shareware, registered),
//	parse command line parameters, configure game parameters (turbo),
//	and call the startup functions.
//

/**
 * @file
 * @brief Doom main program and game loop.
 */

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "config.h"
#include "deh_main.h"
#include "doomdef.h"
#include "doomstat.h"

#include "dstrings.h"
#include "sounds.h"

#include "d_iwad.h"

#include "z_zone.h"
#include "w_main.h"
#include "w_wad.h"
#include "s_sound.h"
#include "v_diskicon.h"
#include "v_video.h"

#include "f_finale.h"
#include "f_wipe.h"

#include "m_argv.h"
#include "m_config.h"
#include "m_controls.h"
#include "m_misc.h"
#include "m_menu.h"
#include "p_saveg.h"

#include "i_endoom.h"
#include "i_input.h"
#include "i_joystick.h"
#include "i_system.h"
#include "i_timer.h"
#include "i_video.h"

#include "g_game.h"

#include "hu_stuff.h"
#include "wi_stuff.h"
#include "st_stuff.h"
#include "am_map.h"
#include "net_client.h"
#include "net_dedicated.h"
#include "net_query.h"

#include "p_setup.h"
#include "r_local.h"
#include "statdump.h"

#if PICO_DOOM
#include "picodoom.h"
#endif

#include "d_main.h"
#include "i_perf.h"
#if PICO_BUILD
#include "i_picosound.h"
#if USB_SUPPORT
#include "tusb.h"
#endif
#endif
//
// D-DoomLoop()
// Not a globally visible function,
//  just included for source reference,
//  called by D_DoomMain, never exits.
// Manages timing and IO,
//  calls all ?_Responder, ?_Ticker, and ?_Drawer,
//  calls I_GetTime, I_StartFrame, and I_StartTic
//
void D_DoomLoop(void);

// Location where savegames are stored

#if !NO_FILE_ACCESS
char *savegamedir;

// location of IWAD and WAD files

char *iwadfile;
#endif

boolean devparm;     // started game with -devparm
boolean nomonsters;  // checkparm of -nomonsters
boolean respawnparm; // checkparm of -respawn
boolean fastparm;    // checkparm of -fast

// extern int soundVolume;
// extern  int	sfxVolume;
// extern  int	musicVolume;

skill_t startskill;
isb_int8_t startepisode;
isb_int8_t startmap;
boolean autostart;
isb_int8_t startloadgame;

boolean advancedemo;

// Store demo, do not accept any inputs
boolean storedemo;

// If true, the main game loop has started.
boolean main_loop_started = false;

#if !USE_MEMMAP_ONLY
char wadfile[1024]; // primary wad file
#endif
char mapdir[1024]; // directory of development maps

isb_int8_t show_endoom = 1;
#define show_diskicon 0

void D_ConnectNetGame(void);
void D_CheckNetGame(void);

//
// D_ProcessEvents
// Send all the events of the given timestamp down the responder chain
//
void D_ProcessEvents(void)
{
    event_t *ev;

    // IF STORE DEMO, DO NOT ACCEPT INPUT
    if (storedemo)
        return;

    while ((ev = D_PopEvent()) != NULL)
    {
        if (M_Responder(ev))
            continue; // menu ate the event
        G_Responder(ev);
    }
}

//
// D_Display
//  draw current display, possibly wiping it from the previous
//

// wipegamestate can be set to -1 to force a wipe on the next draw
gamestate_t wipegamestate = GS_DEMOSCREEN;
extern boolean setsizeneeded;
extern isb_int8_t showMessages;
void R_ExecuteSetViewSize(void);

boolean D_Display(void)
{
#if PICO_DOOM
    pd_begin_frame();
#endif

    static gamestate_t oldgamestate = -1;
    boolean wipe;

    // save the current screen if about to wipe
    if (gamestate != wipegamestate)
    {
        wipe = true;
    }
    else
        wipe = false;

    // we only redraw briefly during wipe
    if (!wipestate || wipestate == WIPESTATE_REDRAW1)
    {
        if (gamestate == GS_LEVEL && gametic)
            HU_Erase();

#if !PD_COLUMNS
        // do buffered drawing
        switch (gamestate)
        {
        case GS_LEVEL:
            if (!gametic)
                break;
            if (automapactive)
                AM_Drawer();
            if (wipe || (viewheight != SCREENHEIGHT && fullscreen))
                redrawsbar = true;
            if (inhelpscreensstate && !inhelpscreens)
                redrawsbar = true; // just put away the help screen
            ST_Drawer(viewheight == SCREENHEIGHT, redrawsbar);
            fullscreen = viewheight == SCREENHEIGHT;
            break;

        case GS_INTERMISSION:
#if !NO_USE_WI
            WI_Drawer();
#endif
            break;

        case GS_FINALE:
            F_Drawer();
            break;

        case GS_DEMOSCREEN:
            D_PageDrawer();
            break;
        }
#endif

        // draw buffered stuff to screen
        I_UpdateNoBlit();

        // draw the view directly
        // not sure what the reason for not drawing when gametic == 0 (i.e. the first frame of the
        // game), however it means we don't draw anything in a network game until the sync is done,
        // which screws up what we see during the wipe. I haven't seen any downside to doing the
        // drawing.
        if (gamestate == GS_LEVEL && !automapactive)
            R_RenderPlayerView(&players[displayplayer]);

        // clean up border stuff
        if (gamestate != oldgamestate && gamestate != GS_LEVEL)
        {
#if !USE_WHD
            I_SetPalette(W_CacheLumpName(DEH_String("PLAYPAL"), PU_CACHE));
#else
            I_SetPaletteNum(0);
#endif
        }

        // see if the border needs to be initially drawn
        if (gamestate == GS_LEVEL && oldgamestate != GS_LEVEL)
        {
#if !NO_RDRAW
            R_FillBackScreen(); // draw the pattern into the back screen
#endif
        }

        if (testcontrols)
        {
            // Box showing current mouse speed
#if !NO_USE_MOUSE
            V_DrawMouseSpeedBox(testcontrols_mousespeed);
#endif
        }

        oldgamestate = wipegamestate = gamestate;

        // draw pause pic
        if (paused)
        {
            int y;
            if (automapactive)
                y = 4;
            else
                y = viewwindowy + 4;
            V_DrawPatchDirect(viewwindowx + (scaledviewwidth - 68) / 2, y,
                              VPATCH_HANDLE(VPATCH_NAME(M_PAUSE)));
        }
    } // end of check of wipe state

#if PICO_DOOM
    pd_end_frame(wipe);
#else

    // menus go directly to the screen
    M_Drawer(); // menu is drawn even on top of everything
#endif
    NetUpdate(); // send out any new accumulation

    return wipe;
}

static void EnableLoadingDisk(void)
{
    const char *disk_lump_name;

    if (show_diskicon)
    {
        if (M_CheckParm("-cdrom") > 0)
        {
            disk_lump_name = DEH_String("STCDROM");
        }
        else
        {
            disk_lump_name = DEH_String("STDISK");
        }

        V_EnableLoadingDisk(disk_lump_name, SCREENWIDTH - LOADING_DISK_W,
                            SCREENHEIGHT - LOADING_DISK_H);
    }
}

//
// Add configuration file variable bindings.
//

void D_BindVariables(void)
{

    M_ApplyPlatformDefaults();

    I_BindInputVariables();
    I_BindVideoVariables();
#if !NO_USE_JOYSTICK
    I_BindJoystickVariables();
#endif
    I_BindSoundVariables();

    M_BindBaseControls();
    M_BindWeaponControls();
    M_BindMapControls();
    M_BindMenuControls();
    M_BindChatControls(MAXPLAYERS);

    key_multi_msgplayer[0] = HUSTR_KEYGREEN;
    key_multi_msgplayer[1] = HUSTR_KEYINDIGO;
    key_multi_msgplayer[2] = HUSTR_KEYBROWN;
    key_multi_msgplayer[3] = HUSTR_KEYRED;

#if !NO_USE_NET
    NET_BindVariables();
#endif

    M_BindIntISB8Variable("mouse_sensitivity", &mouseSensitivity);
    M_BindIntVariable("sfx_volume", &sfxVolume);
    M_BindIntVariable("music_volume", &musicVolume);
    M_BindIntISB8Variable("show_messages", &showMessages);
    M_BindIntISB8Variable("screenblocks", &screenblocks);
    M_BindIntISB8Variable("detaillevel", &detailLevel);
    M_BindIntVariable("snd_channels", &snd_channels);
    M_BindIntISB8Variable("vanilla_savegame_limit", &vanilla_savegame_limit);
    M_BindIntISB8Variable("vanilla_demo_limit", &vanilla_demo_limit);
    M_BindIntISB8Variable("show_endoom", &show_endoom);
}

//
// D_GrabMouseCallback
//
// Called to determine whether to grab the mouse pointer
//

boolean D_GrabMouseCallback(void)
{
    // Drone players don't need mouse focus

    if (drone)
        return false;

    // when menu is active or game is paused, release the mouse

    if (menuactive || paused)
        return false;

    // only grab mouse when playing levels (but not demos)

    return (gamestate == GS_LEVEL) && !demoplayback && !advancedemo;
}

//
//  D_RunFrame
//
void D_RunFrame()
{

    I_PerfFrameMark();

    // frame syncronous IO operations
    I_StartFrame();

    I_PerfBegin(PERF_TICS);
    TryRunTics(); // will run at least one tic
    I_PerfEnd(PERF_TICS);

    S_UpdateSounds(players[consoleplayer].mo); // move positional sounds

    // Update display, next frame, with current state if no profiling is on
    if (screenvisible && !nodrawers)
    {
#if defined(MICRO_DOOM)
        I_PerfBegin(PERF_RENDER);
        D_Display();
        I_PerfEnd(PERF_RENDER);
        wipestate = WIPESTATE_NONE;
        I_FinishUpdate();
#else
        do
        {
            D_Display();
        } while (wipestate);
#endif
    }
}

//
//  D_DoomLoop
//
void D_DoomLoop(void)
{
    if (gamevariant == bfgedition && (demorecording || (gameaction == ga_playdemo) || netgame))
    {
        printf(" WARNING: You are playing using one of the Doom Classic\n"
               " IWAD files shipped with the Doom 3: BFG Edition. These are\n"
               " known to be incompatible with the regular IWAD files and\n"
               " may cause demos and network games to get out of sync.\n");
    }

#if !NO_DEMO_RECORDING
    if (demorecording)
        G_BeginRecording();
#endif

    main_loop_started = true;

    I_SetWindowTitle(gamedescription);
    I_GraphicsCheckCommandLine();
#if !NO_USE_MOUSE
    I_SetGrabMouseCallback(D_GrabMouseCallback);
#endif
    I_InitGraphics();
#if USB_SUPPORT
    printf("Sleeping 2s for USB devices\n"); // TinyUSB still grinds to a halt during
                                             // connect/disconnect
    absolute_time_t end_time = make_timeout_time_ms(2000);
    do
    {
        tuh_task();
    } while (!time_reached(end_time));
#endif
    EnableLoadingDisk();

    TryRunTics();

    V_RestoreBuffer();
    R_ExecuteSetViewSize();

    D_StartGameLoop();

    if (testcontrols)
    {
        wipegamestate = gamestate;
    }

    while (1)
    {
        D_RunFrame();
#if PICO_DOOM_INFO
        static uint8_t x = 0;
        if (!++x)
        {
            printf("free zone memory: 0x%x\n", Z_FreeMemory());
        }
#endif
    }
}

//
//  DEMO LOOP
//
int demosequence;
int pagetic;
const char *pagename;

//
// D_PageTicker
// Handles timing for warped projection
//
void D_PageTicker(void)
{
    if (--pagetic < 0)
        D_AdvanceDemo();
}

//
// D_PageDrawer
//
void D_PageDrawer(void)
{
}

//
// D_AdvanceDemo
// Called after each demo or intro demosequence finishes
//
void D_AdvanceDemo(void)
{
    advancedemo = true;
}

//
// This cycles through the demo sequences.
// FIXME - version dependend demo numbers?
//
void D_DoAdvanceDemo(void)
{
    players[consoleplayer].playerstate = PST_LIVE; // not reborn
    advancedemo = false;
    usergame = false; // no save / end game here
    paused = false;
    gameaction = ga_nothing;

    // dont want to preserver above^
    if (gameversion == exe_ultimate)
        demosequence = (demosequence + 1) % 7;
    else
        demosequence = (demosequence + 1) % 6;

    switch (demosequence)
    {
    case 0:
        if (gamemode == commercial)
            pagetic = TICRATE * 11;
        else
            pagetic = 170;
        gamestate = GS_DEMOSCREEN;
        pagename = DEH_String("TITLEPIC");
        if (gamemode == commercial)
            S_StartMusic(mus_dm2ttl);
        else
            S_StartMusic(mus_intro);
        break;
    case 1:
        G_DeferedPlayDemo(DEH_String("demo1"));
        break;
    case 2:
        pagetic = 200;
        gamestate = GS_DEMOSCREEN;
        pagename = DEH_String("CREDIT");
        break;
    case 3:
        G_DeferedPlayDemo(DEH_String("demo2"));
        break;
    case 4:
        gamestate = GS_DEMOSCREEN;
        if (gamemode == commercial)
        {
            pagetic = TICRATE * 11;
            pagename = DEH_String("TITLEPIC");
            S_StartMusic(mus_dm2ttl);
        }
        else
        {
            pagetic = 200;

            if (gameversion >= exe_ultimate)
                pagename = DEH_String("CREDIT");
            else
                pagename = DEH_String("HELP2");
        }
        break;
    case 5:
        G_DeferedPlayDemo(DEH_String("demo3"));
        break;
        // THE DEFINITIVE DOOM Special Edition demo
    case 6:
        G_DeferedPlayDemo(DEH_String("demo4"));
        break;
    }

    // The Doom 3: BFG Edition version of doom2.wad does not have a
    // TITLETPIC lump. Use INTERPIC instead as a workaround.
    if (gamevariant == bfgedition && !strcasecmp(pagename, "TITLEPIC") &&
        W_CheckNumForName("titlepic") < 0)
    {
        pagename = DEH_String("INTERPIC");
    }
}

//
// D_StartTitle
//
void D_StartTitle(void)
{
    gameaction = ga_nothing;
    demosequence = -1;
    D_AdvanceDemo();
}

// Strings for dehacked replacements of the startup banner
//
// These are from the original source: some of them are perhaps
// not used in any dehacked patches

//
// Get game name: if the startup banner has been replaced, use that.
// Otherwise, use the name given
//

static char *GetGameName(char *gamename)
{
    return gamename;
}

//
// Find out what version of Doom is playing.
//

void D_IdentifyVersion(void)
{
    // gamemission is set up by the D_FindIWAD function.  But if
    // we specify '-iwad', we have to identify using
    // IdentifyIWADByName.  However, if the iwad does not match
    // any known IWAD name, we may have a dilemma.  Try to
    // identify by its contents.

    if (gamemission == mission_none)
    {
        if (W_CheckNumForName("MAP01") >= 0)
        {
            gamemission = doom2;
        }
        else if (W_CheckNumForName("E1M1") >= 0)
        {
            gamemission = doom;
        }

        if (gamemission == mission_none)
        {
            // Still no idea.  I don't think this is going to work.

            I_Error("Unknown or invalid IWAD file.");
        }
    }
#if !DEMO1_ONLY
    // Make sure gamemode is set up correctly

    if (logical_gamemission == doom)
    {
        // Doom 1.  But which version?

        if (W_CheckNumForName("E4M1") > 0)
        {
            // Ultimate Doom

            gamemode = retail;
        }
        else if (W_CheckNumForName("E3M1") > 0)
        {
            gamemode = registered;
        }
        else
        {
            gamemode = shareware;
        }
    }
    else
    {
        int p;

        // Doom 2 of some kind.
        gamemode = commercial;

        // We can manually override the gamemission that we got from the
        // IWAD detection code. This allows us to eg. play Plutonia 2
        // with Freedoom and get the right level names.

        //!
        // @category compat
        // @arg <pack>
        //
        // Explicitly specify a Doom II "mission pack" to run as, instead of
        // detecting it based on the filename. Valid values are: "doom2",
        // "tnt" and "plutonia".
        //
#if !NO_USE_ARGS
        p = M_CheckParmWithArgs("-pack", 1);
        if (p > 0)
        {
            SetMissionForPackName(myargv[p + 1]);
        }
#endif
    }
#endif
}

// Set the gamedescription string

void D_SetGameDescription(void)
{

#if !DEMO1_ONLY
    gamedescription = "Unknown";
    if (logical_gamemission == doom)
    {
        // Doom 1.  But which version?

        if (gamevariant == freedoom)
        {
            gamedescription = GetGameName("Freedoom: Phase 1");
        }
        else if (gamemode == retail)
        {
            // Ultimate Doom

            gamedescription = GetGameName("The Ultimate DOOM");
        }
        else if (gamemode == registered)
        {
            gamedescription = GetGameName("DOOM Registered");
        }
        else if (gamemode == shareware)
        {
            gamedescription = GetGameName("DOOM Shareware");
        }
    }
    else
    {
        // Doom 2 of some kind.  But which mission?

        if (gamevariant == freedm)
        {
            gamedescription = GetGameName("FreeDM");
        }
        else if (gamevariant == freedoom)
        {
            gamedescription = GetGameName("Freedoom: Phase 2");
        }
        else if (logical_gamemission == doom2)
        {
            gamedescription = GetGameName("DOOM 2: Hell on Earth");
        }
        else if (logical_gamemission == pack_plut)
        {
            gamedescription = GetGameName("DOOM 2: Plutonia Experiment");
        }
        else if (logical_gamemission == pack_tnt)
        {
            gamedescription = GetGameName("DOOM 2: TNT - Evilution");
        }
    }
#else
    gamedescription = GetGameName("DOOM Shareware");
#endif
}

//      print title for every printed line
char title[128];

static boolean D_AddFile(const char *filename)
{
    wad_file_t *handle;

    handle = W_AddFile(filename);

    return handle != NULL;
}

// Copyright message banners
// Some dehacked mods replace these.  These are only displayed if they are
// replaced by dehacked.

// Prints a message only if it has been modified by dehacked.

void PrintDehackedBanners(void)
{
}

static struct
{
    const char *description;
    const char *cmdline;
    GameVersion_t version;
} gameversions[] = {
    {"Doom 1.666", "1.666", exe_doom_1_666},

    {"Doom 1.7/1.7a", "1.7", exe_doom_1_7},
    {"Doom 1.8", "1.8", exe_doom_1_8},
    {"Doom 1.9", "1.9", exe_doom_1_9},
#if !DOOM_ONLY
    {"Hacx", "hacx", exe_hacx},
#endif
    {"Ultimate Doom", "ultimate", exe_ultimate},
    {"Final Doom", "final", exe_final},
    {"Final Doom (alt)", "final2", exe_final2},
#if !DOOM_ONLY
    {"Chex Quest", "chex", exe_chex},
#endif
    {NULL, NULL, 0},
};

// Initialize the game version

static void InitGameVersion(void)
{
    should_be_const byte *demolump;
    char demolumpname[6];
    int demoversion;
    int i;
    boolean status;

    //!
    // @arg <version>
    // @category compat
    //
    // Emulate a specific version of Doom.  Valid values are "1.666",
    // "1.7", "1.8", "1.9", "ultimate", "final", "final2", "hacx" and
    // "chex".
    //

#if !NO_USE_ARGS
    p = M_CheckParmWithArgs("-gameversion", 1);

    if (p)
    {
        for (i = 0; gameversions[i].description != NULL; ++i)
        {
            if (!strcmp(myargv[p + 1], gameversions[i].cmdline))
            {
                gameversion = gameversions[i].version;
                break;
            }
        }

        if (gameversions[i].description == NULL)
        {
            printf("Supported game versions:\n");

            for (i = 0; gameversions[i].description != NULL; ++i)
            {
                printf("\t%s (%s)\n", gameversions[i].cmdline, gameversions[i].description);
            }

            I_Error("Unknown game version '%s'", myargv[p + 1]);
        }
    }
    else
#endif
    {
        // Determine automatically
        if (gamemission_is_chex(gamemission))
        {
            // chex.exe - identified by iwad filename
#if !DOOM_ONLY
            gameversion = exe_chex;
#endif
        }
        else if (gamemission_is_hacx(gamemission))
        {
            // hacx.exe: identified by iwad filename
#if !DOOM_ONLY
            gameversion = exe_hacx;
#endif
        }
        else if (gamemode == shareware || gamemode == registered ||
                 (gamemode == commercial && gamemission == doom2))
        {
            // original
            gameversion = exe_doom_1_9;

            // Detect version from demo lump
            for (i = 1; i <= 3; ++i)
            {
                M_snprintf(demolumpname, 6, "demo%i", i);
                if (W_CheckNumForName(demolumpname) > 0)
                {
                    demolump = W_CacheLumpName(demolumpname, PU_STATIC);
                    demoversion = demolump[0];
                    W_ReleaseLumpName(demolumpname);
                    status = true;
                    switch (demoversion)
                    {
                    case 106:
                        gameversion = exe_doom_1_666;
                        break;
                    case 107:
                        gameversion = exe_doom_1_7;
                        break;
                    case 108:
                        gameversion = exe_doom_1_8;
                        break;
                    case 109:
                        gameversion = exe_doom_1_9;
                        break;
                    default:
                        status = false;
                        break;
                    }
                    if (status)
                    {
                        break;
                    }
                }
            }
        }
        else if (gamemode == retail)
        {
            gameversion = exe_ultimate;
        }
        else if (gamemode == commercial)
        {
            // Final Doom: tnt or plutonia
            // Defaults to emulating the first Final Doom executable,
            // which has the crash in the demo loop; however, having
            // this as the default should mean that it plays back
            // most demos correctly.

            gameversion = exe_final;
        }
    }

    // The original exe does not support retail - 4th episode not supported

#if !DEMO1_ONLY
    if (gameversion < exe_ultimate && gamemode == retail)
    {
        gamemode = registered;
    }
#endif

    // EXEs prior to the Final Doom exes do not support Final Doom.

    if (gameversion < exe_final && gamemode == commercial &&
        (gamemission == pack_tnt || gamemission == pack_plut))
    {
        gamemission = doom2;
    }
}

void PrintGameVersion(void)
{
    int i;

    for (i = 0; gameversions[i].description != NULL; ++i)
    {
        if (gameversions[i].version == gameversion)
        {
            printf("Emulating the behavior of the "
                   "'%s' executable.\n",
                   gameversions[i].description);
            break;
        }
    }
}

// Function called at exit to display the ENDOOM screen

#if !NO_USE_ENDDOOM
void D_Endoom(void)
{
    should_be_const byte *endoom;

    endoom = W_CacheLumpName(DEH_String("ENDOOM"), PU_STATIC);

    I_Endoom(endoom);
}
#endif

#if !NO_DEMO_RECORDING || !PICO_NO_TIMING_DEMO
static void G_CheckDemoStatusAtExit(void)
{
    G_CheckDemoStatus();
}
#endif

//
// D_DoomMain
//
void D_DoomMain(void)
{
    int p;

//    for(uint i=0;i<2048;i++) {
//        if (_finesine[i] + _finesine[i + 4096] != 0 ||
//                _finesine[i] + _finesine[8191 - i] != 0 ||
//                _finesine[i] - _finesine[i + 8192] !=0) {
//            printf("%d %08x %d %d %d\n", i, _finesine[i], _finesine[i] + _finesine[i + 4096],
//                   _finesine[i] + _finesine[8191 - i], _finesine[i] - _finesine[i + 8192]);
//        }
//    }
#if !NO_USE_ENDDOOM && !PICO_DOOM
    I_AtExit(D_Endoom, false);
#endif

    // print banner

    I_PrintBanner(PACKAGE_STRING);

    DEH_printf("Z_Init: Init zone memory allocation daemon. \n");
    Z_Init();

#if !NO_USE_NET
    //!
    // @category net
    //
    // Start a dedicated server, routing packets but not participating
    // in the game itself.
    //

    if (M_CheckParm("-dedicated") > 0)
    {
        printf("Dedicated server mode.\n");
        NET_DedicatedServer();

        // Never returns
    }

    //!
    // @category net
    //
    // Query the Internet master server for a global list of active
    // servers.
    //

    if (M_CheckParm("-search"))
    {
        NET_MasterQuery();
        exit(0);
    }

    //!
    // @arg <address>
    // @category net
    //
    // Query the status of the server running on the given IP
    // address.
    //

    p = M_CheckParmWithArgs("-query", 1);

    if (p)
    {
        NET_QueryAddress(myargv[p + 1]);
        exit(0);
    }

    //!
    // @category net
    //
    // Search the local LAN for running servers.
    //

    if (M_CheckParm("-localsearch"))
    {
        NET_LANQuery();
        exit(0);
    }
#endif
    //!
    // @category game
    // @vanilla
    //
    // Disable monsters.
    //

#if !NO_USE_ARGS
    nomonsters = M_CheckParm("-nomonsters");
#endif
    //!
    // @category game
    // @vanilla
    //
    // Monsters respawn after being killed.
    //

#if !NO_USE_ARGS
    respawnparm = M_CheckParm("-respawn");
#endif

    //!
    // @category game
    // @vanilla
    //
    // Monsters move faster.
    //

#if !NO_USE_ARGS
    fastparm = M_CheckParm("-fast");
#endif

    //!
    // @vanilla
    //
    // Developer mode. F1 saves a screenshot in the current working
    // directory.
    //

#if !NO_USE_ARGS
    devparm = M_CheckParm("-devparm");

    I_DisplayFPSDots(devparm);
#endif

    //!
    // @category net
    // @vanilla
    //
    // Start a deathmatch game.
    //

#if !NO_USE_ARGS
    if (M_CheckParm("-deathmatch"))
        deathmatch = 1;
#endif
        //!
        // @category net
        // @vanilla
        //
        // Start a deathmatch 2.0 game.  Weapons do not stay in place and
        // all items respawn after 30 seconds.
        //

#if !NO_USE_ARGS
    if (M_CheckParm("-altdeath"))
        deathmatch = 2;

    if (devparm)
        DEH_printf(D_DEVSTR);
#endif

        // find which dir to use for config files

#ifdef _WIN32

    //!
    // @category obscure
    // @platform windows
    // @vanilla
    //
    // Save configuration data and savegames in c:\doomdata,
    // allowing play from CD.
    //

    if (M_ParmExists("-cdrom"))
    {
        printf(D_CDROM);

        M_SetConfigDir("c:\\doomdata\\");
    }
    else
#endif
    {
        // Auto-detect the configuration dir.

        M_SetConfigDir(NULL);
    }

    //!
    // @category game
    // @arg <x>
    // @vanilla
    //
    // Turbo mode.  The player's speed is multiplied by x%.  If unspecified,
    // x defaults to 200.  Values are rounded up to 10 and down to 400.
    //

#if !NO_USE_ARGS
    if ((p = M_CheckParm("-turbo")))
    {
        int scale = 200;
        extern int forwardmove[2];
        extern int sidemove[2];

        if (p < myargc - 1)
            scale = atoi(myargv[p + 1]);
        if (scale < 10)
            scale = 10;
        if (scale > 400)
            scale = 400;
        DEH_printf("turbo scale: %i%%\n", scale);
        forwardmove[0] = forwardmove[0] * scale / 100;
        forwardmove[1] = forwardmove[1] * scale / 100;
        sidemove[0] = sidemove[0] * scale / 100;
        sidemove[1] = sidemove[1] * scale / 100;
    }
#endif

    V_Init();

    // Load configuration files before initialising other subsystems.
    DEH_printf("M_LoadDefaults: Load system defaults.\n");
    M_SetConfigFilenames("default.cfg", PROGRAM_PREFIX "doom.cfg");
    D_BindVariables();
    M_LoadDefaults();

#if !NO_USE_SAVE_CONFIG
    // Save configuration at exit.
    I_AtExit(M_SaveDefaults, false);
#endif

    DEH_printf("W_Init: Init WADfiles.\n");
    D_AddFile("");

    gamemission = IdentifyIWADByName(whdheader->name);

    // Now that we've loaded the IWAD, we can figure out what gamemission
    // we're playing and which version of Vanilla Doom we need to emulate.
    D_IdentifyVersion();
    InitGameVersion();

    // Check which IWAD variant we are using.

#if !DEMO1_ONLY
    if (W_CheckNumForName("FREEDOOM") >= 0)
    {
        if (W_CheckNumForName("FREEDM") >= 0)
        {
            gamevariant = freedm;
        }
        else
        {
            gamevariant = freedoom;
        }
    }
    else if (W_CheckNumForName("DMENUPIC") >= 0)
    {
        gamevariant = bfgedition;
    }
#endif

    // Doom 3: BFG Edition includes modified versions of the classic
    // IWADs which can be identified by an additional DMENUPIC lump.
    // Furthermore, the M_GDHIGH lumps have been modified in a way that
    // makes them incompatible to Vanilla Doom and the modified version
    // of doom2.wad is missing the TITLEPIC lump.
    // We specifically check for DMENUPIC here, before PWADs have been
    // loaded which could probably include a lump of that name.

#if !USE_SINGLE_IWAD
    //!
    // @category mod
    //
    // Disable auto-loading of .wad and .deh files.
    //
    if (!M_ParmExists("-noautoload") && gamemode != shareware)
    {
        char *autoload_dir;
        autoload_dir = M_GetAutoloadDir(D_SaveGameIWADName(gamemission));
        DEH_AutoLoadPatches(autoload_dir);
        W_AutoLoadWADs(autoload_dir);
        free(autoload_dir);
    }
#endif

    // Debug:
    //    W_PrintDirectory();

    //!
    // @arg <demo>
    // @category demo
    // @vanilla
    //
    // Play back the demo named demo.lmp.
    //

#if !NO_USE_ARGS && !USE_MEMORY_WAD
    p = M_CheckParmWithArgs("-playdemo", 1);

    if (!p)
    {
        //!
        // @arg <demo>
        // @category demo
        // @vanilla
        //
        // Play back the demo named demo.lmp, determining the framerate
        // of the screen.
        //
        p = M_CheckParmWithArgs("-timedemo", 1);
    }

    if (p)
    {
        char *uc_filename = strdup(myargv[p + 1]);
        M_ForceUppercase(uc_filename);

        // With Vanilla you have to specify the file without extension,
        // but make that optional.
        if (M_StringEndsWith(uc_filename, ".LMP"))
        {
            M_StringCopy(file, myargv[p + 1], sizeof(file));
        }
        else
        {
            DEH_snprintf(file, sizeof(file), "%s.lmp", myargv[p + 1]);
        }

        free(uc_filename);

        if (D_AddFile(file))
        {
            M_StringCopy(demolumpname, lumpinfo[numlumps - 1]->name, sizeof(demolumpname));
        }
        else
        {
            // If file failed to load, still continue trying to play
            // the demo in the same way as Vanilla Doom.  This makes
            // tricks like "-playdemo demo1" possible.

            M_StringCopy(demolumpname, myargv[p + 1], sizeof(demolumpname));
        }

        printf("Playing demo %s.\n", file);
    }
#endif

#if !NO_DEMO_RECORDING || !PICO_NO_TIMING_DEMO
    I_AtExit(G_CheckDemoStatusAtExit, true);
#endif

#if !USE_WHD
    // Generate the WAD hash table.  Speed things up a bit.
    W_GenerateHashTable();
#endif

    // Load DEHACKED lumps from WAD files - but only if we give the right
    // command line parameter.

    // Set the gamedescription string. This is only possible now that
    // we've finished loading Dehacked patches.
    D_SetGameDescription();

#if !NO_USE_SAVE && !NO_FILE_ACCESS
    savegamedir = "./";
#endif
    // Check for -file in shareware
    if (modifiedgame && (gamevariant != freedoom))
    {
        // These are the lumps that will be checked in IWAD,
        // if any one is not present, execution will be aborted.
        char name[23][8] = {"e2m1",   "e2m2",   "e2m3",   "e2m4",   "e2m5",    "e2m6",
                            "e2m7",   "e2m8",   "e2m9",   "e3m1",   "e3m3",    "e3m3",
                            "e3m4",   "e3m5",   "e3m6",   "e3m7",   "e3m8",    "e3m9",
                            "dphoof", "bfgga0", "heada1", "cybra1", "spida1d1"};
        int i;

        if (gamemode == shareware)
            I_Error(DEH_String("\nYou cannot -file with the shareware "
                               "version. Register!"));

        // Check for fake IWAD with right name,
        // but w/o all the lumps of the registered version.
        if (gamemode == registered)
            for (i = 0; i < 23; i++)
                if (W_CheckNumForName(name[i]) < 0)
                    I_Error(DEH_String("\nThis is not the registered version."));
    }

#if !USE_WHD
    if (W_CheckNumForName("SS_START") >= 0 || W_CheckNumForName("FF_END") >= 0)
    {
        I_PrintDivider();
        printf(" WARNING: The loaded WAD file contains modified sprites or\n"
               " floor textures.  You may want to use the '-merge' command\n"
               " line option instead of '-file'.\n");
    }
#endif

    I_PrintStartupBanner(gamedescription);
    PrintDehackedBanners();

#if !DEMO1_ONLY
    // Freedoom's IWADs are Boom-compatible, which means they usually
    // don't work in Vanilla (though FreeDM is okay). Show a warning
    // message and give a link to the website.
    if (gamevariant == freedoom)
    {
        printf(" WARNING: You are playing using one of the Freedoom IWAD\n"
               " files, which might not work in this port. See this page\n"
               " for more information on how to play using Freedoom:\n"
               "   https://www.chocolate-doom.org/wiki/index.php/Freedoom\n");
        I_PrintDivider();
    }
#endif

    DEH_printf("I_Init: Setting up machine state.\n");
    I_CheckIsScreensaver();
    I_InitTimer();
#if !NO_USE_JOYSTICK
    I_InitJoystick();
#endif
    I_InitSound(true);
    I_InitMusic();

#if !NO_USE_NET
    printf("NET_Init: Init network subsystem.\n");
    NET_Init();
#endif

#if !NO_USE_NET
    // Initial netgame startup. Connect to server etc.
    D_ConnectNetGame();
#endif

    // get skill / episode / map from parms
    startskill = sk_medium;
    startepisode = 1;
    startmap = 1;
    autostart = false;

    //!
    // @category game
    // @arg <skill>
    // @vanilla
    //
    // Set the game skill, 1-5 (1: easiest, 5: hardest).  A skill of
    // 0 disables all monsters.
    //

#if !NO_USE_ARGS
    p = M_CheckParmWithArgs("-skill", 1);

    if (p)
    {
        startskill = myargv[p + 1][0] - '1';
        autostart = true;
    }
#endif

    //!
    // @category game
    // @arg <n>
    // @vanilla
    //
    // Start playing on episode n (1-4)
    //

#if !NO_USE_ARGS
    p = M_CheckParmWithArgs("-episode", 1);

    if (p)
    {
        startepisode = myargv[p + 1][0] - '0';
        startmap = 1;
        autostart = true;
    }
#endif

    timelimit = 0;

    //!
    // @arg <n>
    // @category net
    // @vanilla
    //
    // For multiplayer games: exit each level after n minutes.
    //

#if !NO_USE_ARGS
    p = M_CheckParmWithArgs("-timer", 1);

    if (p)
    {
        timelimit = atoi(myargv[p + 1]);
    }
#endif

    //!
    // @category net
    // @vanilla
    //
    // Austin Virtual Gaming: end levels after 20 minutes.
    //

    p = M_CheckParm("-avg");

    if (p)
    {
        timelimit = 20;
    }

    //!
    // @category game
    // @arg [<x> <y> | <xy>]
    // @vanilla
    //
    // Start a game immediately, warping to ExMy (Doom 1) or MAPxy
    // (Doom 2)
    //

#if !NO_USE_ARGS
    p = M_CheckParmWithArgs("-warp", 1);

    if (p)
    {
        if (gamemode == commercial)
            startmap = atoi(myargv[p + 1]);
        else
        {
            startepisode = myargv[p + 1][0] - '0';

            if (p + 2 < myargc)
            {
                startmap = myargv[p + 2][0] - '0';
            }
            else
            {
                startmap = 1;
            }
        }
        autostart = true;
    }
#endif

    // Check for load game parameter
    // We do this here and save the slot number, so that the network code
    // can override it or send the load slot to other players.

    //!
    // @category game
    // @arg <s>
    // @vanilla
    //
    // Load the game in slot s.
    //

#if !NO_USE_LOAD && !NO_USE_ARGS
    p = M_CheckParmWithArgs("-loadgame", 1);

    if (p)
    {
        startloadgame = atoi(myargv[p + 1]);
    }
    else
#endif
    {
    }

    DEH_printf("M_Init: Init miscellaneous info.\n");
    M_Init();

    DEH_printf("R_Init: Init DOOM refresh daemon - ");
    R_Init();

    DEH_printf("\nP_Init: Init Playloop state.\n");
    P_Init();

    DEH_printf("S_Init: Setting up sound.\n");
    S_Init(sfxVolume * 8, musicVolume * 8);

#if !USE_PICO_NET
    DEH_printf("D_CheckNetGame: Checking network game status.\n");
#endif
    D_CheckNetGame();

    PrintGameVersion();

    DEH_printf("HU_Init: Setting up heads up display.\n");
    HU_Init();

    DEH_printf("ST_Init: Init status bar.\n");
    ST_Init();

    // If Doom II without a MAP01 lump, this is a store demo.
    // Moved this here so that MAP01 isn't constantly looked up
    // in the main loop.

    if (gamemode == commercial && W_CheckNumForName("map01") < 0)
        storedemo = true;

    if (M_CheckParmWithArgs("-statdump", 1))
    {
        I_AtExit(StatDump, true);
        DEH_printf("External statistics registered.\n");
    }

    //!
    // @arg <x>
    // @category demo
    // @vanilla
    //
    // Record a demo named x.lmp.
    //

#if !NO_USE_ARGS
#if !NO_DEMO_RECORDING
    p = M_CheckParmWithArgs("-record", 1);

    if (p)
    {
        G_RecordDemo(myargv[p + 1]);
        autostart = true;
    }
#endif
    p = M_CheckParmWithArgs("-playdemo", 1);
    if (p)
    {
        singledemo = true; // quit after one demo
        G_DeferedPlayDemo(demolumpname);
        D_DoomLoop(); // never returns
    }

    p = M_CheckParmWithArgs("-timedemo", 1);
    if (p)
    {
        G_TimeDemo(demolumpname);
        D_DoomLoop(); // never returns
    }
#endif

    if (gameaction != ga_loadgame)
    {
        if (autostart || netgame)
            G_InitNew(startskill, startepisode, startmap);
        else
            D_StartTitle(); // start up intro loop
    }

    D_DoomLoop(); // never returns
}
