#pragma once
#include <pcl/Button.h>
#include <pcl/ProcessInterface.h>
#include <memory>
#include <pcl/ComboBox.h>

namespace astrotrails {
class RegisteredFrames final : public pcl::ProcessInterface {
public:
   explicit RegisteredFrames(pcl::MetaProcess& process);
   ~RegisteredFrames() override;

   pcl::IsoString Id() const override { return "AstroTrails"; }
   pcl::MetaProcess* Process() const override { return &process_; }
   pcl::InterfaceFeatures Features() const override { return pcl::InterfaceFeature::None; }
   bool IsInstanceGenerator() const override { return false; }
   bool Launch(const pcl::MetaProcess&, const pcl::ProcessImplementation*, bool&, unsigned&) override;

private:
   struct Controls;
   pcl::MetaProcess& process_;
   std::unique_ptr<Controls> controls_;
   void Browse(pcl::Button&, bool);
   void Refresh(pcl::Button&, bool);
   void Analyze(pcl::Button&, bool);
   void Review(pcl::Button&, bool);
   void StopScan(pcl::Button&, bool);
   void Export(pcl::Button&, bool);
   void OpenSession(pcl::Button&, bool);
   void BuildComposite(pcl::Button&,bool);
   void ToggleLanguage(pcl::Button&, bool);
   void UpdateLabels();
   bool CanReset();
   void ResetSelection();
   void Populate();
   void Render();
   void Select(pcl::ComboBox&,int);
   void Navigate(pcl::Button&,bool);
   void Paint(pcl::Control&,const pcl::Rect&);
};
}
