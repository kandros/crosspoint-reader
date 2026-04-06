#include "ReaderUtils.h"

#include <FsHelpers.h>
#include <HalStorage.h>

#include <algorithm>
#include <string>
#include <string_view>
#include <vector>

namespace ReaderUtils {

namespace {

bool isBookFile(std::string_view name) {
  return FsHelpers::hasEpubExtension(name) || FsHelpers::hasXtcExtension(name) ||
         FsHelpers::hasTxtExtension(name) || FsHelpers::hasMarkdownExtension(name) ||
         FsHelpers::hasBmpExtension(name);
}

// Natural sort: case-insensitive, treats runs of digits as numbers.
// Matches the sort order used by FileBrowserActivity::loadFiles().
bool naturalLess(const std::string& a, const std::string& b) {
  const char* s1 = a.c_str();
  const char* s2 = b.c_str();
  while (*s1 && *s2) {
    if (isdigit(static_cast<unsigned char>(*s1)) && isdigit(static_cast<unsigned char>(*s2))) {
      // Skip leading zeros
      while (*s1 == '0') s1++;
      while (*s2 == '0') s2++;
      // Count significant digits
      int len1 = 0, len2 = 0;
      while (isdigit(static_cast<unsigned char>(s1[len1]))) len1++;
      while (isdigit(static_cast<unsigned char>(s2[len2]))) len2++;
      if (len1 != len2) return len1 < len2;
      for (int i = 0; i < len1; i++) {
        if (s1[i] != s2[i]) return s1[i] < s2[i];
      }
      s1 += len1;
      s2 += len2;
    } else {
      const char c1 = static_cast<char>(tolower(static_cast<unsigned char>(*s1)));
      const char c2 = static_cast<char>(tolower(static_cast<unsigned char>(*s2)));
      if (c1 != c2) return c1 < c2;
      s1++;
      s2++;
    }
  }
  return *s1 == '\0' && *s2 != '\0';
}

}  // namespace

std::string findAdjacentBook(const std::string& currentBookPath, bool next) {
  const auto lastSlash = currentBookPath.rfind('/');
  if (lastSlash == std::string::npos) return {};

  const std::string folder = (lastSlash == 0) ? "/" : currentBookPath.substr(0, lastSlash);
  const std::string currentFilename = currentBookPath.substr(lastSlash + 1);

  std::vector<std::string> files;
  files.reserve(32);

  auto dir = Storage.open(folder.c_str());
  if (!dir || !dir.isDirectory()) {
    if (dir) dir.close();
    return {};
  }
  dir.rewindDirectory();

  char name[256];
  for (auto file = dir.openNextFile(); file; file = dir.openNextFile()) {
    file.getName(name, sizeof(name));
    if (name[0] == '.' || file.isDirectory()) {
      file.close();
      continue;
    }
    if (isBookFile(std::string_view{name})) {
      files.emplace_back(name);
    }
  }
  dir.close();

  if (files.empty()) return {};

  std::sort(files.begin(), files.end(), naturalLess);

  const auto it = std::find(files.begin(), files.end(), currentFilename);
  if (it == files.end()) return {};

  if (next) {
    const auto nextIt = std::next(it);
    if (nextIt == files.end()) return {};
    return folder + "/" + *nextIt;
  } else {
    if (it == files.begin()) return {};
    return folder + "/" + *std::prev(it);
  }
}

}  // namespace ReaderUtils
