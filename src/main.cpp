#include <stdafx.hpp>
#include <ui/gui.hpp>

/*struct game_t
{
	std::function<bool(HMODULE)> init;
	std::function<void()> cleanup;

	std::function<bool()> record_start;
	std::function<void(bool merge)> record_stop;

	std::function<void(bool overwrite, bool merge)> export_map;
};

std::map<std::string, game_t> games
{
	{ "iw3mp.exe", { IW3::init, IW3::cleanup, coddemo::record_start<IW3>, coddemo::record_stop<IW3>, codmap::exportMap<IW3> } },
};

game_t game;

void c_quit();
void c_kill();
void c_help();
void c_record();
void c_record_demo();
void c_export_map();

std::map<std::string, std::function<void()>> commands
{
	{ "quit", c_quit },
	{ "kill", c_kill },
	{ "help", c_help },
	{ "record", c_record },
	{ "record_demo", c_record_demo },
	{ "export_map", c_export_map },
};

void testF(size_t& progress, bool& status, int input)
{
	return;
}*/

void quit();

std::string gameName;
HMODULE dll_hModule;
HMODULE game_hModule;

void mainloop()
{
#ifdef _DEBUG
	AllocConsole();
	HWND consoleWindow = GetConsoleWindow();
	SetConsoleTitle("IWXD");

	FILE* fp;
	freopen_s(&fp, "CONIN$", "r", stdin);
	freopen_s(&fp, "CONOUT$", "w", stdout);
	freopen_s(&fp, "CONOUT$", "w", stderr);
#endif

	auto exporter = codinterface::exporter();
	exporter.start();
	gui::main(exporter);
	exporter.stop();

#ifdef _DEBUG
	FreeConsole();
	PostMessage(consoleWindow, WM_CLOSE, 0, 0);
#endif

	FreeLibraryAndExitThread(dll_hModule, 0);

	/*game_hModule = GetModuleHandleA(NULL);
	char path[512];
	GetModuleFileNameA(game_hModule, path, 512);
	gameName = &path[std::string(path).find_last_of("\\") + 1];

	auto game_it = games.find(gameName);

	if (game_it == games.end())
	{
		quit();
	}

	game = game_it->second;

	if (!game.init(game_hModule))
	{
		printf("This game version is not supported!\nPress any key to exit...");
		getchar();
		quit();
		return;
	}*/

	/*c_help();

	while (true)
	{
		printf("\n> ");

		std::string input;
		std::cin >> input;

		bool unknownCommand = true;
		for (auto command : commands)
		{
			if (input == command.first)
			{
				command.second();
				unknownCommand = false;
				break;
			}
		}
		
		if (unknownCommand)
		{
			printf("Unknown command: %s\n", input.c_str());
		}
	}*/
}

void quit()
{
	
}

/*void c_quit()
{
	game.cleanup();
	quit();
}

void c_kill()
{
	game.cleanup();

	HWND consoleWindow = GetConsoleWindow();
	PostMessageA(consoleWindow, WM_CLOSE, 0, 0);
}

void c_help()
{
	printf("Running IWXD\nCreated by Bobbe\n\nLoaded into %s\n\n", gameName.c_str());

	printf("Available commands:\n\n");
	for (auto command : commands)
	{
		printf("    %s\n", command.first.c_str());
	}
}

void c_record()
{
	c_record_demo();
	game.export_map(false, true);
}

void c_record_demo()
{
	if (!game.record_start())
	{
		return;
	}

	while (true)
	{
		if (GetAsyncKeyState('Q') >> 15) // Q
		{
			break;
		}
	}

	game.record_stop(true);
}

void c_export_map()
{
	game.export_map(true, true);
}*/

BOOL WINAPI DllMain(HMODULE hinstDLL, DWORD fdwReason, LPVOID lpReserved)
{
	if (fdwReason == DLL_PROCESS_ATTACH)
	{
		dll_hModule = hinstDLL;
		CreateThread(NULL, NULL, (LPTHREAD_START_ROUTINE)mainloop, NULL, NULL, NULL);
	}

	return TRUE;
}
