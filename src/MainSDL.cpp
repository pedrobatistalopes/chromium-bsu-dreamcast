/*
 * Copyright (c) 2000 Mark B. Allan. All rights reserved.
 * Dreamcast video adaptation 2026-11-11: native KOS/GLdc, SDL input/time retained.
 *
 * "Chromium B.S.U." is free software; you can redistribute
 * it and/or use it and/or modify it under the terms of the
 * "Clarified Artistic License"
 */

#ifdef HAVE_CONFIG_H
#include <chromium-bsu-config.h>
#endif

#include "gettext.h"

#include "MainSDL.h"

#ifdef USE_SDL

#include <cstdlib>
#include <cmath>
#include <SDL.h>

#ifdef ENABLE_WINDOW_ICON
#include <SDL_image.h>
#endif

#include "compatibility.h"

#if defined(HAVE_APPLE_OPENGL_FRAMEWORK) || (defined(HAVE_OPENGL_GL_H) && defined(HAVE_OPENGL_GLU_H))
#include <OpenGL/gl.h>
#include <OpenGL/glu.h>
#else
#include <GL/gl.h>
#include <GL/glu.h>
#endif

#include "Config.h"
#include "Global.h"
#include "ScreenItemAdd.h"

#include "extern.h"
#include "Global.h"
#include "ScreenItemAdd.h"
#include "HeroAircraft.h"
#include "Audio.h"
#include "MainGL.h"
#ifdef CHROMIUM_DREAMCAST
#include "Video.h"
#include "Input.h"
#include "FixedClock.h"
#include "Telemetry.h"
#include "TextureLoader.h"
#include "BootMarker.h"
#include <arch/timer.h>
#include <kos/thread.h>
#endif


//====================================================================
MainSDL::MainSDL(int argc, char **argv)
	: MainToolkit(argc, argv)
{
	Global	*game = Global::getInstance();
	Config	*config = Config::instance();
#ifdef CHROMIUM_DREAMCAST
    window = nullptr;
    context = nullptr; // SDL window/context are deliberately unused
#endif
	mouseToggle = game->mouseActive;
	fire = 0;
	xjoy = yjoy = xjNow = yjNow = 0;
	adjCount = 0;
	key_speed_x = key_speed_y = 0;

	Uint32 initOpts;

	#ifdef CHROMIUM_DREAMCAST
    initOpts = SDL_INIT_TIMER | SDL_INIT_EVENTS; // KOS/GLdc owns video/PVR
#else
    initOpts = SDL_INIT_VIDEO;
#endif

#ifdef WITH_JOYSTICK
	initOpts = initOpts|SDL_INIT_JOYSTICK;
#endif
#ifdef NO_PARACHUTE
	initOpts = initOpts|SDL_INIT_NOPARACHUTE;
#endif
#ifdef USE_SDL_CDROM
	if(config->useCDROM())
		initOpts = initOpts|SDL_INIT_CDROM;
#endif // USE_SDL_CDROM

	if( SDL_Init( initOpts ) < 0 )
	{
		fprintf(stderr,_("Couldn't initialize SDL: %s\n"), SDL_GetError());
		exit( 1 );
	}
	#ifdef CHROMIUM_DREAMCAST
	dc::bootMarker(5, "SDL timer and events initialized", false);
	#endif
	if( config->debug() ) fprintf(stderr, _("SDL initialized.\n"));

#ifdef WITH_JOYSTICK
	int nj = SDL_NumJoysticks();
	if(nj > 0)
	{
		if( config->debug() ) fprintf(stderr, _("num joysticks = %d\n"), nj);
		joystick = SDL_JoystickOpen(0);
		if( config->debug() ) fprintf(stderr, _("   joystick 0 = %p\n"), joystick);
		if(joystick)
			SDL_JoystickEventState(SDL_ENABLE);
	}
	else
	{
		if( config->debug() ) fprintf(stderr, _("no joysticks found\n"));
		joystick = 0;
	}
#else
	joystick = 0;
#endif

	if( !setVideoMode() )
	{
		fprintf(stderr, _("Couldn't set video mode: %s\n"), SDL_GetError());
		SDL_Quit();
		exit(1);
	}
	#ifdef CHROMIUM_DREAMCAST
	dc::bootMarker(8, "MainGL GL initialization completed", true);
	#endif

	if( config->debug() )
	{
		fprintf(stderr, _(
			"-OpenGL-----------------------------------------------------\n"
			"Vendor     : %s\n"
			"Renderer   : %s\n"
			"Version    : %s\n"),
			glGetString(GL_VENDOR), glGetString(GL_RENDERER), glGetString(GL_VERSION) );
		printExtensions(stderr,  (const char*)glGetString( GL_EXTENSIONS ));
		fprintf(stderr, _("------------------------------------------------------------\n"));
	}

#ifdef ENABLE_WINDOW_ICON
	//-- Set the window manager icon
#ifdef _WIN32
	// On Windows SDL can only do 32x32 icons
	#define ICON "png/icon32.png"
#else
	// Elsewhere SDL can do any size icons
	#define ICON "png/hero.png"
#endif
	SDL_Surface *icon = IMG_Load(dataLoc(ICON));
	if (icon) {
#if SDL_VERSION_ATLEAST(2,0,0)
		SDL_SetWindowIcon(window, icon);
#else
		SDL_WM_SetIcon(icon, NULL);
#endif
		SDL_FreeSurface(icon);
	}
#endif

#if !(SDL_VERSION_ATLEAST(2,0,0))
	//-- Set the window manager title bar
	SDL_WM_SetCaption( "Chromium B.S.U.", "Chromium B.S.U." );
#endif

	//-- Create game
	#ifdef CHROMIUM_DREAMCAST
	uint64_t resourceStart = timer_us_gettime64();
	#endif
	game->createGame();
#ifdef CHROMIUM_DREAMCAST
	std::printf("[timing:startup] createGame_us=%llu\n", (unsigned long long)(timer_us_gettime64()-resourceStart));
	dc::bootMarker(9, "original game entities and resources constructed", true);
    dc::logMemory("resources-loaded",true);
#endif
}

MainSDL::~MainSDL()
{
}

//----------------------------------------------------------
bool MainSDL::run()
{
#ifdef CHROMIUM_DREAMCAST
    return runNative();
#else
	Global	*game = Global::getInstance();
	Config	*config = Config::instance();
	float targetAdj		= 1.0;
	Uint32 now_time		= 0;
	Uint32 last_time	= 0;
	key_speed_x  = key_speed_y = 0.0;
	int done = 0;
	int frames;

	//-- enter main loop...
	frames = 0;
	while( !done )
	{
		SDL_Event event;

		//-- Draw our scene...
		game->mainGL->drawGL();

#if defined(CHROMIUM_DREAMCAST)
        dc::videoSwap();
#elif SDL_VERSION_ATLEAST(2,0,0)
		SDL_GL_SwapWindow(window);
#else
		SDL_GL_SwapBuffers( );
#endif

		#ifdef CHECK_ERRORS
		checkErrors();
		#endif// CHECK_ERRORS

		//-- Delay
		SDL_Delay( 32-(int)(24.0*game->gameSpeed) );
//		SDL_Delay( 8 );
//		SDL_Delay( 16 );
//		SDL_Delay( 32 );
//		SDL_Delay( 66 );

//		//-- cheezy, partially functional record mechanism
//		bool write = false;
//		SDL_Event *fileEvent;
//		if( !write && game->gameMode == Global::Game)
//		{
//			while( (fileEvent = getEvent(game->eventFile)) )
//				done = this->process(fileEvent);
//		}

		/* Check if there's a pending event. */
		while( SDL_PollEvent( &event ) )
		{
//			if(write)
//				saveEvent(&event);
			done = this->process(&event);
		}
		this->joystickMove();
		this->keyMove();
		++frames;

		game->frame++;
		if( !(game->gameFrame%10) )
		{
			now_time = SDL_GetTicks();
			if(last_time)
			{
				game->fps = (10.0/(now_time-last_time))*1000.0;
			}
			last_time = now_time;

			if(game->gameMode != Global::Menu)
			{
				if(game->gameFrame < 400)
				{
					if(game->fps < 48.0 && game->gameSpeed < 1.0)
					{
						game->gameSpeed += 0.02;
						if( config->debug() ) fprintf(stdout, _("init----> %3.2ffps gameSpeed = %g\n"), game->fps, game->gameSpeed);
					}
					else if(game->gameFrame > 20)
					{
						float tmp = 50.0/game->fps;
						tmp = 0.8*targetAdj + 0.2*tmp;
						targetAdj = floor(100.0*(tmp+0.005))/100.0;
						if( config->debug() ) fprintf(stdout, _("init----> %3.2ffps targetAdj = %g, tmp = %g\n"), game->fps, targetAdj, tmp);
					}
				}
				else if( config->autoSpeed() && (game->fps > 30.0 && game->fps < 100.0))  // discount any wacky fps from pausing
				{
					//game->speedAdj = targetAdj;
					// Everything was originally based on 50fps - attempt to adjust
					// if we're outside a reasonable range
					float tmp = 50.0/game->fps;
					if( fabs(targetAdj-tmp) > 0.1)
					{
						adjCount++;
						game->speedAdj = tmp;
						if( config->debug() ) fprintf(stdout, _("adjust--> %3.2f targetAdj = %g -- game->speedAdj = %g\n"), game->fps, targetAdj, game->speedAdj);
					}
					else
						game->speedAdj = targetAdj;
				}
				else
					game->speedAdj = targetAdj;

//				if( !(frames%500) )
//					if( config->debug() ) fprintf(stdout, _("fps = %g speedAdj = %g\n"), game->fps, game->speedAdj);
			}

		}
	}
	fflush(stdout);

	//-- Delete game objects
	game->deleteGame();

	if(adjCount > 20)
	{
		fprintf(stderr, _(
			"%d speed adjustments required.\n"
			"NOTE: The game was not able to maintain a steady 50 frames per\n"
			"      second. You should consider reducing your screen resolution\n"
			"      or lowering the graphics detail setting.\n"
			"      -OR-\n"
			"      make sure that you aren't running any system monitoring\n"
			"      tools (like \'top\', \'xosview\', etc.) These kinds of tools\n"
			"      can make it difficult to maintain a steady frame rate.\n"),
			adjCount);
	}

	#ifdef CHROMIUM_DREAMCAST
    dc::videoShutdown();
#endif
    //-- Destroy our GL context, etc.
	if( config->debug() ) fprintf(stderr, _("exit.\n"));
	SDL_Quit();

	return false;
#endif // desktop timing
}


#ifdef CHROMIUM_DREAMCAST
bool MainSDL::runNative()
{
	dc::bootMarker(10, "native main loop entered", true);
    dc::timingCalibrateTimerReadCost();
    dc::timingResetWindow();
    Global* game=Global::getInstance();
    dc::FixedClock clock(timer_us_gettime64());
    uint64_t measured=clock.deadline;
    uint64_t fpsMeasured=measured;
    unsigned frames=0;
    uint64_t droppedWindow=0;
    uint64_t telemetryOutputUs=0;
    int lastMemoryMode=-1;
    game->speedAdj=1.0f; // original 50 FPS baseline; never scale physics by presentation FPS
    std::puts("[loop] fixed 20000 us logic steps; max debt 100000 us; dropped overdue deadlines are reported");
    while(!game->game_quit) {
        uint64_t now=timer_us_gettime64();
        if(!clock.due(now)) {
            uint64_t remaining=clock.deadline-now;
            uint64_t waitStart=timer_us_gettime64();
            if(remaining>=1000) thd_sleep(remaining/1000);else thd_pass();
            dc::timingRecordWait(timer_us_gettime64()-waitStart);
            continue;
        }
        uint64_t dropped=clock.limitDebt(now);
        if(dropped) { droppedWindow+=dropped; dc::timingRecordDropped(dropped); }
        clock.consumed();
        uint64_t frameStart=timer_us_gettime64();
        dc::timingRecordLogicalStep();
        game->mainGL->drawGL(); // real renderer also advances original simulation exactly once
        uint64_t swapStart=timer_us_gettime64();
        dc::videoSwap();
        dc::timingRecordSwap(timer_us_gettime64()-swapStart);
        dc::timingRecordPresentation();
        uint64_t inputStart=timer_us_gettime64();
        SDL_Event event;
        while(SDL_PollEvent(&event)) if(process(&event)) game->game_quit=true;
        dc::pollMaple(*this);
        keyMove();
        dc::timingRecordInput(timer_us_gettime64()-inputStart);
        ++game->frame;++frames;
        // Keep the original menu's full/thin geometry adaptation responsive.
        // Serial profiling has its own, much longer reporting interval.
        if(frames%50==0) {
            const uint64_t fpsNow=timer_us_gettime64();
            game->fps=50000000.0f/float(fpsNow-fpsMeasured);
            fpsMeasured=fpsNow;
        }
        if(frames%500==0 && game->gameMode==Global::Game && !game->game_pause)
            game->itemAdd->logProgress();
        dc::timingRecordFrame(timer_us_gettime64()-frameStart);
        // Serial output is synchronous on KOS. Keep diagnostics sparse so they
        // don't create visible frame hitches during normal play.
        uint64_t telemetryStart=0;
        if(frames%3000==0) {
            uint64_t end=timer_us_gettime64();
            uint64_t elapsed=end-measured;
            dc::TimingWindow timing=dc::timingTakeWindow();
            float presentationFps=elapsed ? 1000000.0f*timing.presentations/float(elapsed) : 0.0f;
            float simulationHz=elapsed ? 1000000.0f*timing.logicalSteps/float(elapsed) : 0.0f;
            float avgUpdate=timing.updateCount ? float(timing.updateUs)/timing.updateCount : 0.0f;
            float avgRender=timing.renderCount ? float(timing.renderUs)/timing.renderCount : 0.0f;
            float avgSwap=timing.swapCount ? float(timing.swapUs)/timing.swapCount : 0.0f;
            float avgInput=timing.inputCount ? float(timing.inputUs)/timing.inputCount : 0.0f;
            float avgFrameWork=timing.frameCount ? float(timing.frameUs)/timing.frameCount : 0.0f;
            float avgFramePeriod=timing.presentations ? float(elapsed)/timing.presentations : 0.0f;
            float avgWait=timing.waitCount ? float(timing.waitUs)/timing.waitCount : 0.0f;
            int64_t debt=end>=clock.deadline ? int64_t(end-clock.deadline) : -int64_t(clock.deadline-end);
            measured=end;
            telemetryStart=timer_us_gettime64();
            std::printf("[timing] presented_fps=%.2f simulation_hz=%.2f logic_steps=%u dropped_ticks=%llu step_ms=20 frame_period_avg=%.0f us frame_work_avg/max=%.0f/%llu us update_avg/max=%.0f/%llu us render_cpu_avg/max=%.0f/%llu us swap_submit_sync_avg/max=%.0f/%llu us input_avg/max=%.0f/%llu us idle_wait_avg=%.0f us debt=%lld us serial_output_prev=%llu us\n",
                presentationFps,simulationHz,timing.logicalSteps,(unsigned long long)droppedWindow,
                avgFramePeriod,avgFrameWork,(unsigned long long)timing.frameMaxUs,avgUpdate,(unsigned long long)timing.updateMaxUs,
                avgRender,(unsigned long long)timing.renderMaxUs,avgSwap,(unsigned long long)timing.swapMaxUs,
                avgInput,(unsigned long long)timing.inputMaxUs,avgWait,(long long)debt,
                (unsigned long long)telemetryOutputUs);
            static const char* groupName[9]={"none","scene","enemies","hero","hud_text","hud","powerups","projectiles","effects"};
            std::printf("[render-profile] frames=%u gl_begin_avg=%.1f state_calls_avg=%.1f teximage_uploads=%lu",
                timing.presentations,timing.presentations?float(timing.drawCalls)/timing.presentations:0.0f,
                timing.presentations?float(timing.stateCalls)/timing.presentations:0.0f,(unsigned long)timing.textureUploads);
            for(unsigned g=1;g<9;++g) if(timing.subsystemCount[g]) {
                float avg=float(timing.subsystemsUs[g])/timing.subsystemCount[g];
                std::printf(" %s_us=%.0f/%llu %s_draws=%.1f",
                    groupName[g],avg,
                    (unsigned long long)timing.subsystemMaxUs[g],groupName[g],
                    timing.presentations?float(timing.groupDrawCalls[g])/timing.presentations:0.0f);
            }
            std::puts("");
            droppedWindow=0;
            checkErrors();
        }
        if(frames%3000==0) {
            telemetryOutputUs=timer_us_gettime64()-telemetryStart;
        }
        if(int(game->gameMode)!=lastMemoryMode) {
            const char* mode=game->gameMode==Global::Menu?"menu":game->gameMode==Global::Game?"gameplay":
                game->gameMode==Global::HeroDead?"hero-dead":"level-over";
            dc::logMemory(mode,true);
            lastMemoryMode=int(game->gameMode);
        }
    }
    game->deleteGame();dc::videoShutdown();SDL_Quit();return false;
}
#endif

//----------------------------------------------------------
bool MainSDL::checkErrors()
{
	bool retVal = false;
	GLenum	gl_error;
	const char*	sdl_error;

	//-- Check for GL errors
	gl_error = glGetError( );
	if( gl_error != GL_NO_ERROR )
	{
		fprintf(stderr, _("ERROR!!! OpenGL error: %s\n"), gluErrorString(gl_error) );
		retVal = true;
	}

	//-- Check for SDL errors
	sdl_error = SDL_GetError( );
	if( sdl_error[0] != '\0' )
	{
		fprintf(stderr, _("ERROR!!! SDL error '%s'\n"), sdl_error);
		SDL_ClearError();
		retVal = true;
	}

	return retVal;
}

//----------------------------------------------------------
bool MainSDL::setVideoMode()
{
#ifdef CHROMIUM_DREAMCAST
    Config* config = Config::instance();
    config->setScreenSize(1); // 640x480 hardware mode; leave timing untouched
    if(!dc::videoInit()) return false;
    Global* game = Global::getInstance();
    if(game->mainGL) game->mainGL->initGL();
    return true;
#else
	Global	*game = Global::getInstance();
	Config	*config = Config::instance();
	int w;
	int h;
	Uint32 video_flags = 0;
#if !(SDL_VERSION_ATLEAST(2,0,0))
	SDL_Surface *glSurface = 0;
#endif

	//-- Set the flags we want to use for setting the video mode
#if SDL_VERSION_ATLEAST(2,0,0)
#define SDL_OPENGL SDL_WINDOW_OPENGL
#define SDL_FULLSCREEN SDL_WINDOW_FULLSCREEN
#endif
	video_flags = SDL_OPENGL;
	if(config->fullScreen())
		video_flags |= SDL_FULLSCREEN;

	w = config->screenW();
	h = config->screenH();

	int rs, gs, bs, ds;
#if !(SDL_VERSION_ATLEAST(2,0,0))
	int bpp;
#endif
	if(config->trueColor())
	{
		//-- 24 bit color
#if !(SDL_VERSION_ATLEAST(2,0,0))
		bpp = 24;
#endif
		rs = gs = bs = 8;
		ds = 16;
	}
	else
	{
		//-- 16 bit color
#if !(SDL_VERSION_ATLEAST(2,0,0))
		bpp = 16;
#endif
		rs = bs = 5;
		gs = 6;
		ds = 16;
	}

	//-- Initialize display
	SDL_GL_SetAttribute( SDL_GL_RED_SIZE,	rs );
	SDL_GL_SetAttribute( SDL_GL_GREEN_SIZE,	gs );
	SDL_GL_SetAttribute( SDL_GL_BLUE_SIZE,	bs );
	SDL_GL_SetAttribute( SDL_GL_DEPTH_SIZE,	ds );
	SDL_GL_SetAttribute( SDL_GL_DOUBLEBUFFER, 1 );

#if SDL_VERSION_ATLEAST(2,0,0)
	window = SDL_CreateWindow("Chromium B.S.U.", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, w, h, video_flags);
	if (!window) {
		fprintf(stderr, _("Couldn't create window: %s\n"), SDL_GetError());
		return false;
	}

	context = SDL_GL_CreateContext(window);
	if (!context) {
		fprintf(stderr, _("Couldn't create context: %s\n"), SDL_GetError());
		return false;
	}
#else
	if ( (glSurface = SDL_SetVideoMode( w, h, bpp, video_flags )) == NULL )
	{
		fprintf(stderr, _("Couldn't set video mode: %s\n"), SDL_GetError());
		return false;
	}
	else
	{
		if( config->debug() ) fprintf(stderr, _("video mode set "));
	}
#endif

	SDL_GL_GetAttribute( SDL_GL_RED_SIZE, 	&rs);
	SDL_GL_GetAttribute( SDL_GL_GREEN_SIZE,	&gs);
	SDL_GL_GetAttribute( SDL_GL_BLUE_SIZE,	&bs);
	SDL_GL_GetAttribute( SDL_GL_DEPTH_SIZE,	&ds);
#if !(SDL_VERSION_ATLEAST(2,0,0))
	if( config->debug() ) fprintf(stderr, _("(bpp=%d RGB=%d%d%d depth=%d)\n"), glSurface->format->BitsPerPixel, rs, gs, bs, ds);
#endif

	if(game->mainGL)
		game->mainGL->initGL();

	return true;
#endif // native KOS video / desktop SDL video
}

#endif // USE_SDL
