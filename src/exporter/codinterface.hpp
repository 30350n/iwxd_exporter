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

	class exporter
	{
		private:
			export_interface exportInterface;
			HANDLE hThread;

			static void clearCommand(export_interface* exportInterface)
			{
				exportInterface->inputMutex.lock();
				exportInterface->input.cmd = command::NONE;
				exportInterface->inputMutex.unlock();
			}

			static DWORD WINAPI thread(LPVOID lpParameter)
			{
				auto exportInterface = (export_interface*)lpParameter;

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
					}
				}

				return 0;
			}

		public:
			void start()
			{
				this->hThread = CreateThread(NULL, 0, exporter::thread, &this->exportInterface, 0, NULL);
			}

			void stop()
			{
				CloseHandle(this->hThread);
			}

			void setCommand(command cmd)
			{
				this->exportInterface.inputMutex.lock();
				this->exportInterface.input.cmd = cmd;
				this->exportInterface.inputMutex.unlock();
			}

			output_interface getOutput()
			{
				return this->exportInterface.output;
			}
	};
};
