/* Pure measurement and profile validation shared by web and desktop. */
(function(root,factory){if(typeof module==='object'&&module.exports)module.exports=factory();else root.PakerCalibration=factory()})(typeof globalThis!=='undefined'?globalThis:this,function(){
'use strict';
const finite=(v,min,max)=>typeof v==='number'&&Number.isFinite(v)&&v>=min&&v<=max;
const identity=g=>g?JSON.stringify([g.index,g.id,g.mapping,g.axes.length,g.buttons.length]):null;
const supported=g=>!!g&&g.mapping==='standard'&&g.axes.length>=4&&g.buttons.length>=8&&Array.from(g.axes).slice(0,4).every(v=>finite(v,-1,1))&&[6,7].every(i=>finite(g.buttons[i]?.value,0,1));
const same=(g,w)=>!!w&&supported(g)&&identity(g)===w.identity;
function sc(v,c,mn,mx){const d=v>=c?mx-c:c-mn;return d>.05?(v-c)/d:v-c}
function applyStick(p,x,y){if(!p)return[x,y];const a=Math.max(-1,Math.min(1,sc(x,p.cx,p.minx,p.maxx))),b=Math.max(-1,Math.min(1,sc(y,p.cy,p.miny,p.maxy)));const r=Math.hypot(a,b);if(r===0||r<=p.dz)return[0,0];const k=Math.min(1,(r-p.dz)/(1-p.dz))/r;return[a*k,b*k]}
function applyTrg(p,v){return p?Math.max(0,Math.min(1,(v-p.min)/Math.max(.05,p.max-p.min))):v}
function coverage(b){return Array.isArray(b)&&b.length===36?b.filter(v=>finite(v,0,1.5)&&v>.5).length:0}
function adequate(b){return coverage(b)>=24&&[0,1,2,3].every(q=>b.slice(q*9,q*9+9).filter(v=>v>.5).length>=5)}
function circErr(b){if(!adequate(b))return null;const r=b.filter(v=>v>.5),m=r.reduce((a,v)=>a+v,0)/r.length;return r.reduce((a,v)=>a+Math.abs(v-m),0)/r.length/m*100}
function centre(rest,k){if(!Array.isArray(rest)||rest.length<30||rest.some(r=>!Array.isArray(r[k])||r[k].length!==2||!r[k].every(v=>finite(v,-1,1))))return null;const cx=rest.reduce((a,r)=>a+r[k][0],0)/rest.length,cy=rest.reduce((a,r)=>a+r[k][1],0)/rest.length;const noise=rest.reduce((a,r)=>Math.max(a,Math.hypot(r[k][0]-cx,r[k][1]-cy)),0);return {cx,cy,noise}}
function rangeReady(d){return ['L','R'].every(k=>{const c=centre(d.rest,k),m=d.mm[k];return !!c&&adequate(d.bucket[k])&&c.cx-m.minx>=.25&&m.maxx-c.cx>=.25&&c.cy-m.miny>=.25&&m.maxy-c.cy>=.25})}
function triggersReady(d){return [0,1].every(i=>finite(d.tmin[i],0,1)&&finite(d.tmax[i],0,1)&&d.tmax[i]-d.tmin[i]>=.25)}
function profile(d,id,at){if(!rangeReady(d)||!triggersReady(d))return null;const p={v:1,pad:id,at,L:{},R:{},trg:{min:[...d.tmin],max:[...d.tmax]}};for(const k of ['L','R']){const c=centre(d.rest,k),m=d.mm[k],rim=d.bucket[k].map(v=>+v.toFixed(3));p[k]={...c,...m,dz:Math.min(.3,Math.max(.03,Math.ceil((c.noise*1.5+.01)*100)/100)),rim,round:d.bucket[k].filter(v=>v>.5).reduce((a,v)=>a+v,0)/coverage(d.bucket[k])}}p.trgAvg={min:(d.tmin[0]+d.tmin[1])/2,max:Math.min(...d.tmax)};return validate(p)}
function validate(p){if(!p||p.v!==1||typeof p.pad!=='string'||p.pad.length>1024||typeof p.at!=='string'||!Number.isFinite(Date.parse(p.at)))return null;const a={v:1,pad:p.pad,at:p.at};
for(const k of ['L','R']){const q=p[k];if(!q||!['cx','cy'].every(x=>finite(q[x],-1,1))||!['minx','maxx','miny','maxy'].every(x=>finite(q[x],-1.5,1.5))||!(q.minx<q.cx&&q.cx<q.maxx&&q.miny<q.cy&&q.cy<q.maxy)||!finite(q.noise,0,3)||!finite(q.dz,0,.99)||!Array.isArray(q.rim)||q.rim.length!==36||!q.rim.every(v=>finite(v,0,1.5))||!(q.round===null||finite(q.round,0,1.5)))return null;a[k]={cx:q.cx,cy:q.cy,minx:q.minx,maxx:q.maxx,miny:q.miny,maxy:q.maxy,noise:q.noise,dz:q.dz,rim:[...q.rim],round:q.round}}
const t=p.trgAvg;if(!t||!finite(t.min,0,1)||!finite(t.max,0,1)||t.min>=t.max)return null;a.trgAvg={min:t.min,max:t.max};
if(p.trg&&['min','max'].every(n=>Array.isArray(p.trg[n])&&p.trg[n].length===2&&p.trg[n].every(v=>finite(v,0,1)))&&[0,1].every(i=>p.trg.min[i]<p.trg.max[i]))a.trg={min:[...p.trg.min],max:[...p.trg.max]};return a}
/* Battery level from a Sony input report (WebHID data, without the report ID). Offsets follow the Linux hid-playstation driver. Returns null when the report carries no battery. */
function battery(model,reportId,data){const b=data instanceof DataView?new Uint8Array(data.buffer,data.byteOffset,data.byteLength):data;if(!b)return null;
const usb=reportId===1&&b.length===63,o=model==='DS5'?(usb?52:reportId===0x31&&b.length>=77?53:-1):model==='DS4'?(usb?29:reportId===0x11&&b.length>=77?31:-1):-1;if(o<0)return null;
const s=b[o],n=s&15,st=s>>4;
if(model==='DS5'){if(st===2)return{level:100,charging:false,full:true};if(st>1||n>10)return null;return{level:Math.min(100,n*10+5),charging:st===1,full:false}}
if(st&1){if(n<10)return{level:n*10+5,charging:true,full:false};if(n===10)return{level:100,charging:true,full:false};return n===11?{level:100,charging:false,full:true}:null}
return{level:n<10?n*10+5:100,charging:false,full:false}}
return {battery,identity,supported,same,applyStick,applyTrg,coverage,adequate,circErr,centre,rangeReady,triggersReady,profile,validate};
});
