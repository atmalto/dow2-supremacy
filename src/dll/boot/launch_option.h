#pragma once

#include <string>

// Whether the command line carries `option` as an argument of its own, in any case; the program's path is not one
// (spec ui/lobby-gear R1, R22). No game access.
bool has_launch_option(const std::string& command_line, const std::string& option);
