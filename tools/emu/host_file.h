#pragma once
#include <cstdio>
#ifdef _WIN32
#include <filesystem>
#endif

// SDL provides the executable directory and command-line arguments as UTF-8.
inline FILE *hostOpen(const char *path, const char *mode) {
#ifdef _WIN32
  return _wfopen(std::filesystem::u8path(path).c_str(), std::filesystem::u8path(mode).c_str());
#else
  return fopen(path, mode);
#endif
}
