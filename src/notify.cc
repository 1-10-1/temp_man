#include "notify.hh"

#include <string>
//#include <iomanip>
//#include <sstream>

#include <wintoastlib.h>

#include "utils.hh"

class Handler : public WinToastLib::IWinToastHandler {
public:
	Handler() = default;
	// Public interfaces
	void toastActivated(int actionIndex) const override {
		//std::cout << "[TOAST] Activated\n";
	};
	void toastActivated() const override {
		//std::cout << "[TOAST] Activated\n";
	};
	void toastDismissed(WinToastDismissalReason state) const override {
		//std::cout << "[TOAST] Dismissed\n";
	};
	void toastFailed() const override {
		//std::cout << "[TOAST] Failed\n";
	};
};

Notifier::Notifier(int& error) {
	if (!WinToastLib::WinToast::isCompatible()) {
		std::wcout << L"Error, your system in not supported!" << std::endl;
		error = 1;
	}

	WinToastLib::WinToast::instance()->setAppName(L"CPU Temperature Warning");
	const auto aumi = WinToastLib::WinToast::configureAUMI(L"Riyan Nepal", L"CPU Temperature Warning");
	WinToastLib::WinToast::instance()->setAppUserModelId(aumi);

	if (!WinToastLib::WinToast::instance()->initialize()) {
		std::wcout << L"Error, could not initialize the lib!" << std::endl;
		error = 1;
	}
}

int Notifier::Warn(const int& temp_first_digit) {
	Handler* handler = new Handler;
	WinToastLib::WinToastTemplate templ = WinToastLib::WinToastTemplate(WinToastLib::WinToastTemplate::ImageAndText02);
	templ.setImagePath(L"C:/dev/temp_man/assets/thermometer.png");

	std::string stemp = std::to_string(temp_first_digit);

	const wchar_t* title = L"Default title"; /* 
											  * Most likely overwritten unless if the
											  * temperature is above 100 or something.
											  */

	switch (temp_first_digit) {
	case 7:
		title = L"Abnormal temperature";
		break;
	case 8:
		title = L"Dangerous temperature";
		break;
	case 9:
		title = L"Critical temperature";
		break;
	}

	templ.setTextField(title, WinToastLib::WinToastTemplate::FirstLine);

	templ.setTextField(string_to_wstr(stemp + "0%-" + std::to_string(temp_first_digit + 1) + "0%: ") + title, WinToastLib::WinToastTemplate::SecondLine);

	if (!WinToastLib::WinToast::instance()->showToast(templ, handler)) {
		std::wcout << L"Error: Could not launch your toast notification!" << std::endl;
		return 1;
	}
	return 0;
}
