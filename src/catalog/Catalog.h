#pragma once
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

namespace astrotrails {
// File names are kept as UTF-8. Windows would convert plain strings to the local code page.
inline std::string Utf8(const std::filesystem::path& p) {
   auto s=p.generic_u8string();
   return {s.begin(),s.end()};
}
inline std::filesystem::path FromUtf8(const std::string& s) {
   return std::u8string(s.begin(),s.end());
}
struct Frame {
   std::string file, object, filter, date;
   int width=0, height=0, channels=0;
   double seconds=0;
   uintmax_t bytes=0;
   std::filesystem::file_time_type modified{};
};
struct Catalog {
   std::vector<Frame> frames;
   std::vector<std::string> errors;
   int skipped=0;
   std::string Report(bool spanish) const;
};
using Progress = std::function<void(size_t, size_t)>;
Catalog Scan(const std::filesystem::path&, Progress progress = {});
}
