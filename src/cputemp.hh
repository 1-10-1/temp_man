#pragma once

#include <vector>
#include <map>
#include <Wbemidl.h>
#include <comdef.h>
#include <string>

#include <spdlog/fwd.h>
#include <spdlog/spdlog.h>
#include <spdlog/sinks/rotating_file_sink.h>

struct CpuTemp {
	CpuTemp();
	~CpuTemp();

	bool initErr = 0;
	bool getCpuTempErr = 0;
	bool couldnt_query = false;
	
	std::map<std::string, float> getCpuTemperatures(std::string cpu_name, std::shared_ptr<spdlog::logger>& logger);
private:
	IWbemLocator* m_pLoc;
	IWbemServices* m_pSvc;
	HRESULT m_hres;
};
