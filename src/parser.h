#pragma once

#include "ast.h"

#include <filesystem>
#include <string_view>

namespace turtle {

using namespace std;

Program parse(string_view text); // for when the commands are already in a string.
Program parseFile(const filesystem::path& file); // when opening a turtle file.

} // namespace turtle