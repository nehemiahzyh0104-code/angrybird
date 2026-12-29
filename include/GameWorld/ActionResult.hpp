#pragma once

#include <string_view>

struct ActionResult {
    std::string_view error{};
    operator bool() const { return error.empty(); }
};
