// Preview of positive residuals. Click overview, then refine at native resolution.
function seleccionarTrazas(master,sub,t){
 var W,H,a=conImagenTrazas(sub,function(im){
   W=im.width;H=im.height;
   return im.toFloat32Array(new Rect(W,H),im.isColor?1:0);
 });
 var b=planoTrazas(master,W,H);
 var d=new Dialog,canvas=new Control(d),msg=new Label(d),back=new PushButton(d);
 d.windowTitle=t("Mark a trail","Marcar una traza");
 var w=720,h=420,step=Math.max(1,Math.ceil(Math.max(W/w,H/h)));
 canvas.setFixedSize(w,h);
 var overview=new Bitmap(w,h),detail=null,x0=0,y0=0,points=[];
 function color(v){
   var k=Math.min(255,Math.round(80*Math.log(1+Math.max(0,v)*4500)));
   return 0xff000000|k*65793;
 }
 for(var y=0;y<h;y++){
   for(var x=0;x<w;x++){
     var peak=0;
     for(var j=y*step;j<Math.min(H,(y+1)*step);j++){
       for(var i=x*step;i<Math.min(W,(x+1)*step);i++){
         var n=j*W+i;
         if(b[n]>0&&a[n]<.97)peak=Math.max(peak,a[n]-b[n]);
       }
     }
     overview.setPixel(x,y,color(peak));
   }
   if(y%50===0)CoreApplication.processEvents();
 }
 function hint(){
   msg.text=(points.length?"2 / 2   ":"1 / 2   ")+(detail?
     t("Click the centre of the trail at 1:1","Pulsa el centro de la traza a 1:1"):
     t("Click near the endpoint to zoom in","Pulsa cerca del extremo para ampliar"));
   back.enabled=!!detail||points.length>0;
   canvas.update();
 }
 canvas.onPaint=function(){
   var g=new Graphics(canvas);
   g.drawBitmap(0,0,detail||overview);
   if(!detail&&points.length){
     g.pen=new Pen(0xff00ffff,2);
     g.drawCircle(Math.floor(points[0]/step),Math.floor(points[1]/step),5);
   }
   g.end();
 };
 canvas.onMousePress=function(x,y){
   if(detail){
     if(x+x0>=W||y+y0>=H)return;
     points.push(x+x0,y+y0);detail=null;
     if(points.length===4){d.ok();return;}
   }else{
     if(x*step>=W||y*step>=H)return;
     x0=Math.max(0,Math.min(W-w,x*step-w/2));
     y0=Math.max(0,Math.min(H-h,y*step-h/2));
     detail=new Bitmap(w,h);
     for(var j=0;j<h;j++)for(var i=0;i<w;i++){
       var n=(y0+j)*W+x0+i;
       detail.setPixel(i,j,color(x0+i<W&&y0+j<H?a[n]-b[n]:0));
     }
   }
   hint();
 };
 back.text=t("Back","Atrás");
 back.onClick=function(){if(detail)detail=null;else points=[];hint();};
 var cancel=new PushButton(d);
 cancel.text=t("Cancel","Cancelar");cancel.onClick=function(){d.cancel();};
 var bar=new HorizontalSizer;bar.spacing=6;bar.add(msg,1);bar.add(back);bar.add(cancel);
 d.sizer=new VerticalSizer;d.sizer.margin=8;d.sizer.spacing=8;
 d.sizer.add(canvas);d.sizer.add(bar);hint();d.adjustToContents();d.setFixedSize();
 return d.execute()?points:null;
}
