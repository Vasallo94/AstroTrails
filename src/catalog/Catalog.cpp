#include "Catalog.h"
#include <pcl/XISF.h>
#include <pcl/Exception.h>
#ifdef ASTROTRAILS_HOST
#include <pcl/FileFormatInstance.h>
#include <pcl/FileFormat.h>
#endif
#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <sstream>

namespace astrotrails {
namespace fs = std::filesystem;

static Frame Read(const fs::path& path, const std::string& ext)
{
   Frame f;
   f.file = path.filename().string();
   f.bytes=fs::file_size(path);
   f.modified=fs::last_write_time(path);
   auto name = pcl::String::UTF8ToUTF16(path.c_str());
   pcl::ImageInfo info;
   pcl::FITSKeywordArray keys;
   if (ext == ".xisf") {
      pcl::XISFReader reader;
      pcl::XISFOptions options;
      options.verbosity = 0;
      reader.SetOptions(options);
      reader.Open(name);
      if (reader.NumberOfImages()!=1)
         throw std::runtime_error("Expected one image");
      info = reader.ImageInfo();
      f.seconds = reader.ImageOptions().exposure;
      keys = reader.ReadFITSKeywords();
   }
#ifdef ASTROTRAILS_HOST
   else {
      pcl::FileFormatInstance reader{pcl::FileFormat(ext.c_str(), true)};
      pcl::ImageDescriptionArray images;
      if (!reader.Open(images,name,"verbosity 0") || images.Length()!=1)
         throw std::runtime_error("Expected one readable image");
      info = images[0].info;
      f.seconds = images[0].options.exposure;
      reader.ReadFITSKeywords(keys);
   }
#else
   else throw std::runtime_error("Requires PixInsight");
#endif
   f.width=info.width;
   f.height=info.height;
   f.channels=info.numberOfChannels;
   if (f.width<=0 || f.height<=0 ||
       !((f.channels==1 && info.colorSpace==pcl::ColorSpace::Gray) ||
         (f.channels==3 && info.colorSpace==pcl::ColorSpace::RGB)))
      throw std::runtime_error("Expected mono or RGB without alpha");
   for (const auto& k : keys) {
      auto value = [&] { return std::string(k.StripValueDelimiters().Trimmed().c_str()); };
      if (k.name=="OBJECT") f.object=value();
      if (k.name=="FILTER") f.filter=value();
      if (k.name=="DATE-OBS") f.date=value();
      if (k.name=="EXPTIME" || (k.name=="EXPOSURE" && !(f.seconds>0))) {
         double t;
         if (k.GetNumericValue(t)) f.seconds=t;
      }
   }
   if (!std::isfinite(f.seconds) || f.seconds<0) f.seconds=0;
   return f;
}

Catalog Scan(const fs::path& dir, Progress progress)
{
   Catalog c;
   std::vector<fs::path> paths;
   for (const auto& e : fs::directory_iterator(dir)) {
      if (e.is_symlink() || !e.is_regular_file() || e.path().filename().string().starts_with('.'))
         continue;
      paths.push_back(e.path());
   }
   std::sort(paths.begin(),paths.end());
   size_t n=0;
   for (const auto& p : paths) {
      if (progress && n%16==0) progress(n,paths.size());
      ++n;
      auto ext=p.extension().string();
      for (char& ch : ext) if (ch>='A' && ch<='Z') ch+='a'-'A';
      if (ext!=".xisf" && ext!=".fits" && ext!=".fit" && ext!=".fts" && ext!=".tif" && ext!=".tiff") {
         ++c.skipped;
         continue;
      }
      try { c.frames.push_back(Read(p,ext)); }
      catch (const pcl::Exception& e) { c.errors.push_back(p.filename().string()+" — "+e.Message().ToUTF8().c_str()); }
      catch (const std::exception& e) { c.errors.push_back(p.filename().string()+" — "+e.what()); }
   }
   std::sort(c.frames.begin(),c.frames.end(),[](const Frame& a,const Frame& b){
      return std::tie(a.date,a.file)<std::tie(b.date,b.file);
   });
   return c;
}

std::string Catalog::Report(bool es) const
{
   std::ostringstream s;
   s << frames.size() << (es?" tomas   ·   ":" frames   ·   ") << skipped
     << (es?" omitidos   ·   ":" skipped   ·   ") << errors.size() << (es?" errores":" errors") << "\n";
   using Group=std::tuple<std::string,std::string,int,int,int,double>;
   std::map<Group,int> groups;
   std::set<std::tuple<int,int,int>> sizes;
   std::set<std::string> objects;
   int missing=0;
   for (auto& f:frames) {
      ++groups[{f.object,f.filter,f.width,f.height,f.channels,f.seconds}];
      sizes.emplace(f.width,f.height,f.channels);
      if (!f.object.empty()) objects.insert(f.object);
      if (f.date.empty()) ++missing;
   }
   if (frames.empty()) s << (es?"Sin imágenes legibles.":"No readable images.") << "\n";
   if (sizes.size()>1 || objects.size()>1)
      s << (es?"Atención: distintos objetos o geometrías.":"Warning: mixed targets or geometries.") << "\n";
   for (auto& [g,count]:groups) {
      auto& [obj,filter,w,h,ch,t]=g;
      s << "\n" << (obj.empty()?"—":obj) << "  " << filter << "   " << w << " × " << h
        << (ch==1?" mono":" RGB") << "   ·   " << count << " × ";
      if (t>0) s << t << " s"; else s << "? s";
   }
   if (missing) s << "\n" << (es?"Sin DATE-OBS: ":"Missing DATE-OBS: ") << missing;
   if (!frames.empty() && missing==0) s << "\n\n" << frames.front().date << "  →  " << frames.back().date;
   for (auto& e:errors) s << "\n! " << e;
   return s.str();
}
}
