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
		std::function<bool(HMODULE game_hModule)> init;
		std::function<void()> cleanup;

		std::function<bool()> isDemoLoaded;
		std::function<void()> record_start;
		std::function<void(bool merge)> record_stop;

		std::function<void()> pauseDemo;
		std::function<void()> resumeDemo;
		std::function<void()> rewindDemo;

		std::function<void(float timescale)> setTimescale;

		std::function<bool()> isMapLoaded;
		std::function<void(bool overwrite, bool combineSurfaces, bool mergeSurfaces, bool mergeXModels)> export_map;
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
								coddemo::frameTime = input.demoTimeStep;
								game->record_start(),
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

								game->record_stop(input.demoMergeXModels);
								output->isRecording = false;

								if (input.demoAutoExportMap)
								{
									game->export_map(false, input.mapCombineSurfaces, input.mapMergeSurfaces, input.mapMergeXModels);
								}

								output->isExporting = false;
							}

							exportInterface->cmd = command::NONE;
							exportInterface->cmdMutex.unlock();

							break;

						case command::EXPORT_MAP:
							exportInterface->cmdMutex.lock();

							output->isExporting = true;
							game->export_map(true, input.mapCombineSurfaces, input.mapMergeSurfaces, input.mapMergeXModels);
							output->isExporting = false;

							exportInterface->cmd = command::NONE;
							exportInterface->cmdMutex.unlock();
							break;
					}
				}

				return 0;
			}

		public:
			bool demoIsPlaying = true;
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

			void demoTogglePlayback()
			{
				if (this->demoIsPlaying)
				{
					this->shared.game.pauseDemo();
				}
				else
				{
					this->shared.game.resumeDemo();
				}

				this->demoIsPlaying = !this->demoIsPlaying;
			}

			void demoSetTimescale(float timescale)
			{
				this->shared.game.setTimescale(timescale);
			}

			void demoRewind()
			{
				this->shared.game.rewindDemo();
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
