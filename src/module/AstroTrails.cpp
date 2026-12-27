#include <pcl/MetaModule.h>
#include <pcl/MetaProcess.h>
#include <pcl/ProcessImplementation.h>
#include "../interface/RegisteredFrames.h"

namespace astrotrails {
class Module final : public pcl::MetaModule {
public:
   const char* Version() const override {
      return PCL_MODULE_VERSION_S(00, 08, 00, 0001, eng, exp);
   }
   pcl::IsoString Name() const override { return "AstroTrails"; }
   pcl::String OriginalFileName() const override { return "AstroTrails-pxm.dylib"; }
   pcl::String Author() const override { return "Vasallo94"; }
   pcl::String Copyright() const override { return "Copyright (c) 2026 Vasallo94"; }
   pcl::String Description() const override {
      return "AstroTrails 0.8.0 - trail detection, resumable review and compositing. Development build.";
   }
   void GetReleaseDate(int& y, int& m, int& d) const override { y=2026; m=12; d=26; }
};

// Detection runs from the interface without changing any view.
class Instance final : public pcl::ProcessImplementation {
public:
   explicit Instance(const pcl::MetaProcess* process) : ProcessImplementation(process) {}
   bool CanExecuteGlobal(pcl::String& reason) const override {
      reason = "Use Detect trails in the AstroTrails interface.";
      return false;
   }
   bool CanExecuteOn(const pcl::View&, pcl::String& reason) const override {
      return CanExecuteGlobal(reason);
   }
   bool CanExecuteOn(const pcl::ImageVariant&, pcl::String& reason) const override {
      return CanExecuteGlobal(reason);
   }
};

class Process final : public pcl::MetaProcess {
public:
   pcl::IsoString Id() const override { return "AstroTrails"; }
   pcl::IsoString Categories() const override { return "AstroTrails"; }
   pcl::uint32 Version() const override { return 0x080; }
   pcl::String Description() const override {
      return "Find candidate trails in registered frames without modifying images.";
   }
   bool IsAssignable() const override { return false; }
   bool PrefersGlobalExecution() const override { return true; }
   pcl::ProcessInterface* DefaultInterface() const override { return interface; }
   Instance* Create() const override { return new Instance(this); }
   Instance* Clone(const pcl::ProcessImplementation& source) const override {
      auto original = dynamic_cast<const Instance*>(&source);
      return original ? new Instance(*original) : nullptr;
   }
   RegisteredFrames* interface = nullptr;
};
}

PCL_MODULE_EXPORT int InstallPixInsightModule(int mode)
{
   try {
      new astrotrails::Module;
      if (mode == pcl::InstallMode::FullInstall) {
         auto process = new astrotrails::Process;
         process->interface = new astrotrails::RegisteredFrames(*process);
      }
      return 0;
   } catch (...) {
      return 1;
   }
}
