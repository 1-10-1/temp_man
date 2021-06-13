#pragma once

#include <vector>
#include <comdef.h>
#include <Wbemidl.h>
#include <stdint.h>
#include <map>

std::map<int, float> get_max_percent(std::vector<float>& num_char_vec);
