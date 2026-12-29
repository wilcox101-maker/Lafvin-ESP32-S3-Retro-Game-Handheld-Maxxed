#pragma once
#include "gdrv.h"

class winmain
{
public:
	static std::string DatFileName;
	static int single_step;
	static bool LaunchBallEnabled;
	static bool HighScoresEnabled;
	static bool DemoActive;
	static std::string BasePath;

	static void memalloc_failure();
	static void end_pause();
	static void new_game();
	static void pause();
	static void UpdateFrameRate();
	static void PrintFatalError(const char *message, ...);

private:
	static int bQuit, DispFrameRate, DispGRhistory, activated;
	static int mouse_down, last_mouse_x, last_mouse_y, no_time_loss;
	static std::string FpsDetails;
	static bool ShowSpriteViewer;
	static double UpdateToFrameRatio;
	static struct optionsStruct &Options;
};
