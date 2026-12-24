const test = require("node:test");
const assert = require("node:assert/strict");
const fs = require("node:fs");
const vm = require("node:vm");
const ctx = {};
vm.runInNewContext(fs.readFileSync("lib/perfiles_trazas.jsh","utf8"),ctx);
const W=321,H=241,N=W*H;
function run(points, options={}, signal=true){
  const motor=new ctx.MotorTrazas(W,H,options), r=motor.recta(points);
  const a=new Float32Array(N),b=new Float32Array(N).fill(.01);
  const layer=new Float32Array(N),mask=new Float32Array(N);
  for(let i=0;i<N;i++){
    const d=(i%W)*r.c+Math.floor(i/W)*r.s-r.rho;
    a[i]=b[i]+(signal ? .003*Math.exp(-d*d/2) : 0);
  }
  const rows=motor.banda(r,a,b);
  const result=motor.procesar(r,rows,layer,mask);
  return {layer,mask,result};
}
for(const coords of [[30,80,290,80],[80,30,80,210],[30,30,290,210],[290,210,30,30]]){
  for(const mode of [[],[4,0],[4,3000]]){
    test("Extract "+coords+" / "+(mode.join(",")||"profile"),()=>{
      const {layer,mask,result}=run(coords.concat(mode));
      const i=(coords[0]+coords[2])/2+W*(coords[1]+coords[3])/2;
      assert.ok(result.validas>5);
      assert.ok(layer[i]>.1);
      assert.equal(layer[0],0);
      assert.ok(layer.every(v=>Number.isFinite(v)&&v>=0&&v<=.591));
      assert.ok(mask.every((v,k)=>v===0||v===layer[k]));
    });
  }
}
test("Blank residual",()=>{
  for(const mode of [[],[4,0],[4,3000]])
    assert.ok(run([40,100,270,100,...mode],{},false).layer.every(v=>v===0));
});
test("Two close branches have different peaks and endpoints",()=>{
  const m=new ctx.MotorTrazas(W,H,{}),layer=new Float32Array(N),mask=new Float32Array(N);
  const b=new Float32Array(N).fill(.01),a=b.slice();
  for(let i=0;i<N;i++){
    const x=i%W,y=Math.floor(i/W);
    a[i]+=.003*Math.exp(-.5*(y-80)**2)+(x>100 ? .0015*Math.exp(-.5*(y-88)**2):0);
  }
  for(const p of [[30,80,290,80,4,0],[100,88,280,88,4,0]]){
    const r=m.recta(p);
    m.procesar(r,m.banda(r,a,b),layer,mask);
  }
  assert.ok(layer[80*W+160]>layer[88*W+160]);
  assert.ok(layer[88*W+160]>.1);
  assert.equal(layer[88*W+60],0);
  assert.equal(layer[84*W+160],0);
});
test("Translate before rotating",()=>{
  const {layer}=run([30,80,290,80],{dx:3,dy:7,giro:true});
  assert.ok(layer[N-1-87*W-163]>.1);
  assert.equal(layer[80*W+160],0);
});
test("Reject invalid coordinates and radius",()=>{
  for(const p of [[2,3,2,3],[-1,0,200,80],[0,20,W,20],[0,20,200,20,22,0]])
    assert.throws(()=>run(p));
});
test("Gap mask, cutoff and opt-out",()=>{
  for(const [gap,enabled,expected] of [[48,true,true],[96,true,false],[48,false,false]]){
    const m=new ctx.MotorTrazas(W,H,{puentes:enabled}),r=m.recta([30,80,290,80]);
    const layer=new Float32Array(N),mask=new Float32Array(N);
    const fit={shape:[0,0,.01,.15,.6,1,.6,.15,.01,0,0],
      nodes:[30,42,42+gap,54+gap].map(t=>({t,x:0,amp:3000}))};
    const rows=Array.from({length:60},(_,i)=>[30+3*i,...Array(45).fill(0)]);
    m.procesar(r,rows,layer,mask,fit);
    const k=80*W+42+gap/2;
    assert.equal(mask[k]>0,expected);
    assert.equal(mask[k],layer[k]);
  }
});
