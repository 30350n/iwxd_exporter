#pragma once

#include "coddemo.hpp"
#include "codmap.hpp"

#include <games/iw3.hpp>

#include "codinterface.hpp"

namespace codinterface
{
	enum class command
	{
		NONE,
		START_RECORDING,
		STOP_RECORDING,
		EXPORT_MAP,
		QUIT,
	};

	struct input_interface
	{
		command cmd;
	};

	struct output_interface
	{
		bool quit;
		bool isRecording;
	};

	struct export_interface
	{
		std::mutex inputMutex;
		input_interface input;

		output_interface output;
	};

	struct gamedef
	{
		std::function<bool(HMODULE)> init;
		std::function<void()> cleanup;

		std::function<bool()> isDemoLoaded;
		std::function<void()> record_start;
		std::function<void(bool merge)> record_stop;

		std::function<bool()> isMapLoaded;
		std::function<void(bool overwrite, bool merge)> export_map;
	};

	class exporter
	{
		struct sharedData
		{
			export_interface exportInterface;
			gamedef game;
		};

		private:
			sharedData shared;
			HANDLE hThread;

			static void clearCommand(export_interface* exportInterface)
			{
				exportInterface->inputMutex.lock();
				exportInterface->input.cmd = command::NONE;
				exportInterface->inputMutex.unlock();
			}

			static DWORD WINAPI thread(LPVOID lpParameter)
			{
				auto params = (sharedData*)lpParameter;
				auto exportInterface = &params->exportInterface;
				auto game = &params->game;

				while (true)
				{
					switch (exportInterface->input.cmd)
					{
						case command::QUIT:
							clearCommand(exportInterface);
							exportInterface->output.quit = true;
							return 0;

						case command::START_RECORDING:
							if (!exportInterface->output.isRecording)
							{
								printf("START RECORDING\n");
								exportInterface->output.isRecording = true;
							}
							clearCommand(exportInterface);
							break;

						case command::STOP_RECORDING:
							if (exportInterface->output.isRecording)
							{
								printf("STOP RECORDING\n");
								exportInterface->output.isRecording = false;
							}
							clearCommand(exportInterface);
							break;

						case command::EXPORT_MAP:
							game->export_map(true, true);
							clearCommand(exportInterface);
							break;
					}
				}

				return 0;
			}

		public:
			exporter(gamedef game)
			{
				this->shared.game = game;
			}

			void start()
			{
				this->hThread = CreateThread(NULL, 0, exporter::thread, &this->shared.exportInterface, 0, NULL);
			}

			void stop()
			{
				CloseHandle(this->hThread);
			}

			void setCommand(command cmd)
			{
				this->shared.exportInterface.inputMutex.lock();
				this->shared.exportInterface.input.cmd = cmd;
				this->shared.exportInterface.inputMutex.unlock();
			}

			bool isDemoLoaded()
			{
				return this->shared.game.isDemoLoaded();
			}

			bool isMapLoaded()
			{
				return this->shared.game.isMapLoaded();
			}

			output_interface getOutput()
			{
				return this->shared.exportInterface.output;
			}
	};
};
