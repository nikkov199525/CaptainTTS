#pragma once
#include <cstdint>
#include <functional>
#include <string>
#include <vector>
namespace captain {
std::vector<int16_t> render(const std::wstring& text, int wordMs, int commaMs, int dotMs,
                           const std::function<bool()>& cancelled);
}
