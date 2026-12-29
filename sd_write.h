#pragma once
#include <stddef.h>
#include <string.h>

// Keep the previous file until its replacement has closed at the expected size.
// FAT cannot reliably rename over an existing file.
struct CardTarget {
  static constexpr size_t MAX_PATH = 72;
  char path[MAX_PATH + 1] = {};
  char temp[MAX_PATH + 5], backup[MAX_PATH + 5];

  explicit CardTarget(const char *name) {
    const size_t n = strlen(name);
    if (!n || n > MAX_PATH) return;
    memcpy(path, name, n + 1);
    memcpy(temp, name, n);
    memcpy(temp + n, ".tmp", 5);
    memcpy(backup, name, n);
    memcpy(backup + n, ".bak", 5);
  }

  template<class FS>
  bool recover(FS &fs) const {
    if (!path[0]) return false;
    if (!fs.exists(backup)) return true;
    return fs.exists(path) ? fs.remove(backup) : fs.rename(backup, path);
  }

  template<class FS, class Write>
  bool replace(FS &fs, size_t expected, Write write) const {
    if (!expected || !recover(fs)) return false;
    auto out = fs.open(temp, "w");
    if (!out) return false;
    bool ok = write(out);
    out.close();
    if (ok) {
      auto check = fs.open(temp, "r");
      ok = check && check.size() == expected;
      check.close();
    }
    const bool existing = ok && fs.exists(path);
    if (existing && !fs.rename(path, backup)) ok = false;
    if (ok && fs.rename(temp, path)) {
      if (existing) fs.remove(backup);
      return true;
    }
    if (ok && existing) fs.rename(backup, path);
    fs.remove(temp);
    return false;
  }
};

inline bool validSpritePath(const char *path) {
  if (strncmp(path, "/mons/", 6) || strlen(path) > CardTarget::MAX_PATH) return false;
  const char *p = path + 6;
  for (; *p && *p != '.'; ++p) {
    if (!((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') ||
          (*p >= '0' && *p <= '9') || *p == '-' || *p == '_')) return false;
  }
  return p != path + 6 && !strcmp(p, ".bin");
}
