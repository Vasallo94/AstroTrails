#include "RegisteredFrames.h"
#include "../catalog/Catalog.h"
#include "../detection/Detection.h"
#include <cstdio>
#include <fstream>
#include "Selection.h"
#include "Alignment.h"
#include <pcl/ViewList.h>
#include <pcl/SpinBox.h>
#include <pcl/ImageWindow.h>
#include <pcl/AutoViewLock.h>
#include <pcl/ICCProfile.h>
#include <algorithm>
#include <pcl/Graphics.h>
#include <pcl/MessageBox.h>
#include <pcl/TextBox.h>
#include <pcl/Edit.h>
#include <pcl/FileDialog.h>
#include <pcl/Label.h>
#include <pcl/MetaProcess.h>
#include <pcl/PushButton.h>
#include <pcl/Sizer.h>
#include <CoreFoundation/CoreFoundation.h>

namespace astrotrails {
// Spanish when it is the preferred macOS language, English otherwise.
static bool PrefersSpanish() {
   auto languages=CFLocaleCopyPreferredLanguages();
   bool spanish=languages && CFArrayGetCount(languages)>0 &&
      CFStringHasPrefix(static_cast<CFStringRef>(CFArrayGetValueAtIndex(languages,0)),CFSTR("es"));
   if(languages)CFRelease(languages);
   return spanish;
}
struct RegisteredFrames::Controls {
   pcl::VerticalSizer layout;
   pcl::HorizontalSizer heading, input, actions;
   pcl::Label title, caption, status;
   pcl::Edit folder;
   pcl::PushButton browse, language, scan;
   pcl::PushButton detect, review, cancel, save, open, snapshot, color;
   pcl::HorizontalSizer navigation, decisions, detailRow;
   pcl::HorizontalSizer sources,output;
   pcl::Label baseLabel,referenceLabel,opacityLabel;
   pcl::ViewList base,reference;
   pcl::SpinBox opacity;
   pcl::PushButton compose;
   pcl::ComboBox filter,items,detail;
   pcl::PushButton prev,next,keep,reject,reset,guides;
   pcl::Label info,counts,hint;
   pcl::Edit name;
   pcl::Control canvas;
   pcl::Bitmap overview{previewWidth,previewHeight},zoom{previewWidth,previewHeight};
   Selection selection;
   Profiles planes;
   bool rgb=false;
   std::string cached;
   bool ready=false,lines=true;
   Results results;
   bool running=false, stop=false, analyzed=false;
   pcl::TextBox result;
   Catalog catalog;
   bool scanned=false, failed=false;
   bool spanish = PrefersSpanish();
};

RegisteredFrames::RegisteredFrames(pcl::MetaProcess& process) : process_(process) {}
RegisteredFrames::~RegisteredFrames() = default;

bool RegisteredFrames::Launch(const pcl::MetaProcess& process,
                              const pcl::ProcessImplementation*, bool& dynamic, unsigned&)
{
   dynamic = false;
   if (&process != &process_)
      return false;
   if (!controls_) {
      controls_ = std::make_unique<Controls>();
      auto& c = *controls_;
      SetWindowTitle("AstroTrails");
      c.title.EnableRichText();
      c.title.SetText("<b>AstroTrails</b> &nbsp; 0.8.0");
      c.open.OnClick(static_cast<pcl::Button::click_event_handler>(&RegisteredFrames::OpenSession),*this);
      c.snapshot.OnClick(static_cast<pcl::Button::click_event_handler>(&RegisteredFrames::Export),*this);
      c.review.OnClick(static_cast<pcl::Button::click_event_handler>(&RegisteredFrames::Review), *this);
      c.result.SetReadOnly();
      c.result.SetScaledMinSize(680,90);
      c.name.SetReadOnly();
      c.canvas.SetScaledFixedSize(previewWidth,previewHeight*2+4);
      c.canvas.OnPaint(static_cast<pcl::Control::paint_event_handler>(&RegisteredFrames::Paint),*this);
      for(auto b:{&c.prev,&c.next,&c.keep,&c.reject,&c.reset,&c.guides,&c.color})
         b->OnClick(static_cast<pcl::Button::click_event_handler>(&RegisteredFrames::Navigate),*this);
      for(auto box:{&c.filter,&c.items,&c.detail})
         box->OnItemSelected(static_cast<pcl::ComboBox::item_event_handler>(&RegisteredFrames::Select),*this);
      for(int n=0;n<=100;n+=10)c.detail.AddItem(pcl::String().Format("%d%%",n));
      c.detail.SetCurrentItem(5);
      c.detect.OnClick(static_cast<pcl::Button::click_event_handler>(&RegisteredFrames::Analyze), *this);
      c.cancel.OnClick(static_cast<pcl::Button::click_event_handler>(&RegisteredFrames::StopScan), *this);
      c.save.OnClick(static_cast<pcl::Button::click_event_handler>(&RegisteredFrames::Export), *this);
      c.scan.Disable();
      c.scan.OnClick(static_cast<pcl::Button::click_event_handler>(&RegisteredFrames::Refresh), *this);
      c.folder.SetReadOnly();
      c.folder.SetScaledMinWidth(360);
      c.browse.OnClick(static_cast<pcl::Button::click_event_handler>(&RegisteredFrames::Browse), *this);
      c.language.OnClick(static_cast<pcl::Button::click_event_handler>(&RegisteredFrames::ToggleLanguage), *this);
      c.layout.SetMargin(12);
      c.layout.SetSpacing(8);
      c.heading.Add(c.title);
      c.heading.AddStretch();
      c.heading.SetSpacing(6);
      c.heading.Add(c.open);
      c.heading.Add(c.snapshot);
      c.heading.Add(c.language);
      c.input.SetSpacing(6);
      c.input.Add(c.folder, 1);
      c.input.Add(c.browse);
      c.input.Add(c.scan);
      c.layout.Add(c.heading);
      c.layout.Add(c.caption);
      c.layout.Add(c.input);
      c.layout.Add(c.status);
      c.layout.Add(c.result,1);
      c.actions.SetSpacing(6);
      c.actions.Add(c.detect);
      c.actions.Add(c.review);
      c.actions.Add(c.cancel);
      c.actions.AddStretch();
      c.actions.Add(c.save);
      c.layout.Add(c.actions);
      c.navigation.SetSpacing(6);
      c.navigation.Add(c.filter);
      c.navigation.Add(c.items,1);
      c.navigation.Add(c.prev);
      c.navigation.Add(c.next);
      c.layout.Add(c.navigation);
      c.layout.Add(c.name);
      c.layout.Add(c.info);
      c.detailRow.SetSpacing(6);
      c.detailRow.Add(c.hint);
      c.detailRow.Add(c.detail);
      c.detailRow.AddStretch();
      c.detailRow.Add(c.color);
      c.detailRow.Add(c.guides);
      c.layout.Add(c.detailRow);
      c.layout.Add(c.canvas);
      c.decisions.SetSpacing(6);
      c.decisions.Add(c.keep);
      c.decisions.Add(c.reject);
      c.decisions.Add(c.reset);
      c.decisions.AddStretch();
      c.decisions.Add(c.counts);
      c.layout.Add(c.decisions);
      c.sources.SetSpacing(6);
      c.sources.Add(c.baseLabel);
      c.sources.Add(c.base,1);
      c.sources.Add(c.referenceLabel);
      c.sources.Add(c.reference,1);
      c.base.GetMainViews();
      c.reference.GetMainViews();
      c.layout.Add(c.sources);
      c.output.SetSpacing(6);
      c.output.Add(c.opacityLabel);
      c.opacity.SetRange(1,100);
      c.opacity.SetValue(100);
      c.output.Add(c.opacity);
      c.output.AddStretch();
      c.output.Add(c.compose);
      c.compose.OnClick(static_cast<pcl::Button::click_event_handler>(&RegisteredFrames::BuildComposite),*this);
      c.layout.Add(c.output);
      SetSizer(c.layout);
      UpdateLabels();
      AdjustToContents();
      SetMinSize();
   }
   return true;
}

void RegisteredFrames::UpdateLabels()
{
   auto& c = *controls_;
   c.hint.SetText(c.spanish?u"Arriba · recorrido completo     Abajo · detalle en":u"Top · full trail     Bottom · detail at");
   Populate();
   c.language.SetText(c.spanish ? u"English" : u"Español");
   c.caption.SetText(c.spanish ? "Carpeta de tomas registradas" : "Registered frames folder");
   c.browse.SetText(c.spanish ? "Elegir..." : "Browse...");
   c.scan.SetText(c.spanish ? u"Volver a leer" : u"Rescan");
   c.detect.SetText(c.spanish ? u"Detectar trazas" : u"Detect trails");
   c.cancel.SetText(c.spanish ? u"Cancelar" : u"Cancel");
   c.save.SetText(c.spanish ? u"Exportar CSV…" : u"Export CSV…");
   c.open.SetText(c.spanish ? u"Abrir sesión…" : u"Open session…");
   c.snapshot.SetText(c.spanish ? u"Guardar sesión…" : u"Save session…");
   c.open.Enable(!c.running && !c.catalog.frames.empty());
   c.snapshot.Enable(!c.running && !c.results.trails.empty());
   c.browse.Enable(!c.running);
   c.scan.Enable(!c.running && c.scanned);
   c.language.Enable(!c.running);
   c.detect.Enable(!c.running && !c.catalog.frames.empty());
   c.cancel.Enable(c.running);
   c.review.SetText(c.spanish ? u"Validar a resolución completa" : u"Validate at full resolution");
   c.review.Enable(!c.running && !c.results.trails.empty());
   c.save.Enable(!c.running && !c.results.trails.empty());
   c.status.SetText(c.spanish ? u"Mínimo 3 tomas por grupo · Trazas rectas de 300 px o más · Filtro de bordes"
                              : u"At least 3 frames per group · Straight trails of 300 px or more · Edge filtering");
   if (c.failed)
      c.result.SetPlainText(pcl::String(c.spanish ? u"No se pudo leer la carpeta. Comprueba el acceso." : u"Cannot read folder. Check access."));
   else if (c.scanned) {
      if(!c.analyzed)c.result.SetPlainText(pcl::String::UTF8ToUTF16(c.catalog.Report(c.spanish).c_str()));
   }
   else
      c.result.SetPlainText(pcl::String(c.spanish ? u"Elige una carpeta para agrupar las tomas por objeto, filtro y exposición."
                                                : u"Choose a folder to group frames by target, filter and exposure."));
}

void RegisteredFrames::ToggleLanguage(pcl::Button&, bool)
{
   controls_->spanish = !controls_->spanish;
   UpdateLabels();
}

void RegisteredFrames::Browse(pcl::Button&, bool)
{
   auto& c = *controls_;
   pcl::GetDirectoryDialog dialog;
   dialog.SetCaption(c.caption.Text());
   if (!c.folder.Text().IsEmpty())
      dialog.SetInitialPath(c.folder.Text());
   if (dialog.Execute()) {
      if(!CanReset())return;
      c.selection.dirty=false;
      c.folder.SetText(dialog.Directory());
      Refresh(c.scan,false);
   }
}

void RegisteredFrames::Refresh(pcl::Button&, bool)
{
   auto& c=*controls_;
   if(!CanReset())return;
   c.running=true;
   c.result.SetText(pcl::String());
   c.base.SelectView(pcl::View::Null());
   c.reference.SelectView(pcl::View::Null());
   c.catalog={};
   c.results={};
   c.analyzed=false;
   c.failed=false;
   ResetSelection();
   UpdateLabels();
   c.cancel.Disable();
   try {
      c.catalog=Scan(c.folder.Text().ToUTF8().c_str(),[&](size_t n,size_t total){
         c.status.SetText(pcl::String().Format(c.spanish ? "Leyendo archivos: %zu / %zu" : "Reading files: %zu / %zu",n,total));
         ProcessEvents(true);
      });
   } catch (const std::exception&) {
      c.failed=true;
   }
   c.running=false;
   c.scanned=true;
   c.scan.Enable();
   UpdateLabels();
}

void RegisteredFrames::Analyze(pcl::Button&, bool)
{
   auto& c=*controls_;
   if(c.running || c.catalog.frames.empty() || !CanReset()) return;
   c.stop=false;
   c.running=true;
   c.analyzed=false;
   c.results={};
   ResetSelection();
   UpdateLabels();
   try {
      std::filesystem::path dir(c.folder.Text().ToUTF8().c_str());
      c.results=Detect(c.catalog,[&](const Frame& f){return LoadPlane(dir,f);},
         [&](size_t n,size_t total){
            c.status.SetText(pcl::String().Format(c.spanish ? "Analizando: %zu / %zu" : "Scanning: %zu / %zu",n,total));
            ProcessEvents();
            return !c.stop;
         });
      c.analyzed=true;
      ResetSelection();
   } catch(...) {
      c.running=false;
      UpdateLabels();
      throw;
   }
   c.running=false;
   UpdateLabels();
}

void RegisteredFrames::Review(pcl::Button&, bool)
{
   auto& c=*controls_;
   if(c.running || c.results.trails.empty())return;
   c.stop=false;
   c.running=true;
   c.cached.clear();
   c.planes={};
   UpdateLabels();
   try {
      std::filesystem::path dir(c.folder.Text().ToUTF8().c_str());
      Validate(c.results,c.catalog,[&](const Frame& f,int channel){return LoadPlane(dir,f,channel);},
         [&](size_t n,size_t total){
            c.status.SetText(pcl::String().Format(c.spanish ? "Validando: %zu / %zu" : "Validating: %zu / %zu",n,total));
            ProcessEvents();
            return !c.stop;
         });
   } catch(...) {
      c.running=false;
      UpdateLabels();
      throw;
   }
   if(c.selection.filter==Filter::Review || c.selection.filter==Filter::Double)
      c.selection.Show(c.results,c.selection.filter);
   c.running=false;
   UpdateLabels();
}

bool RegisteredFrames::CanReset() {
   auto& c=*controls_;
   if(c.running)return false;
   if(!c.selection.dirty)return true;
   return pcl::MessageBox(c.spanish?u"Se perderán las decisiones sin exportar. ¿Continuar?"
                                  :u"Unexported decisions will be lost. Continue?",
      "AstroTrails",pcl::StdIcon::Warning,pcl::StdButton::Yes,pcl::StdButton::No,
      pcl::StdButton::NoButton,1,1).Execute()==pcl::StdButton::Yes;
}

void RegisteredFrames::ResetSelection() {
   auto& c=*controls_;
   c.cached.clear();
   c.planes={};
   c.selection.Reset(c.results);
}

static const char* LabelFor(const Results& r,size_t i,bool es) {
   std::string status=i<r.evidence.size()?r.evidence[i].Status():"pending";
   if(status=="strong")return es?"Alta":"High";
   if(status=="supported")return es?"Media":"Moderate";
   if(status=="moving_pair" || status=="pair")return es?"Posible doble":"Possible pair";
   if(status=="pending")return es?"Sin validar":"Unvalidated";
   return es?"Revisar":"Review";
}

void RegisteredFrames::Populate() {
   auto& c=*controls_;
   auto& s=c.selection;
   bool es=c.spanish;
   c.filter.Clear();
   for(auto label:es?std::array{"Todas","Pendientes","Aceptadas","Descartadas","Revisar y dobles","Posibles dobles"}
                    :std::array{"All","Pending","Accepted","Rejected","Review and pairs","Possible pairs"})
      c.filter.AddItem(label);
   c.filter.SetCurrentItem(int(s.filter));
   c.items.Clear();
   for(auto i:s.visible) {
      auto& l=c.results.trails[i].line;
      auto mark=s.choices[i]==Choice::Keep?"[+]":s.choices[i]==Choice::Reject?"[-]":"[ ]";
      c.items.AddItem(pcl::String().Format("%s  #%zu   %s   %.0f px",mark,i+1,LabelFor(c.results,i,es),l.t1-l.t0));
   }
   c.filter.Enable(!c.running && !s.choices.empty());
   c.keep.SetText(es?u"Aceptar":u"Accept");
   c.reject.SetText(es?u"Descartar":u"Reject");
   c.reset.SetText(es?u"Pendiente":u"Pending");
   c.prev.SetText(es?u"Anterior":u"Previous");
   c.next.SetText(es?u"Siguiente":u"Next");
   c.guides.SetText(c.lines?(es?u"Ocultar guías":u"Hide guides"):(es?u"Mostrar guías":u"Show guides"));
   auto kept=std::count(s.choices.begin(),s.choices.end(),Choice::Keep);
   c.baseLabel.SetText(es?u"Foto procesada":u"Processed image");
   c.referenceLabel.SetText(es?u"Integración lineal":u"Linear integration");
   c.opacityLabel.SetText(es?u"Opacidad (%)":u"Opacity (%)");
   c.compose.SetText(es?u"Crear montaje, trazas y máscara":u"Create composite, trails and mask");
   c.compose.Enable(!c.running && kept>0);
   c.base.Enable(!c.running);
   c.reference.Enable(!c.running);
   c.opacity.Enable(!c.running);
   auto rejected=std::count(s.choices.begin(),s.choices.end(),Choice::Reject);
   c.counts.SetText(pcl::String().Format(es?"Aceptadas %zu    Descartadas %zu    Pendientes %zu":"Accepted %zu    Rejected %zu    Pending %zu",
      size_t(kept),size_t(rejected),s.choices.size()-kept-rejected));
   Render();
}

void RegisteredFrames::Render() {
   auto& c=*controls_;
   auto& s=c.selection;
   bool es=c.spanish, has=!s.visible.empty() && !c.running;
   c.prev.Enable(has && s.pos>0);
   c.next.Enable(has && s.pos+1<s.visible.size());
   c.items.Enable(has);
   c.items.SetCurrentItem(has?int(s.pos):-1);
   c.guides.Enable(has);
   c.color.Disable();
   c.color.SetText(c.rgb?(es?u"Ver G":u"Show G"):(es?u"Ver RGB":u"Show RGB"));
   if(c.analyzed) {
      auto report=c.catalog.Report(es)+"\n\n"+c.results.Summary(es,has?s.visible[s.pos]:c.results.trails.size());
      c.result.SetPlainText(pcl::String::UTF8ToUTF16(report.c_str()));
      c.result.End();
   }
   c.detail.Enable(has);
   c.ready=false;
   c.name.SetText(pcl::String());
   c.info.SetText(c.running?(es?u"Procesando…":u"Processing…"):
      s.choices.empty()?(es?u"Detecta trazas para iniciar la revisión visual.":u"Detect trails to begin visual review."):
                        (es?u"Sin candidatas en este filtro.":u"No candidates in this filter."));
   if(has) {
      size_t i=s.visible[s.pos];
      const auto& d=c.results.trails[i];
      auto& l=d.line;
      c.name.SetText(pcl::String::UTF8ToUTF16(d.file.c_str()));
      try {
         auto it=std::find_if(c.catalog.frames.begin(),c.catalog.frames.end(),[&](const Frame& f){return f.file==d.file;});
         if(it==c.catalog.frames.end())throw std::runtime_error("Missing frame");
         bool rgb=c.rgb && it->channels==3;
         c.color.Enable(it->channels==3);
         if(it->channels==1)c.color.SetText("Mono");
         auto dir=std::filesystem::path(c.folder.Text().ToUTF8().c_str());
         int primary=it->channels==3?1:0;
         if(c.cached!=d.file) {
            c.cached.clear();
            c.planes={};
            c.planes[primary]=LoadPlane(dir,*it,primary);
            c.cached=d.file;
         }
         if(rgb)for(int k:{0,2})
            if(c.planes[k].empty())c.planes[k]=LoadPlane(dir,*it,k);
         auto draw=[&](pcl::Bitmap& bitmap,int detail){
            auto pixels=rgb?ColorPreview(c.planes,it->width,it->height,l,detail,c.lines)
                           :Preview(c.planes[primary],it->width,it->height,l,detail,c.lines);
            for(int y=0;y<previewHeight;++y)
               std::copy_n(pixels.data()+previewWidth*y,previewWidth,bitmap.ScanLine(y));
         };
         draw(c.overview,-1);
         draw(c.zoom,c.detail.CurrentItem());
         auto state=s.choices[i]==Choice::Keep?(es?"Aceptada":"Accepted"):
                    s.choices[i]==Choice::Reject?(es?"Descartada":"Rejected"):(es?"Pendiente":"Pending");
         auto info=pcl::String().Format("%zu / %zu   %s   |   %s   |   (%.0f, %.0f) - (%.0f, %.0f)   |   %s",
            s.pos+1,s.visible.size(),state,LabelFor(c.results,i,es),l.X(l.t0),l.Y(l.t0),l.X(l.t1),l.Y(l.t1),rgb?"RGB":it->channels==3?"G":"Mono");
         if(i<c.results.evidence.size()) {
            auto& e=c.results.evidence[i];
            if(e.usable)info+=pcl::String().Format(es?"   |   Tramos %d/%d":"   |   Slices %d/%d",e.signal,e.usable);
            if(std::string(e.Status())=="moving_pair")info+=pcl::String().Format("   |   %d px",e.gapPx);
         }
         c.info.SetText(info);
         c.ready=true;
      } catch(...) {
         c.info.SetText(es?u"No se pudo leer la vista previa. Comprueba el archivo.":u"Preview unavailable. Check the source file.");
      }
   }
   c.keep.Enable(c.ready);
   c.reject.Enable(c.ready);
   c.reset.Enable(has);
   c.canvas.Update();
}

void RegisteredFrames::Paint(pcl::Control& sender,const pcl::Rect&) {
   auto& c=*controls_;
   pcl::Graphics g(sender);
   g.FillRect(sender.BoundsRect(),pcl::Brush(0xff101923));
   if(c.ready) {
      int mid=sender.Height()/2;
      g.DrawScaledBitmap(0,0,sender.Width(),mid-2,c.overview);
      g.DrawScaledBitmap(0,mid+2,sender.Width(),sender.Height(),c.zoom);
   }
}

void RegisteredFrames::Select(pcl::ComboBox& sender,int item) {
   auto& c=*controls_;
   if(c.running || item<0)return;
   if(&sender==&c.filter) {
      c.selection.Show(c.results,Filter(item));
      Populate();
   } else {
      if(&sender==&c.items && size_t(item)<c.selection.visible.size())c.selection.pos=item;
      Render();
   }
}

void RegisteredFrames::Navigate(pcl::Button& sender,bool) {
   auto& c=*controls_;
   auto& s=c.selection;
   if(c.running || s.visible.empty())return;
   if(&sender==&c.prev && s.pos>0)--s.pos;
   else if(&sender==&c.next && s.pos+1<s.visible.size())++s.pos;
   else if(&sender==&c.color)c.rgb=!c.rgb;
   else if(&sender==&c.guides) {
      c.lines=!c.lines;
      Populate();
      return;
   } else if(&sender==&c.keep || &sender==&c.reject || &sender==&c.reset) {
      if(!c.ready && &sender!=&c.reset)return;
      s.Decide(c.results,&sender==&c.keep?Choice::Keep:&sender==&c.reject?Choice::Reject:Choice::Pending);
      Populate();
      return;
   }
   Render();
}

void RegisteredFrames::StopScan(pcl::Button&, bool) { controls_->stop=true; }

static Plane ReadChannel(const pcl::ImageVariant& image,int channel) {
   pcl::Image copy;
   pcl::ImageVariant dest(&copy);
   dest.AssignImage(image,pcl::Rect(image.Width(),image.Height()),channel,channel);
   const auto& pixels=copy;
   return Plane(pixels.PixelData(),pixels.PixelData()+size_t(image.Width())*image.Height());
}

void RegisteredFrames::BuildComposite(pcl::Button&,bool) {
   auto& c=*controls_;
   if(c.running)return;
   bool es=c.spanish;
   auto base=c.base.CurrentView(),ref=c.reference.CurrentView();
   if(base.IsNull() || ref.IsNull() || base==ref || !base.CanRead() || !ref.CanRead()) {
      c.status.SetText(es?u"Elige dos vistas distintas disponibles y alineadas.":u"Choose two available, distinct, aligned views.");
      return;
   }
   c.stop=false;
   c.running=true;
   c.cached.clear();
   c.planes={};
   UpdateLabels();
   std::vector<pcl::ImageWindow> windows;
   pcl::String message;
   std::string misaligned;
   try {
      windows.reserve(3);
      auto dir=std::filesystem::path(c.folder.Text().ToUTF8().c_str());
      int w,h,n;
      pcl::ICCProfile profile;
      bool hasProfile=false;
      Layers layers;
      Offset offset;
      bool uncalibrated=false;
      {
         pcl::AutoViewLock lockBase(base),lockRef(ref);
         auto photo=base.Image(),linear=ref.Image();
         w=photo.Width();h=photo.Height();n=photo.NumberOfChannels();
         if(w!=linear.Width() || h!=linear.Height() || photo.IsComplexSample() || linear.IsComplexSample() ||
            photo.NumberOfAlphaChannels() || linear.NumberOfAlphaChannels() ||
            (n!=1 && n!=3) || (linear.NumberOfChannels()!=1 && linear.NumberOfChannels()!=3))
            throw std::invalid_argument("Inputs");
         std::vector<Plane> master;
         master.push_back(ReadChannel(linear,linear.IsColor()?1:0));
         offset=Match(master[0],ReadChannel(photo,photo.IsColor()?1:0),w,h,true);
         // Color needs three channels everywhere and stars for the white balance.
         std::array<double,3> gain{};
         if(n==3 && linear.IsColor() && std::none_of(c.catalog.frames.begin(),c.catalog.frames.end(),[](auto& f){return f.channels!=3;})) {
            master.insert(master.begin(),ReadChannel(linear,0));
            master.push_back(ReadChannel(linear,2));
            gain=StarBalance(master,w,h);
            uncalibrated=!gain[1];
            if(uncalibrated)master={std::move(master[1])};
         }
         const bool rgb=master.size()==3;
         layers=Compose(c.catalog,c.results,c.selection,w,h,master,gain,[&](const Frame& f,int k){
            if(std::filesystem::file_size(dir/f.file)!=f.bytes || std::filesystem::last_write_time(dir/f.file)!=f.modified)
               throw std::runtime_error("Frame changed");
            auto sub=LoadPlane(dir,f,rgb?k:f.channels==3?1:0);
            if(rgb && k!=1)return sub;
            misaligned=f.file;
            auto shift=Match(master[k],sub,w,h,false);
            if(shift.x || shift.y)throw AlignmentError("Registration");
            misaligned.clear();
            return sub;
         },[&](size_t i,size_t total){
            c.status.SetText(pcl::String().Format(es?"Montaje %zu / %zu":"Compositing %zu / %zu",i+1,total));
            ProcessEvents();
            return !c.stop;
         });
         if(c.stop)throw std::runtime_error("Cancelled");
         if(!layers.used.empty()) {
            for(auto& plane:layers.trails)MapLayer(plane,w,h,offset);
            MapLayer(layers.mask,w,h,offset);
            hasProfile=base.Window().GetICCProfile(profile);
            auto create=[&](const char* id,const std::vector<const Plane*>& data){
               int channels=data.empty()?n:int(data.size());
               auto& win=windows.emplace_back(w,h,channels,32,true,channels==3,false,pcl::IsoString(id));
               if(win.IsNull())throw std::runtime_error("Window creation");
               auto view=win.MainView();
               pcl::AutoViewLock lock(view);
               auto image=view.Image();
               auto& dest=static_cast<pcl::Image&>(*image);
               if(!data.empty())for(int k=0;k<channels;++k)std::copy(data[k]->begin(),data[k]->end(),dest.PixelData(k));
               else for(int k=0;k<n;++k) {
                  auto pixels=ReadChannel(photo,k);
                  Screen(pixels.data(),layers.trails[rgb?k:0],c.opacity.Value()/100.);
                  std::copy(pixels.begin(),pixels.end(),dest.PixelData(k));
               }
            };
            std::vector<const Plane*> trails;
            for(auto& plane:layers.trails)trails.push_back(&plane);
            create("AstroTrails_Mask",{&layers.mask});
            create("AstroTrails_Layer",trails);
            create("AstroTrails_Composite",{});
         }
      }
      if(hasProfile) {
         windows.back().SetICCProfile(profile);
         if(layers.trails.size()==3)windows[1].SetICCProfile(profile);
      }
      for(auto& win:windows){win.Show();win.ZoomToFit();}
      message=pcl::String(es?u"Montadas ":u"Rendered ")+pcl::String(layers.used.size())
         +(es?u" · Sin señal suficiente ":u" · Insufficient signal ")+pcl::String(layers.omitted.size());
      message+=pcl::String().Format("  (%+d, %+d px)",offset.x,offset.y);
      if(offset.reverse)message+=u" + 180°";
      if(uncalibrated)message+=es?u" · Sin color: pocas estrellas":u" · No color: too few stars";
      if(!layers.omitted.empty()){
         pcl::String omitted=message+"\n";
         for(auto i:layers.omitted)omitted+=pcl::String().Format(" #%zu",i+1);
         pcl::MessageBox(omitted,"AstroTrails",pcl::StdIcon::Warning,pcl::StdButton::Ok).Execute();
      }
   } catch(const AlignmentError&) {
      if(misaligned.empty())
         message=es?u"La foto procesada no coincide con la integración lineal. Comprueba que sean del mismo campo."
                   :u"The processed image does not match the linear integration. Check that both show the same field.";
      else {
         message=es?u"Esta toma no está alineada con la integración. Descarta sus trazas o regístrala de nuevo:"
                   :u"This frame is not aligned with the integration. Reject its trails or register it again:";
         pcl::MessageBox(message+"\n"+pcl::String::UTF8ToUTF16(misaligned.c_str()),"AstroTrails",pcl::StdIcon::Warning,pcl::StdButton::Ok).Execute();
         message+=" "+pcl::String::UTF8ToUTF16(misaligned.c_str());
      }
   } catch(const std::invalid_argument&) {
      for(auto& win:windows)if(!win.IsNull())win.ForceClose();
      message=es?u"Usa un solo objeto, filtro y exposición. Comprueba tamaño y canales.":u"Use one target, filter and exposure. Check size and channels.";
   } catch(...) {
      for(auto& win:windows)if(!win.IsNull())win.ForceClose();
      message=c.stop?(es?u"Montaje cancelado.":u"Composite cancelled."):
         (es?u"No se pudo crear el montaje. Comprueba archivos, tamaño y canales.":u"Composite failed. Check files, dimensions and channels.");
   }
   c.running=false;
   UpdateLabels();
   c.status.SetText(message);
}

void RegisteredFrames::OpenSession(pcl::Button&,bool)
{
   auto& c=*controls_;
   if(c.running || c.catalog.frames.empty())return;
   pcl::OpenFileDialog dialog;
   dialog.SetFilter(pcl::FileFilter("AstroTrails",".at-session"));
   dialog.SetCaption(c.open.Text());
   if(!dialog.Execute() || !CanReset())return;
   try {
      std::ifstream file(dialog.FileName().ToUTF8().c_str(),std::ios::binary|std::ios::ate);
      auto length=file.tellg();
      if(length<=0 || length>64*1024*1024+32)throw std::runtime_error("Invalid size");
      std::string data(size_t(length),'\0');
      if(!file.seekg(0).read(data.data(),length))throw std::runtime_error("Read failed");
      auto catalog=Scan(c.folder.Text().ToUTF8().c_str());
      auto a=Restore(catalog,data);
      c.base.SelectView(pcl::View::Null());
      c.reference.SelectView(pcl::View::Null());
      c.catalog=std::move(catalog);
      c.results=std::move(a.results);
      c.selection=std::move(a.selection);
      c.detail.SetCurrentItem(a.detail);
      c.lines=a.guides;
      c.rgb=a.rgb;
      c.analyzed=true;
      c.cached.clear();
      c.planes={};
   } catch(...) {
      c.status.SetText(c.spanish?u"Sesión inválida o tomas distintas. Comprueba la carpeta.":u"Invalid session or changed frames. Check the folder.");
      return;
   }
   UpdateLabels();
   c.status.SetText(c.spanish?u"Sesión recuperada.":u"Session restored.");
}

void RegisteredFrames::Export(pcl::Button& sender, bool)
{
   auto& c=*controls_;
   bool session=&sender==&c.snapshot;
   pcl::SaveFileDialog dialog;
   if(session)dialog.SetFilter(pcl::FileFilter("AstroTrails",".at-session"));
   else dialog.SetFilter(pcl::FileFilter("CSV",".csv"));
   dialog.SetCaption(sender.Text());
   if(!dialog.Execute()) return;
   auto data=session?Serialize(c.catalog,c.results,c.selection,c.detail.CurrentItem(),c.lines,c.rgb):c.selection.Csv(c.results);
   auto file=std::fopen(dialog.FileName().ToUTF8().c_str(),"wbx");
   if(!file) {
      c.status.SetText(c.spanish ? u"Elige un archivo nuevo con permiso de escritura." : u"Choose a new writable file.");
      return;
   }
   bool ok=std::fwrite(data.data(),1,data.size(),file)==data.size();
   ok=std::fclose(file)==0 && ok;
   if(ok)c.selection.dirty=false;
   c.status.SetText(ok ? (session?(c.spanish?u"Sesión guardada.":u"Session saved."):(c.spanish ? u"CSV guardado." : u"CSV saved.")) :
                         (c.spanish ? u"Error de escritura." : u"Write failed."));
}
}
