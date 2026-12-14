// Sun Through Windows - sunlight through interior windows for Skyrim SE/AE, with ENB.
// Copyright (C) 2026 tonycubed2
//
// This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public
// License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later
// version.
//
// This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied
// warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License along with this program (LICENSE). If not, see
// <https://www.gnu.org/licenses/>.
//
// Built with CommonLibSSE NG (GPL-3.0-or-later WITH Modding Exception AND GPL-3.0 Linking Exception) and MinHook
// (BSD 2-Clause). Source: https://github.com/Tonycubed2/SunThroughWindows
//
#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <format>
#include <fstream>
#include <functional>
#include <limits>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "RE/Skyrim.h"
#include "SKSE/SKSE.h"

using namespace std::literals;

namespace logger = SKSE::log;
