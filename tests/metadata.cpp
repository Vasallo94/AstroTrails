#include <pcl/MetaModule.h>
#include <pcl/api/APIDefs.h>
#ifdef _WIN32
#include <windows.h>
#define RTLD_NOW 0
#define RTLD_LOCAL 0
static void* dlopen(const char* path,int) { return LoadLibraryA(path); }
static void* dlsym(void* lib,const char* name) { return reinterpret_cast<void*>(GetProcAddress(static_cast<HMODULE>(lib),name)); }
static const char* dlerror() { return "LoadLibrary failed"; }
#else
#include <dlfcn.h>
#endif
#include <cstdio>
#include <cstring>
#include <string>

int main(int argc, char** argv)
{
   if (argc != 3)
      return 2;
   void* lib = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
   if (!lib) {
      std::fprintf(stderr, "%s\n", dlerror());
      return 1;
   }
   using Install = int (*)(int);
   using Identify = unsigned (*)(api_module_description**, int);
   auto install = reinterpret_cast<Install>(dlsym(lib, "InstallPixInsightModule"));
   auto identify = reinterpret_cast<Identify>(dlsym(lib, "IdentifyPixInsightModule"));
   if (!install || !identify || !dlsym(lib, "InitializePixInsightModule"))
      return 3;
   const int mode = std::strcmp(argv[2], "full") == 0 ? pcl::InstallMode::FullInstall
                                                        : pcl::InstallMode::QueryModuleInfo;
   if (install(mode) != 0)
      return 4;
   api_module_description* info = nullptr;
   if (identify(&info, 0) || identify(&info, 1) || !info)
      return 5;
   bool valid = info->name && info->versionInfo && info->originalFileName &&
      std::strcmp(info->name, "AstroTrails") == 0 &&
      std::strcmp(info->versionInfo, "PIXINSIGHT_MODULE_VERSION_00.08.00.0001.eng.exp") == 0 &&
      std::u16string(info->originalFileName) == ASTROTRAILS_FILE &&
      info->apiVersion != 0;
   if (valid)
      std::printf("%s %s API %x (%s)\n", info->name, info->versionInfo, info->apiVersion, argv[2]);
   if (identify(&info, 255))
      return 6;
   return valid ? 0 : 7;
}
