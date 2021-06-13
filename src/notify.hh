#pragma once

struct Notifier {
	Notifier(int& error);

	int Warn(const int& temp_first_digit);
};
