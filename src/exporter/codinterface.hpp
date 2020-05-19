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
		bool demoAutoExportMap = true;
		bool demoMergeXModels = true;
		int demoTimeStep = 20;
		bool mapCombineSurfaces = true;
		bool mapMergeSurfaces = true;
		bool mapMergeXModels = true;
	};

	struct output_interface
	{
		bool quit = false;
		bool isRecording = false;
		bool isExporting = false;
	};

	struct export_interface
	{
		std::mutex cmdMutex;
		command cmd = command::NONE;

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

			static DWORD WINAPI thread(LPVOID lpParameter)
			{
				auto params = (sharedData*)lpParameter;
				auto exportInterface = &params->exportInterface;
				auto input = params->exportInterface.input;
				auto output = &params->exportInterface.output;
				auto game = &params->game;

				while (true)
				{
					switch (exportInterface->cmd)
					{
						case command::QUIT:
							exportInterface->cmdMutex.lock();
							output->quit = true;
							exportInterface->cmd = command::NONE;
							exportInterface->cmdMutex.unlock();
							return 0;

						case command::START_RECORDING:
							exportInterface->cmdMutex.lock();

							if (!output->isRecording)
							{
								printf("START RECORDING\n");
								output->isRecording = true;
							}

							exportInterface->cmd = command::NONE;
							exportInterface->cmdMutex.unlock();
							break;

						case command::STOP_RECORDING:
							exportInterface->cmdMutex.lock();

							if (output->isRecording)
							{
								output->isExporting = true;
								printf("STOP RECORDING\n");
								output->isExporting = false;
								output->isRecording = false;
							}

							exportInterface->cmd = command::NONE;
							exportInterface->cmdMutex.unlock();

							break;

						case command::EXPORT_MAP:
							exportInterface->cmdMutex.lock();

							output->isExporting = true;
							game->export_map(true, true);
							output->isExporting = false;

							exportInterface->cmd = command::NONE;
							exportInterface->cmdMutex.unlock();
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

			bool isDemoLoaded()
			{
				return this->shared.game.isDemoLoaded();
			}

			bool isMapLoaded()
			{
				return this->shared.game.isMapLoaded();
			}

			bool isDemoPlaying()
			{
				// TODO: check if demo is playing
				return true;
			}

			void demoTogglePlayback()
			{
				// TODO: toggle demo playback
			}

			void demoSetTimescale(float timescale)
			{
				// TODO: set timescale
			}

			void setCommand(command cmd)
			{
				this->shared.exportInterface.cmdMutex.lock();
				this->shared.exportInterface.cmd = cmd;
				this->shared.exportInterface.cmdMutex.unlock();
			}

			void setInput(input_interface input)
			{
				this->shared.exportInterface.input = input;
			}

			input_interface getInput()
			{
				return this->shared.exportInterface.input;
			}

			output_interface getOutput()
			{
				return this->shared.exportInterface.output;
			}
	};
};
