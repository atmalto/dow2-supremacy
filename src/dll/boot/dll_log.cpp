#include "dll_log.h"

#include <windows.h>
#include <shlobj.h>

#include <cstdarg>
#include <cstdio>
#include <string>

namespace {
std::string log_file;

bool is_beside_log(const char* name) {
  const std::size_t slash = log_file.find_last_of('\\');
  if (slash == std::string::npos) return false;
  return GetFileAttributesA((log_file.substr(0, slash + 1) + name).c_str()) != INVALID_FILE_ATTRIBUTES;
}

void append_line(const char* mode, const char* line) {
  FILE* file = nullptr;
  if (log_file.empty() || fopen_s(&file, log_file.c_str(), mode) != 0) return;
  fputs(line, file);
  fclose(file);
}
}  // namespace

void start_log() {
  char documents[MAX_PATH];
  if (FAILED(SHGetFolderPathA(nullptr, CSIDL_PERSONAL, nullptr, 0, documents))) return;
  log_file = std::string(documents) +
             "\\My Games\\Dawn of War II - Retribution\\Logfiles\\supremacy_dll.log";
  // A relaunch must not lose the last match's log (spec loadout/travel R14).
  std::string previous = log_file;
  previous.insert(previous.rfind(".log"), ".prev");
  MoveFileExA(log_file.c_str(), previous.c_str(), MOVEFILE_REPLACE_EXISTING);
  append_line("w", "");
}

bool is_loopback_test_on() { return is_beside_log("supremacy_loopback.txt"); }

bool is_joiner_test_on() { return is_beside_log("supremacy_joiner_test.txt"); }

bool is_mock_player_test_on() { return is_beside_log("supremacy_mock_player.txt"); }

void write_log(const char* format, ...) {
  char line[640];   // a match entry is 336 hex characters
  va_list arguments;
  va_start(arguments, format);
  int length = vsnprintf(line, sizeof(line) - 2, format, arguments);
  va_end(arguments);
  if (length < 0) return;
  if (length > static_cast<int>(sizeof(line)) - 3) length = sizeof(line) - 3;
  line[length] = '\n';
  line[length + 1] = '\0';
  append_line("a", line);
}
