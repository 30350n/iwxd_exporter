#include <stdafx.hpp>
#include <ui/gui.hpp>

#define NOGUI

codinterface::gamedef iw3 =
{
	IW3::init,
	IW3::cleanup,
	coddemo::isDemoLoaded<IW3>,
	coddemo::record_start<IW3>,
	coddemo::record_stop<IW3>,
	IW3::pauseDemo,
	IW3::resumeDemo,
	coddemo::rewindDemo<IW3>,
	coddemo::setTimescale<IW3>,
	codmap::isMapLoaded<IW3>,
	codmap::exportMap<IW3>,
};

codinterface::gamedef t6 =
{
	T6::init,
	T6::cleanup,
	coddemo::isDemoLoaded<IW3>,
	coddemo::record_start<IW3>,
	coddemo::record_stop<IW3>,
	T6::pauseDemo,
	T6::resumeDemo,
	coddemo::rewindDemo<IW3>,
	coddemo::setTimescale<IW3>,
	codmap::isMapLoaded<IW3>,
	codmap::exportMap<IW3>,
};

std::map<std::string, codinterface::gamedef> games
{
	{ "iw3mp.exe",  iw3 },
	{ "t6mp.exe", t6 },
	{ "t6mpv43.exe", t6 },
};

HMODULE dll_hModule;
HWND consoleWindow;

void quit()
{
#ifdef _DEBUG
	FreeConsole();
	PostMessage(consoleWindow, WM_CLOSE, 0, 0);
#endif

	FreeLibraryAndExitThread(dll_hModule, 0);
}

void mainloop()
{
#ifdef _DEBUG
	AllocConsole();
	consoleWindow = GetConsoleWindow();
	SetConsoleTitle("IWXD");

	FILE* fp;
	freopen_s(&fp, "CONIN$", "r", stdin);
	freopen_s(&fp, "CONOUT$", "w", stdout);
	freopen_s(&fp, "CONOUT$", "w", stderr);
#endif

	HMODULE game_hModule = GetModuleHandleA(NULL);
	char path[512];
	GetModuleFileNameA(game_hModule, path, 512);
	std::string gameName = &path[std::string(path).find_last_of("\\") + 1];

	auto game_it = games.find(gameName);

	if (game_it == games.end())
	{
		quit();
	}

	auto game = game_it->second;
	if (!game.init(game_hModule))
	{
		MessageBox(NULL, "This game version is not supported!", "IWXD", MB_OK | MB_ICONERROR);
		quit();
	}

#ifndef NOGUI
	auto exporter = codinterface::exporter(game);
	exporter.start();
	gui::main(exporter);
	exporter.stop();
#endif

	game.cleanup();
	quit();
}

BOOL WINAPI DllMain(HMODULE hinstDLL, DWORD fdwReason, LPVOID lpReserved)
{
	if (fdwReason == DLL_PROCESS_ATTACH)
	{
		dll_hModule = hinstDLL;
		CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)mainloop, NULL, 0, NULL);
	}

	return TRUE;
}
