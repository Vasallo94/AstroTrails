// Entrada/salida de PixInsight. Sólo se cierran las ventanas que abre este script.
function conImagenTrazas(path,fn){
 if(!path||!File.exists(path))throw new Error("File not found / Archivo no encontrado: "+path);
 var ws=ImageWindow.open(path);
 try{
   if(ws.length!==1)throw new Error("One image per file required / Selecciona un archivo con una sola imagen");
   var im=ws[0].mainView.image;
   if(im.numberOfChannels!==1&&im.numberOfChannels!==3)
     throw new Error("Mono or RGB without alpha / Se requiere una imagen mono o RGB sin alfa");
   return fn(im);
 }finally{ws.forEach(function(w){w.forceClose();});}
}
function planoTrazas(path,W,H){
 return conImagenTrazas(path,function(im){
   if(im.width!==W||im.height!==H)throw new Error("Size mismatch / Dimensiones distintas en "+path);
   return im.toFloat32Array(new Rect(W,H),im.isColor?1:0);
 });
}
function montajeTrazas(base,op){
 return conImagenTrazas(base,function(im){
   var W=im.width,H=im.height,N=W*H,layer=new Float32Array(N),mask=new Float32Array(N);
   var ok=0,omitidos=[],salidas=[],motor=new MotorTrazas(W,H,op);
   function registrar(id,res){
     if(res&&res.estadistica[0]>0)ok++;else omitidos.push(id);
     console.writeln("Traza "+id+" · "+JSON.stringify(res));
     if((ok+omitidos.length)%10===0){gc();processEvents();}
   }
   if(typeof op.archivo==="function")op.archivo(W,H,layer,mask,registrar);
   else{
     var b=null,a=null,master="",sub="";
     op.lista.forEach(function(f,i){
       if(master!==f.master){b=null;gc();b=planoTrazas(f.master,W,H);master=f.master;}
       if(sub!==f.sub){a=null;gc();a=planoTrazas(f.sub,W,H);sub=f.sub;}
       var r=motor.recta(f.puntos);
       r.segmento=i+1;
       registrar(i+1,motor.procesar(r,motor.banda(r,a,b),layer,mask));
     });
     a=b=null;gc();
   }
   if(!ok)throw new Error("No signal. Check endpoints, registration, scale and profile mode. / Sin señal suficiente. Revisa extremos, registro, escala y modo de perfil.");
   function crear(nombre,n,capa){
     var w=new ImageWindow(W,H,n,32,true,n===3,nombre+"_"+Date.now());
     salidas.push(w);
     var v=w.mainView,rect=new Rect(W,H);
     v.beginProcess(UndoFlag_NoSwapFile);
     try{
       for(var c=0;c<n;c++){
         var data=capa||im.toFloat32Array(rect,c);
         if(!capa)for(var j=0;j<N;j++)if(layer[j]>0)data[j]+=(1-data[j])*layer[j]*op.fuerza;
         v.image.setSamples(data,rect,c);
         data=null;
       }
     }finally{v.endProcess();}
     w.keywords=[new FITSKeyword("HISTORY","","Trazas 5.2 / illustrative reconstruction / "+ok+" segments")];
     if(n===3&&op.srgb){
       var icc=new AssignICCProfile;
       var mode=[icc.AssignNewProfile,AssignICCProfile.AssignNewProfile,AssignICCProfile.prototype.AssignNewProfile]
         .filter(function(v){return typeof v==="number";})[0];
       if(mode===undefined)throw new Error("AssignNewProfile unavailable / Asignación ICC no disponible");
       icc.mode=mode;icc.targetProfile="sRGB IEC61966-2.1";
       if(!icc.executeOn(v,false))throw new Error("Cannot assign sRGB / No se pudo asignar sRGB");
     }
   }
   try{
     crear("Puentes",1,mask);crear("Trazas",1,layer);crear("Montaje",im.numberOfChannels,null);
     salidas.forEach(function(w){w.show();w.zoomToFit();});
     return {ok:ok,omitidos:omitidos,ventanas:salidas};
   }catch(e){salidas.forEach(function(w){w.forceClose();});throw e;}
 });
}
