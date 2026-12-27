#pragma once
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

namespace astrotrails {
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
