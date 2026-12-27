#include "Detection.h"
#include <pcl/XISF.h>
#include <pcl/FileFormat.h>
#include <pcl/FileFormatInstance.h>
#include <pcl/Exception.h>
#include <pcl/Image.h>
#include <stdexcept>

namespace astrotrails {
Plane LoadPlane(const std::filesystem::path& dir,const Frame& f,int requested) {
   auto path=dir/FromUtf8(f.file);
   const bool full=requested>=0;
   const int channel=full?requested:(f.channels==3?1:0);
   if(channel>=f.channels)throw std::runtime_error("Invalid channel");
   auto name=pcl::String::UTF8ToUTF16(Utf8(path).c_str());
   auto ext=pcl::String::UTF8ToUTF16(Utf8(path.extension()).c_str()).Lowercase();
   try {
      if(ext==".xisf") {
         pcl::XISFReader reader;
         pcl::XISFOptions options;
         options.verbosity=0;
         reader.SetOptions(options);
         reader.Open(name);
         auto info=reader.ImageInfo();
         if(reader.NumberOfImages()!=1 || info.width!=f.width || info.height!=f.height ||
            info.numberOfChannels!=f.channels) throw std::runtime_error("Image changed");
         Plane data(size_t(f.width)*f.height);
         reader.ReadSamples(data.data(),0,f.height,channel);
         if(full)return data;
         return Bin(data.data(),f.width,f.height);
      }
      pcl::FileFormatInstance reader{pcl::FileFormat(ext,true)};
      pcl::ImageDescriptionArray images;
      pcl::FImage image;
      if(!reader.Open(images,name,"verbosity 0 non-interactive") || images.Length()!=1 ||
         !reader.ReadImage(image) || image.Width()!=f.width || image.Height()!=f.height ||
         image.NumberOfChannels()!=f.channels) throw std::runtime_error("Cannot read image");
      auto p=image.PixelData(channel);
      if(full)return Plane(p,p+size_t(f.width)*f.height);
      return Bin(p,f.width,f.height);
   } catch(const pcl::Exception& e) { throw std::runtime_error(e.Message().ToUTF8().c_str()); }
}
}
