#pragma once

#include "coddemo.hpp"
#include "codmap.hpp"

#include <games/iw3.hpp>
#include <games/t6.hpp>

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
		bool mapCombineSurfaces = false;
		bool mapMergeSurfaces = true;
		bool mapMergeXModels = true;
	};

	struct output_interface
	{
		bool quit = false;
		bool isRecording = false;
		bool isExporting = false;
		bool skippedMapExport = false;

		codmap::map_progress mapProgress;
		coddemo::demo_progress demoProgress;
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
		std::function<void(bool merge, coddemo::demo_progress& progress)> record_stop;

		std::function<void()> pauseDemo;
		std::function<void()> resumeDemo;
		std::function<void()> rewindDemo;

		std::function<void(float timescale)> setTimescale;

		std::function<bool()> isMapLoaded;
		std::function<bool(bool overwrite, bool combineSurfaces, bool mergeSurfaces, bool mergeXModels, codmap::map_progress& progress)> export_map;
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
			bool resumeRecording = false;

		public:
			bool demoIsPlaying = true;

		private:
			static DWORD WINAPI thread(LPVOID lpParameter)
			{
				auto params = (sharedData*)lpParameter;
				auto exportInterface = &params->exportInterface;
				auto output = &params->exportInterface.output;
				auto game = &params->game;

				while (true)
				{
					auto input = params->exportInterface.input;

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
								exportInterface->output.mapProgress.reset();
								output->isExporting = true;
								
								game->record_stop(input.demoMergeXModels, exportInterface->output.demoProgress);

								if (input.demoAutoExportMap)
								{
									exportInterface->output.skippedMapExport = false;
									if (!game->export_map(false,
										input.mapCombineSurfaces,
										input.mapMergeSurfaces,
										input.mapMergeXModels,
										exportInterface->output.mapProgress))
									{
										exportInterface->output.skippedMapExport = true;
									}
								}

								output->isExporting = false;
								output->isRecording = false;
							}

							exportInterface->cmd = command::NONE;
							exportInterface->cmdMutex.unlock();

							break;

						case command::EXPORT_MAP:
							exportInterface->cmdMutex.lock();

							output->isExporting = true;

							game->export_map(true,
								input.mapCombineSurfaces,
								input.mapMergeSurfaces,
								input.mapMergeXModels,
								exportInterface->output.mapProgress);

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

			void demoTogglePlayback()
			{
				if (this->demoIsPlaying)
				{
					this->shared.game.pauseDemo();
					
					if (coddemo::isRecording)
					{
						coddemo::isRecording = false;
						this->resumeRecording = true;
					}
				}
				else
				{
					this->shared.game.resumeDemo();

					if (this->resumeRecording)
					{
						coddemo::isRecording = true;
						this->resumeRecording = false;
					}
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

				if (cmd == command::STOP_RECORDING)
				{
					this->resumeRecording = false;
				}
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

			void getDemoExportProgress(size_t& currentProgress, size_t& totalProgress, size_t& currentStep, size_t& totalSteps, std::string& currentStepLabel)
			{
				auto input = this->shared.exportInterface.input;
				auto demoProgress = this->shared.exportInterface.output.demoProgress;
				
				std::vector<codshared::progress> progressVector = { demoProgress.read };
				std::vector<std::string> labels = { "Reading XAssets" };
				if (input.demoMergeXModels)
				{
					progressVector.push_back(demoProgress.mergeXModels);
					labels.push_back("Merging XModels");
				}
				progressVector.insert(progressVector.end(), { demoProgress.write, demoProgress.exportImages });
				labels.insert(labels.end(), { "Writing Footer", "Exporting Images" });

				totalSteps = progressVector.size() + 1;
				currentStep = totalSteps;
				for (size_t i = 0; i < progressVector.size(); i++)
				{
					if (!progressVector[i].done)
					{
						currentStep = i + 1;
						currentStepLabel = labels[i];
						progressVector[i].get(currentProgress, totalProgress);
						break;
					}
				}
			}

			void getMapExportProgress(size_t& currentProgress, size_t& totalProgress, size_t& currentStep, size_t& totalSteps, std::string& currentStepLabel)
			{
				auto input = this->shared.exportInterface.input;
				auto mapProgress = this->shared.exportInterface.output.mapProgress;

				std::vector<codshared::progress> progressVector = { mapProgress.read };
				std::vector<std::string> labels = { "Reading GfxWorld" };
				if (input.mapMergeSurfaces)
				{
					progressVector.push_back(mapProgress.mergeSurfaces);
					labels.push_back("Merging Surfaces");
				}
				if (input.mapCombineSurfaces)
				{
					progressVector.push_back(mapProgress.combineSurfaces);
					labels.push_back("Combining Surfaces");
				}
				if (input.mapMergeXModels)
				{
					progressVector.push_back(mapProgress.mergeXModels);
					labels.push_back("Merging XModels");
				}
				progressVector.insert(progressVector.end(), { mapProgress.write, mapProgress.exportImages });
				labels.insert(labels.end(), { "Writing Map", "Exporting Images" });

				totalSteps = progressVector.size() + 1;
				currentStep = totalSteps;
				for (size_t i = 0; i < progressVector.size(); i++)
				{
					if (!progressVector[i].done)
					{
						currentStep = i + 1;
						currentStepLabel = labels[i];
						progressVector[i].get(currentProgress, totalProgress);
						break;
					}
				}
			}
	};
};
