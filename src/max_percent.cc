#include "max_percent.hh"

#include <map>
#include <algorithm>
#include <string>

std::map<int, float> get_max_percent(std::vector<float>& num_char_vec) {
	std::map<int, float> percentages = {};
	std::map<int, int> num_counts = {};
	std::map<int, float> max_percent = { {0, 0.f} };

	for (float num : num_char_vec) {
		const char first_letter = std::to_string(num).at(0);
		int n = atoi(&first_letter);
		num_counts[n] += 1;
	}

	for (auto const& [key, val] : num_counts) {
		float p = (float)val / num_char_vec.size() * 100;
		/*                     ^^
		*  This value is hardcoded instead of num_char_vec.size().
		*  We expect the size of num_counts to always be 10.
		*/
		percentages.insert({ key, p });
	}

	size_t percentages_map_size = percentages.size();


	for (auto const [key, percent] : percentages) {
		std::map<int, float>::iterator mp_it = max_percent.begin();

		if (key > mp_it->first && mp_it->second == percent || mp_it->second < percent) {
			max_percent.erase(mp_it);
			max_percent.insert({ { key, percent } });
		};
	};

	return max_percent;
};
