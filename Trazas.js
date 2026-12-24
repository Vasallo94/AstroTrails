#feature-id Trazas : Utilities > Trazas
#feature-info Reconstruct moving-object trails from registered exposures. / Reconstruye trazas de objetos en movimiento.
#engine v8
#include <pjsr/UndoFlag.jsh>
#include <pjsr/StdIcon.jsh>
#include <pjsr/StdButton.jsh>
#include "lib/perfiles_trazas.jsh"
#include "lib/montaje_trazas.jsh"
#include "lib/selector_trazas.jsh"

(function(){
 var d=new Dialog,labels=[],list=[],es=false;
 d.windowTitle="Trazas 5.2.0 beta";
 d.sizer=new VerticalSizer;d.sizer.margin=14;d.sizer.spacing=9;
 function t(en,sp){return es?sp:en;}
 function caption(c,en,sp){
   labels.push(function(){c.text=t(en,sp);});
   c.text=t(en,sp);return c;
 }
 function label(en,sp){return caption(new Label(d),en,sp);}
 function row(){
   var r=new HorizontalSizer;r.spacing=8;
   for(var i=0;i<arguments.length;i++){
     var c=arguments[i];
     if(c===null)r.addStretch();else if(Array.isArray(c))r.add(c[0],c[1]);else r.add(c);
   }
   d.sizer.add(r);
 }
 function warn(e){new MessageBox(String(e),"Trazas",StdIcon_Error,StdButton_Ok).execute();}
 function button(en,sp,fn){
   var c=caption(new PushButton(d),en,sp);
   c.onClick=function(){try{fn();}catch(e){warn(e);}};
   return c;
 }
 function check(en,sp,v){
   var c=caption(new CheckBox(d),en,sp);c.checked=v;return c;
 }
 function spin(min,max,v){
   var c=new SpinBox(d);c.minValue=min;c.maxValue=max;c.value=v;return c;
 }
 function file(en,sp){
   var e=new Edit(d),l=label(en,sp);l.setFixedWidth(155);
   e.setMinWidth(360);
   row(l,[e,1],button("Browse…","Elegir…",function(){
     var f=new OpenFileDialog;f.caption=l.text;f.multipleSelections=false;
     f.filters=[["XISF / FITS / TIFF","*.xisf,*.fit,*.fits,*.fts,*.tif,*.tiff"]];
     if(f.execute())e.text=f.fileNames[0];
   }));
   return e;
 }
 var lang=new ComboBox(d);lang.addItem("English");lang.addItem("Español");
 lang.onItemSelected=function(i){es=i===1;labels.forEach(function(fn){fn();});refresh();d.adjustToContents();};
 row(label("<b>01   Images</b>   ·   Same pixel grid, mono or RGB","<b>01   Imágenes</b>   ·   Misma rejilla, mono o RGB"),null,lang);
 var base=file("Processed image","Imagen procesada");
 var master=file("Linear integration","Integración lineal");
 var sub=file("Registered sub","Toma registrada");
 row(label("<b>02   Trails</b>   ·   Mark both ends or type pixel coordinates","<b>02   Trazas</b>   ·   Marca los extremos o escribe sus coordenadas"));
 var coords=new Edit(d),branch=check("Separate branch","Rama independiente",false);
 var rad=spin(2,15,4),peak=spin(0,1000000,0);
 row(button("Mark on image…","Marcar en imagen…",function(){
   var pts=seleccionarTrazas(master.text,sub.text,t);
   if(pts)coords.text=pts.join(" ");
 }),label("X₁ Y₁ X₂ Y₂","X₁ Y₁ X₂ Y₂"),[coords,1]);
 row(branch,label("Radius (px)","Radio (px)"),rad,label("Peak × 10⁶ (0 auto)","Pico × 10⁶ (0 auto)"),peak,null,
   button("Add trail","Añadir traza",function(){list.push(entry());coords.text="";refresh();}));
 branch.onCheck=function(v){rad.enabled=peak.enabled=v;};rad.enabled=peak.enabled=false;
 var queue=new ComboBox(d);
 function refresh(){
   queue.clear();
   if(!list.length)queue.addItem(t("No trails added yet","Sin trazas añadidas"));
   list.forEach(function(f,i){
     queue.addItem((i+1)+"   ·   "+File.extractName(f.sub)+"   ·   "+f.puntos.join(" "));
   });
   queue.currentItem=Math.max(0,list.length-1);
 }
 function entry(){
   if(!master.text||!sub.text||master.text===sub.text)
     throw new Error(t("Select a linear integration and a different sub.","Elige una integración lineal y una toma distinta."));
   var pts=coords.text.trim().split(/[ ,;]+/).map(Number);
   if(pts.length!==4||!pts.every(isFinite))throw new Error(t("Enter four coordinates.","Introduce cuatro coordenadas."));
   if(branch.checked)pts.push(rad.value,peak.value);
   return {master:master.text,sub:sub.text,puntos:pts};
 }
 refresh();
 row([queue,1],button("Edit","Editar",function(){
   if(!list.length)return;
   if(coords.text.trim())throw new Error(t("Add or clear the current coordinates first.","Añade o borra las coordenadas actuales."));
   var f=list.splice(queue.currentItem,1)[0];
   master.text=f.master;sub.text=f.sub;coords.text=f.puntos.slice(0,4).join(" ");
   branch.checked=f.puntos.length===6;rad.enabled=peak.enabled=branch.checked;
   if(branch.checked){rad.value=f.puntos[4];peak.value=f.puntos[5];}
   refresh();
 }),button("Remove","Quitar",function(){list.splice(queue.currentItem,1);refresh();}));
 var dx=spin(-99999,99999,0),dy=spin(-99999,99999,0),strength=spin(1,100,100);
 var rotate=check("Rotate 180°","Girar 180°",false),gaps=check("Bridge short gaps","Unir huecos cortos",true);
 var srgb=check("Assign sRGB","Asignar sRGB",false);
 row(label("<b>03   Composite</b>","<b>03   Montaje</b>"),null,label("ΔX","ΔX"),dx,label("ΔY","ΔY"),dy,label("Opacity %","Opacidad %"),strength);
 row(rotate,gaps,srgb,null);
 row(label("Creates three new views. No files are saved.","Crea tres vistas nuevas. No se guarda ningún archivo."),null,
   button("Cancel","Cancelar",function(){d.cancel();}),button("Create","Crear",function(){d.ok();}));
 d.adjustToContents();d.setMinWidth(d.width);
 while(d.execute()){
   try{
     var pending=list.slice();
     if(coords.text.trim())pending.push(entry());
     if(!pending.length||!base.text)throw new Error(t("Select a base and add a trail.","Elige una base y añade una traza."));
     console.show();console.abortEnabled=true;
     var res=montajeTrazas(base.text,{lista:pending,dx:dx.value,dy:dy.value,giro:rotate.checked,
       puentes:gaps.checked,srgb:srgb.checked,fuerza:strength.value/100});
     if(res.omitidos.length)new MessageBox(t("Skipped trails: ","Trazas omitidas: ")+res.omitidos.join(", "),
       "Trazas",StdIcon_Warning,StdButton_Ok).execute();
     break;
   }catch(e){warn(e);}
 }
})();
