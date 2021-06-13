#include "cputemp.hh"

#include <comdef.h>
#include <Wbemidl.h>
#include <IAccess.h>
#include <vector>
#include <sstream>

#include "utils.hh"

#pragma comment(lib, "wbemuuid.lib")

#define ERR_WITH_HRES(error, hres)  std::stringstream hres_hex;\
                                    hres_hex << std::hex << hres;\
                                    MessageBox(\
                                    NULL,\
                                    (\
                                        std::string(error)\
                                        + "\nError code = 0x"\
                                        + hres_hex.str()\
                                    ).c_str(),\
                                        "Error!",\
                                        MB_ICONEXCLAMATION | MB_OK\
                                    )

CpuTemp::CpuTemp()
{
    // Initialize COM.
    m_hres = CoInitializeEx(0, COINIT_MULTITHREADED);
    if (FAILED(m_hres))
    {
        ERR_WITH_HRES("Failed to initialize COM library.", m_hres);
        initErr = 1;              // Program has failed.
    }
    
    // Initialize 
    m_hres = CoInitializeSecurity(
        NULL,
        -1,      // COM negotiates service                  
        NULL,    // Authentication services
        NULL,    // Reserved
        RPC_C_AUTHN_LEVEL_DEFAULT,    // authentication
        RPC_C_IMP_LEVEL_IMPERSONATE,  // Impersonation
        NULL,             // Authentication info 
        EOAC_NONE,        // Additional capabilities
        NULL              // Reserved
    );


    if (FAILED(m_hres))
    {
        ERR_WITH_HRES("Failed to initialize security. ", m_hres);
        CoUninitialize();
        initErr = 1;          // Program has failed.
    }

    // Obtain the initial locator to Windows Management
    // on a particular host computer.
    m_pLoc = 0;

    m_hres = CoCreateInstance(
        CLSID_WbemLocator,
        0,
        CLSCTX_INPROC_SERVER,
        IID_IWbemLocator, (LPVOID*)&m_pLoc);

    if (FAILED(m_hres))
    {
        ERR_WITH_HRES("Failed to create IWbemLocator object. ", m_hres);
        CoUninitialize();
        initErr = 1;       // Program has failed.
    }

    m_pSvc = 0;

    // Connect to the root\cimv2 namespace with the
    // current user and obtain pointer pSvc
    // to make IWbemServices calls.

    m_hres = m_pLoc->ConnectServer(

        _bstr_t(L"root\\OpenHardwareMonitor"), // WMI namespace
        NULL,                    // User name
        NULL,                    // User password
        0,                       // Locale
        NULL,                    // Security flags                 
        0,                       // Authority       
        0,                       // Context object
        &m_pSvc                    // IWbemServices proxy
    );

    if (FAILED(m_hres))
    {
        ERR_WITH_HRES("Could not connect.", m_hres);
        //std::cout << "Could not connect. Error code = 0x"
            //<< std::hex << m_hres << std::endl;
        m_pLoc->Release();
        CoUninitialize();
        initErr = 1;                // Program has failed.
    }

    //std::cout << "Connected to root\\OpenHardwareMonitor WMI namespace" << std::endl;

    // Set the IWbemServices proxy so that impersonation
    // of the user (client) occurs.
    m_hres = CoSetProxyBlanket(

        m_pSvc,                         // the proxy to set
        RPC_C_AUTHN_WINNT,            // authentication service
        RPC_C_AUTHZ_NONE,             // authorization service
        NULL,                         // Server principal name
        RPC_C_AUTHN_LEVEL_CALL,       // authentication level
        RPC_C_IMP_LEVEL_IMPERSONATE,  // impersonation level
        NULL,                         // client identity 
        EOAC_NONE                     // proxy capabilities     
    );

    if (FAILED(m_hres))
    {
        ERR_WITH_HRES("Could not set proxy blanket.", m_hres);
        m_pSvc->Release();
        m_pLoc->Release();
        CoUninitialize();
        initErr = 1;               // Program has failed.
    }
}

CpuTemp::~CpuTemp()
{
    m_pSvc->Release();
    m_pLoc->Release();

    CoUninitialize();
}

std::map<std::string, float> CpuTemp::getCpuTemperatures(std::string cpu_name, std::shared_ptr<spdlog::logger>& logger)
{
    std::map<std::string, float> temps = {};
    IEnumWbemClassObject* pEnumerator = NULL;
    m_hres = m_pSvc->ExecQuery(
        bstr_t("WQL"),
        bstr_t("select * from Sensor WHERE SensorType = 'Temperature' AND Name LIKE 'CPU%'"),
        WBEM_FLAG_FORWARD_ONLY | WBEM_FLAG_RETURN_IMMEDIATELY,
        NULL,
        &pEnumerator);

    if (FAILED(m_hres))
    {
        ERR_WITH_HRES("Query for processes failed.", m_hres);
        m_pSvc->Release();
        m_pLoc->Release();
        CoUninitialize();

        getCpuTempErr = 1;
        return std::map<std::string, float>();               // Program has failed.
    }
    else
    {
        IWbemClassObject* pclsObj;
        ULONG uReturn = 0;

        bool first_iter = true;
        while (pEnumerator)
        {
            m_hres = pEnumerator->Next(WBEM_INFINITE, 1,
                &pclsObj, &uReturn);

            if (0 == uReturn)
            {
                if (first_iter) {
                    couldnt_query = true;
                }
                else if (couldnt_query == true) {
                    couldnt_query = false;
                }
                break;
            }

            first_iter = false;

            VARIANT vtProp;

            m_hres = pclsObj->Get(L"name", 0, &vtProp, 0, 0);
            std::string name = wstr_to_string(vtProp.bstrVal);
            logger->info(
                std::string("[NAME (line ")
                + std::to_string(__LINE__)
                + ")] "
                + name
            );
            if (FAILED(m_hres)) {
                ERR_WITH_HRES("Query failed.", m_hres);
            }

            m_hres = pclsObj->Get(L"value", 0, &vtProp, 0, 0);
            float temp = vtProp.fltVal;
            logger->info(
                std::string("[Temp (line ")
                + std::to_string(__LINE__)
                + ")] "
                + std::to_string(temp)
            );
            if (FAILED(m_hres)) {
                ERR_WITH_HRES("Query failed.", m_hres);
            }
            
            if (name == cpu_name) {
                temps.insert({ name, temp });
            };

            VariantClear(&vtProp);

            pclsObj->Release();
            pclsObj = NULL;
        }

    }
    pEnumerator->Release();
    return temps;
}
