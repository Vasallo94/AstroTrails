// Perfiles empíricos 5.1 y separación de ramas 5.2. Coordenadas de registro en píxeles.
function MotorTrazas(W,H,op){
 if(!(W>0&&H>0))throw new Error("Dimensiones inválidas");
 op=op||{};
 var offset=[op.dx||0,op.dy||0];
 function poner(x,y,raw,puente,layer,mask){
   x+=offset[0];y+=offset[1];
   if(x<0||y<0||x>=W||y>=H||!(raw>0))return false;
   var i=y*W+x;
   if(op.giro)i=W*H-1-i;
   var z=raw/850,val=Math.min(.59,Math.log(z+Math.sqrt(1+z*z))/7.6);
   if(val>layer[i]){layer[i]=val;mask[i]=puente?val:0;}
   return true;
 }
function med(a){
 if(!a.length)return NaN;
 a.sort(function(x,y){return x-y;});
 return (a[(a.length-1)>>1]+a[a.length>>1])*.5;
}
function lerp(a,b,f){return a+(b-a)*f;}
function sample(v,x){
 var k=Math.floor(x);
 return k<0||k+1>=v.length?0:lerp(v[k],v[k+1],x-k);
}
function profile(rows,i){
 var p=[],edge=[],k,j,lo=Math.max(0,i-7),hi=Math.min(rows.length,i+8);
 for(k=1;k<=45;k++){
  var a=[];
  for(j=lo;j<hi;j++)if(rows[j][k]!==null)a.push(rows[j][k]);
  var m=a.length>=6?med(a):NaN;
  p.push(m);
  if((k<=9||k>=37)&&isFinite(m))edge.push(m);
 }
 if(edge.length<10)return null;
 var left=med(p.slice(0,9).filter(isFinite)),right=med(p.slice(36).filter(isFinite));
 if(!isFinite(left+right))return null;
 var dev=[];
 for(k=0;k<45;k++){
  p[k]-=lerp(left,right,(k-4)/36);
  if((k<9||k>=36)&&isFinite(p[k]))dev.push(Math.abs(p[k]));
 }
 return {p:p,noise:Math.max(28,1.4826*med(dev))};
}
function peak(z,center,rad){
 if(!z)return null;
 var k,best=-1,b=0,p=z.p;
 for(k=Math.max(5,Math.round(center)-rad);k<=Math.min(39,Math.round(center)+rad);k++){
  if(p[k]<p[k-1]||p[k]<p[k+1])continue;
  var s=(p[k]+.5*(p[k-1]+p[k+1]))/(1+Math.pow((k-center)/4,2));
  if(s>best){best=s;b=k;}
 }
 if(!b||p[b]<Math.max(140,4*z.noise))return null;
 var wt=0,x=0;
 for(k=b-2;k<=b+2;k++){var a=Math.max(0,p[k]);wt+=a;x+=k*a;}
 if(!isFinite(x/wt))return null;
 x=x/wt;
 var amp=sample(p,x),v=[];
 if(!(amp>0))return null;
 for(k=-5;k<=5;k++)v.push(sample(p,x+k)/amp);
 if(!v.every(isFinite)||v[3]+v[7]>1.7||v[4]+v[6]<.42)return null;
 return {x:x,amp:amp,v:v};
}
function ajuste(r,rows){
 var z=[],i,j,k,n=0,all=[],core=[];
 for(i=0;i<rows.length;i+=4){
  var t=rows[i][0],p=profile(rows,i),h=peak(p,22,10);
  var inside=t>=r.t0&&t<=r.t1;
  if(inside){n++;if(h)all.push(h.amp);}
  z.push({t:t,p:p,h:h,inside:inside});
 }
 if(all.length<Math.max(5,.32*n))return null;
 var A=med(all),anchors=[];
 // Medianas locales del centro, en vez de imponer una línea recta al campo distorsionado.
 for(i=0;i<z.length;i++){
  var xx=[];
  for(j=Math.max(0,i-7);j<=Math.min(i+7,z.length-1);j++){
   var g=z[j].h;
   if(g&&g.amp>.19*A&&g.amp<3.6*A)xx.push(g.x);
  }
  if(xx.length<5)continue;
  var c=med(xx),h=peak(z[i].p,c,2);
  if(!h||Math.abs(h.x-c)>1.35||h.amp<.14*A||h.amp>3.6*A)continue;
  z[i].good=h;
  if(z[i].inside){core.push(h);anchors.push(i);}
 }
 if(core.length<Math.max(6,.30*n))return null;
 var shape=[];
 for(k=0;k<=10;k++)shape.push(Math.max(0,med(core.map(function(a){return a.v[k];}))));
 shape[0]=shape[10]=0;
 for(k=1;k<=5;k++){
  shape[5-k]=Math.min(shape[6-k],shape[5-k]);
  shape[5+k]=Math.min(shape[4+k],shape[5+k]);
 }
 var nodes=[],lo=anchors[0],hi=anchors[anchors.length-1];
 for(i=lo-1;i>=0&&lo-i<=4;i--)if(z[i].good)lo=i;
 for(i=hi+1;i<z.length&&i-hi<=4;i++)if(z[i].good)hi=i;
 for(i=lo;i<=hi;i++)if(z[i].good){
  var xs=[],amps=[];
  for(j=Math.max(lo,i-3);j<=Math.min(hi,i+3);j++)if(z[j].good){
   xs.push(z[j].good.x);amps.push(z[j].good.amp);
  }
  if(xs.length<3)continue;
  nodes.push({t:z[i].t,x:lerp(med(xs),z[i].good.x,.18)-22,
              amp:lerp(med(amps),z[i].good.amp,.22)});
 }
 return nodes.length>=6?{nodes:nodes,shape:shape,peak:A,support:core.length/n}:null;
}
function banda(r,a,b) {
 var start=Math.floor(r.t0),end=Math.ceil(r.t1);
 var rows=[];
 function ok(i){return a[i]>0&&b[i]>0&&a[i]<.97&&b[i]<.97;}
 function value(x,y) {
  var u=Math.floor(x),v=Math.floor(y),i=v*W+u;
  if(u<1||u>=W-2||v<1||v>=H-2||!ok(i)||!ok(i+1)||!ok(i+W)||!ok(i+W+1))return NaN;
  var f=x-u,g=y-v;
  return ((a[i]-b[i])*(1-f)+(a[i+1]-b[i+1])*f)*(1-g)+
         ((a[i+W]-b[i+W])*(1-f)+(a[i+W+1]-b[i+W+1])*f)*g;
 }
 for(var t=start;t<=end;t+=3) {
  var x=r.c*r.rho-r.s*t, y=r.s*r.rho+r.c*t;
  if(x<0||x>=W||y<0||y>=H)continue;
  var line=[t];
  for(var k=-22;k<=22;k++) {
   var X=x+k*r.c,Y=y+k*r.s;
   var z=value(X,Y),l=value(X-r.s,Y+r.c),h=value(X+r.s,Y-r.c);
   var m=z+l+h-Math.max(z,l,h)-Math.min(z,l,h);
   line.push(isFinite(m)?Math.round(1e6*m):null);
  }
  rows.push(line);
 }
 return rows;
}
// Medida espacial a paso de 3 px desde la banda de cada exposición. Sin ruido añadido.
function local(r,rows,fit){
 var pts=fit.nodes, out=[],valid=0,count=0,sum=0;
 for(var j=0;j<pts.length;j++){
  var a=pts[j],b=pts[j+1],n=b&&b.t-a.t===12?4:1;
  for(var k=0;k<n;k++){
   var t=a.t+3*k,x=k?lerp(a.x,b.x,k/4):a.x,amp=k?lerp(a.amp,b.amp,k/4):a.amp;
   var node={t:t,x:x,amp:amp,ancho:1,sigma:0};out.push(node);
   var row=rows[Math.round((t-rows[0][0])/3)];
   if(!row||row[0]!==t)throw new Error("Coordenadas incompatibles "+r.segmento);
   var edge=[],p,sky;
   for(p=0;p<45;p++)if((p<9||(p>35&&!r.unLado))&&row[p+1]!==null)edge.push(row[p+1]);
   if(edge.length<6)continue;
   sky=med(edge);
   var noise=Math.max(45,1.4826*med(edge.map(function(v){return Math.abs(v-sky);})));
   var tot=0,m1=0,m2=0,pk=0,gap=false;
   for(p=Math.ceil(x-3.5);p<=Math.floor(x+3.5);p++){
    var s=row[p+23];
    if(s===null){gap=true;break;}
    var w=Math.max(0,s-sky-.30*noise);
    pk=Math.max(pk,w);tot+=w;m1+=p*w;m2+=p*p*w;
   }
   count++;
   if(gap||pk<Math.max(noise*4,.36*amp)||pk>2.05*amp||tot<=0)continue;
   var cx=m1/tot,sig=Math.sqrt(Math.max(0,m2/tot-cx*cx));
   if(Math.abs(cx-x)>1.65||sig<.48||sig>1.92)continue;
   var weight=Math.min(.97,Math.max(.15,(pk/noise-3)/10));
   node.x=lerp(x,cx,weight);
   node.amp=lerp(amp,pk,.55*weight);
   node.sigma=sig;node.weight=weight;
   valid++;sum+=(node.x-x)*(node.x-x);
  }
 }
 var center=med(out.filter(function(v){return v.sigma>0;}).map(function(v){return v.sigma;}));
 if(center>0)out.forEach(function(v){if(v.sigma)v.ancho=lerp(1,Math.min(1.17,Math.max(.8,v.sigma/center)),.7*v.weight);});
 return {shape:fit.shape,nodes:out,n:count,valid:valid,rms:Math.sqrt(sum/Math.max(1,valid))};
}
function pintarLocal(r,fit,layer,mask){
 var a=fit.nodes,drawn=0,bridged=0,skips=0,limit=op.puentes===false?12:84;
 var horizontal=Math.abs(r.s)>=Math.abs(r.c),div=horizontal?r.s:r.c;
 var first=horizontal?-r.s:r.c,base=(horizontal?r.c:r.s)*r.rho;
 var low=Math.max(0,Math.floor(Math.min(first*a[0].t,first*a[a.length-1].t)+base)-17);
 var high=Math.min((horizontal?W:H)-1,Math.ceil(Math.max(first*a[0].t,first*a[a.length-1].t)+base)+17);
 for(var i=low;i<=high;i++){
  var middle=Math.round((r.rho-i*(horizontal?r.c:r.s))/div);
  for(var j=middle-25;j<=middle+25;j++){
   var x=horizontal?i:j,y=horizontal?j:i;
   if(x<0||y<0||x>=W||y>=H)continue;
   var t=-x*r.s+y*r.c,d=x*r.c+y*r.s-r.rho;
   if(t<a[0].t||t>=a[a.length-1].t)continue;
   var l=0,h=a.length-1;
   while(h-l>1){var m=(l+h)>>1;if(a[m].t<=t)l=m;else h=m;}
   var q=a[l],b=a[h],dt=b.t-q.t,f=(t-q.t)/dt;
   var u=d-lerp(q.x,b.x,f);
   if(Math.abs(u)>=5)continue;
   if(dt>limit||Math.abs(b.x-q.x)>2.1||(dt>12&&Math.max(q.amp,b.amp)>3*Math.min(q.amp,b.amp))){skips++;continue;}
   var amp=lerp(q.amp,b.amp,f);
   var edge=Math.min(1,(t-a[0].t)/10,(a[a.length-1].t-t)/10);
   var ancho=lerp(q.ancho||1,b.ancho||1,f);
   var raw=Math.max(0,sample(fit.shape,u/ancho+5))*amp*edge;
   if(ancho>1&&Math.abs(u)>4)raw*=5-Math.abs(u);
   if(poner(x,y,raw,dt>12,layer,mask)){drawn++;if(dt>12)bridged++;}
  }
 }
 return [drawn,bridged,skips];
}

function separar(r,rows,layer,mask){
 var zones=r.ramas,a=[],totals=zones.map(function(){return 0;});
 for(var i=0;i<rows.length;i++){
  var t=rows[i][0],v=new Float32Array(45);
  a.push(v);
  if(!zones.some(function(g){return t>=g[0]&&t<=g[1];}))continue;
  var p=[],edge=[],k,j;
  for(k=0;k<45;k++){
   var near=[],wide=[];
   for(j=Math.max(0,i-4);j<=Math.min(rows.length-1,i+4);j++){
    var s=rows[j][k+1];
    if(s!==null){wide.push(s);if(Math.abs(j-i)<=1)near.push(s);}
   }
   var m=med(wide),n=med(near);
   p[k]=wide.length>=4&&near.length>=2 ? .65*n+.35*m:NaN;
   if((k<6||k>=39)&&isFinite(p[k]))edge.push(p[k]);
  }
  if(edge.length<5)continue;
  var sky=med(edge),noise=Math.max(40,1.4826*med(edge.map(function(w){return Math.abs(w-sky);})));
  // Estimar el fondo en varias secciones para que una estrella en el borde no recorte ambas ramas.
  var back=[],dev=[];
  for(j=Math.max(0,i-10);j<=Math.min(rows.length-1,i+10);j++){
   var bg=[];
   for(k=0;k<45;k++)if((k<6||k>=39)&&rows[j][k+1]!==null)bg.push(rows[j][k+1]);
   if(bg.length>=6){
    var base=med(bg);back.push(base);
    dev.push(1.4826*med(bg.map(function(f){return Math.abs(f-base);})));
   }
  }
  if(back.length>=6){
   var baseline=med(back),ns=Math.max(45,med(dev));
   if(Math.abs(sky-baseline)>1.5*ns||noise>1.8*ns){sky=baseline;noise=.72*ns;}
  }
  for(k=0;k<45;k++){
   p[k]-=sky;
   if(isFinite(p[k])){
    var track=[];
    for(j=Math.max(0,i-6);j<=Math.min(rows.length-1,i+6);j++)
     if(rows[j][k+1]!==null)track.push(rows[j][k+1]-sky);
    if(track.length>=7){
     var ref=med(track);
     if(p[k]>Math.max(1.95*ref,ref+5*noise))p[k]=ref;
    }
   }
  }
  zones.forEach(function(g,index){
   if(t<g[0]||t>g[1])return;
   var c=22+lerp(g[2],g[3],(t-g[0])/(g[1]-g[0])),rad=g[4],A=g[5],lo=Math.ceil(c-rad),hi=Math.floor(c+rad);
   var edge=Math.min(1,(t-g[0])/7,(g[1]-t)/7),observed=false;
   for(var h=lo+1;h<hi;h++){
    var pk=p[h];
    if(!(pk>=Math.max(.15*A,3*noise)&&pk>=p[h-1]&&pk>p[h+1]))continue;
    if(pk>2.25*A||p[h-1]+p[h+1]<.72*pk)continue;
    observed=true;
    for(var u=Math.max(lo,h-4);u<=Math.min(hi,h+4);u++){
     var w=Math.min(1,rad+.4-Math.abs(u-c),4.6-Math.abs(u-h));
     var val=Math.max(0,p[u]-.28*noise)*w*edge;
     if(val>v[u]&&val<=pk*1.1)v[u]=val;
    }
   }
   if(observed)totals[index]++;
  });
 }
 var drawn=0,first=rows[0][0];
 // Recorrer el eje dominante evita singularidades en horizontales y verticales.
 var horizontal=Math.abs(r.s)>=Math.abs(r.c),div=horizontal?r.s:r.c;
 for(var col=0;col<(horizontal?W:H);col++){
  var mid=Math.round((r.rho-col*(horizontal?r.c:r.s))/div);
  for(var j=mid-32;j<=mid+32;j++){
   var x=horizontal?col:j,y=horizontal?j:col;
   if(x<0||x>=W||y<0||y>=H)continue;
   var it=(-x*r.s+y*r.c-first)/3,l=Math.floor(it),d=22+x*r.c+y*r.s-r.rho;
   if(l<0||l+1>=a.length||d<0||d>=44)continue;
   var raw=lerp(sample(a[l],d),sample(a[l+1],d),it-l);
   if(raw<=0)continue;
   if(poner(x,y,raw,false,layer,mask))drawn++;
  }
 }
 return {id:r.segmento,estadistica:[drawn,0,0],muestras:rows.length,validas:totals.reduce(function(s,t){return s+t;},0),ramas:totals};
}


 this.recta=function(coords){
   var x=coords[0],y=coords[1],u=coords[2],v=coords[3];
   var len=Math.sqrt((v-y)*(v-y)+(u-x)*(u-x));
   if((coords.length!==4&&coords.length!==6)||!coords.every(isFinite)||
      Math.min(x,y,u,v)<0||Math.max(x,u)>=W||Math.max(y,v)>=H||len<18)
     throw new Error("Choose two points inside the image ≥18 px apart. / Elige dos puntos dentro del campo separados al menos 18 px.");
   var c=(v-y)/len,s=(x-u)/len,t=-x*s+y*c;
   var r={c:c,s:s,rho:x*c+y*s,t0:t,t1:t+len};
   if(coords.length===6){
     if(coords[4]<2||coords[4]>15||coords[5]<0)throw new Error("Radius 2–15 px, peak ≥ 0 / Radio 2–15 px, pico ≥ 0");
     r.ramas=[[t,t+len,0,0,coords[4],coords[5]]];
   }
   return r;
 };
 this.banda=banda;
 this.procesar=function(r,rows,layer,mask,fit,extras){
   if(rows.length<2)return null;
   if(r.ramas){
     r.ramas.forEach(function(g){
       if(g[5]!==0)return;
       var peaks=[];
       for(var i=0;i<rows.length;i+=4){
         var h=peak(profile(rows,i),22,Math.min(10,g[4]));
         if(h)peaks.push(h.amp);
       }
       g[5]=peaks.length>=3?med(peaks):Infinity;
     });
     return separar(r,rows,layer,mask);
   }
   fit=fit||ajuste(r,rows);
   if(!fit)return null;
   var fine=local(r,rows,fit),stats=pintarLocal(r,fine,layer,mask);
   (extras||[]).forEach(function(f){
     var a=pintarLocal(r,f,layer,mask);
     for(var i=0;i<3;i++)stats[i]+=a[i];
   });
   return {id:r.segmento,estadistica:stats,muestras:fine.n,validas:fine.valid,rms:fine.rms};
 };
}
