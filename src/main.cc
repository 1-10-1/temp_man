#define _WIN32_DCOM

#include <thread>
#include <chrono>
#include <map>
#include <string>
#include <vector>
#include <stdint.h>
#include <Windows.h>
#include <thread>
#include <atomic>
#include <fstream>
#include <mutex>
#include <condition_variable>

#include <wintoastlib.h>
#include <spdlog/fwd.h>
#include <spdlog/spdlog.h>
#include <spdlog/sinks/rotating_file_sink.h>

#include "max_percent.hh"
#include "cputemp.hh"
#include "utils.hh"
#include "tray.hh"
#include "notify.hh"

#pragma comment(lib, "wbemuuid.lib")
#pragma comment(lib, "Winmm.lib")

using namespace std::chrono_literals;

#define ASSET(relative_asset_path) (std::string("C:\\dev\\temp_man\\assets\\") + relative_asset_path).c_str()

int WINAPI WinMain(
	_In_ HINSTANCE hThisInstance,
	_In_opt_ HINSTANCE hPrevInstance,
	_In_ LPSTR lpszArgument,
	_In_ int nCmdShow
)
{
	size_t max_size = 1048576 * 2;
	size_t max_files = 3;
	std::shared_ptr<spdlog::logger> logger = spdlog::rotating_logger_mt("some_logger_name", "log.txt", max_size, max_files);

	MSG Msg;
	std::atomic<bool> allThreadsShouldExit(false);

	std::atomic<bool> beep(false);

	std::mutex beep_cv_mutex;
	std::condition_variable beep_cv;
	bool ready = false;
	bool processed = false;

	std::thread trayThread(
		[
			&hThisInstance,
			&hPrevInstance,
			&lpszArgument,
			&nCmdShow,
			&allThreadsShouldExit,
			&Msg,
			&logger, &beep_cv, &beep_cv_mutex, &ready, &processed, &beep
		]
		{
			if (
				!MakeTray(
					hThisInstance,
					hPrevInstance,
					lpszArgument,
					nCmdShow
				)
			)
			{
				allThreadsShouldExit = true;
				return 1;
			}
			while (GetMessage(&Msg, NULL, 0, 0))
			{
				TranslateMessage(&Msg);
				DispatchMessage(&Msg);
			}

			allThreadsShouldExit = true;

			{
				/*
				 * Trigger the beep cv so that it awakens the beep thread
				 * and makes it realizes to stop the thread.
				 */
				std::unique_lock<std::mutex> lock(beep_cv_mutex);
				beep_cv.wait(lock, [&ready] {return ready; });

				beep = false;

				processed = true;

				lock.unlock();
				beep_cv.notify_one();
			}

			return 0;
		}
	);

	std::thread beeperThread(
		[&beep, &ready, &beep_cv, &processed, &beep_cv_mutex, &allThreadsShouldExit, &logger] {
			while (!allThreadsShouldExit) {
				{
					std::lock_guard<std::mutex> lock(beep_cv_mutex);
					ready = true;
				}
				beep_cv.notify_one();

				{
					std::unique_lock<std::mutex> lock(beep_cv_mutex);
					beep_cv.wait(lock, [&processed] { return processed; });
				}

				if (beep) {
					PlaySound(ASSET("beep.wav"), NULL, NULL);
					std::this_thread::sleep_for(500ms);
				}
				std::this_thread::sleep_for(500ms);
			}
		}
	);

	std::thread notifierThread(
		[
			&allThreadsShouldExit,
			&beep,
			&beep_cv,
			&beep_cv_mutex,
			&ready,
			&processed,
			&beeperThread,
			&logger
		]
		{
			CpuTemp cpuTemp;
			if (cpuTemp.initErr) {
				std::ofstream ofs;

				ofs.open("err.txt", std::ofstream::out | std::ofstream::app);

				ofs << "CpuTemp initialization error.\n";

				ofs.close();
				return 1;
			}

			int error = 0;

			Notifier notifier(error);

			const int a = 5;

			if (error) {
				std::ofstream ofs;

				ofs.open("err.txt", std::ofstream::out | std::ofstream::app);

				ofs << "Notifier initialization error.\n";

				ofs.close();
				return 1;
			}

			auto temp_warning_break = 2min;

			std::vector<std::map<std::string, float>> previous_temperatures = {};
			std::string cpu = "CPU Package";

			uint8_t iteration = 0;
			uint8_t ticks = 0;

			do
			{
				if (!(iteration < 10)) {
					previous_temperatures.erase(previous_temperatures.begin());
				} else {
					iteration++;
				}

				std::vector<float> temperatures;

				bool reconnect = false;

				std::map<std::string, float> getCpuTemperatures;

				bool couldnt_connect_before{};

				while (!allThreadsShouldExit) {
					getCpuTemperatures = cpuTemp.getCpuTemperatures(cpu, logger);

					if (cpuTemp.couldnt_query) {
						couldnt_connect_before = true;
						logger->info("Couldn't reconnect. Retrying...");

						std::this_thread::sleep_for(5s);

						//allThreadsShouldExit = true;
						//CloseTray();

						//return 1;
					}
					else if (couldnt_connect_before) {
						couldnt_connect_before = false;
						logger->info("Connection successful!");
						break;
					};
				};
				previous_temperatures.push_back(getCpuTemperatures);

				if (cpuTemp.getCpuTempErr) {
					allThreadsShouldExit = true;
					return 1;
				}

				for (auto const& temps : previous_temperatures) {
					for (auto const& [name, temp] : temps)
					{
						temperatures.push_back(temp);
					}
				};

				size_t previous_temperatures_size = previous_temperatures.size();

				if (previous_temperatures_size == 10) {
					std::unique_lock<std::mutex> lock(beep_cv_mutex);
					beep_cv.wait(lock, [&ready] {return ready; });

					std::map<int, float> mp = get_max_percent(temperatures);
					std::map<int, float>::iterator mpi = mp.begin();

					if (ticks == 60) {
						ticks = 0;
						if (mpi->first >= 7) {
							if (mpi->first >= 8) {
								beep = true;
							}
							notifier.Warn(mpi->first);
						}
					} else {
						ticks++;
					}

					if (mpi->first < 8) {
						beep = false;
					}

					processed = true;

					lock.unlock();
					beep_cv.notify_one();
				};

				std::this_thread::sleep_for(1s);
			} while (!allThreadsShouldExit);
			return 0;
		}
		);

	trayThread.join();
	notifierThread.join();
	beeperThread.join();

	return (int)Msg.wParam;
}
