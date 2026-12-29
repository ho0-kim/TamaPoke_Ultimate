#include "sd_write.h"
#include <cassert>
#include <cstdio>
#include <map>
#include <string>

struct Card {
  std::map<std::string, std::string> files;
  std::string failRename;
  bool failOpen = false;

  struct File {
    std::string *data;
    explicit operator bool() const { return data != nullptr; }
    void close() {}
    size_t size() const { return data->size(); }
  };
  bool exists(const char *path) { return files.count(path); }
  bool remove(const char *path) { return files.erase(path) == 1; }
  bool rename(const char *from, const char *to) {
    if (failRename == from || exists(to) || !exists(from)) return false;
    files[to] = files.at(from);
    return remove(from);
  }
  File open(const char *path, const char *mode) {
    if (failOpen) return {nullptr};
    if (*mode == 'w') files[path].clear();
    return {exists(path) ? &files.at(path) : nullptr};
  }
};

int main() {
  assert(validSpritePath("/mons/ps1025.bin") && validSpritePath("/mons/thumbs.bin"));
  for (auto p : {"/save/safe0.tps", "/mons/../x.bin", "/mons/.bin", "/mons/a.bin.tmp",
                 "/mons/a/b.bin", "/mons/a\nb.bin", "/mons/a.bin.bak"})
    assert(!validSpritePath(p));
  puts("PASS  PUT only accepts sprite filenames");

  for (auto path : {"/mons/p838.bin", "/album/00.bmp"}) {
    Card card;
    CardTarget target(path);
    auto complete = [](Card::File &f) { *f.data = "new"; return true; };
    card.files[path] = "original";
    auto preserved = [&] {
      assert(card.files.size() == 1 && card.files.at(path) == "original");
    };
    card.failOpen = true;
    assert(!target.replace(card, 3, complete));
    preserved();
    card.failOpen = false;
    assert(!target.replace(card, 3, [](Card::File &f) { *f.data = "n"; return false; }));
    preserved();
    assert(!target.replace(card, 4, complete));
    preserved();
    card.failRename = path;
    assert(!target.replace(card, 3, complete));
    preserved();
    card.failRename = target.temp;
    assert(!target.replace(card, 3, complete));
    preserved();
    card.failRename.clear();
    assert(card.rename(path, target.backup));
    assert(target.recover(card));
    preserved();
    assert(target.replace(card, 3, complete));
    assert(card.files.size() == 1 && card.files.at(path) == "new");
    card.files.clear();
    assert(target.replace(card, 3, complete));
    assert(card.files.size() == 1 && card.files.at(path) == "new");
    printf("PASS  %s survives open, write, size and rename failures and retries\n", path);
  }
}
