"use strict";
// Air and companion controls. Weather is a local effect.
let skyMode=0,weather=1,pet=true,flights=true;
const cloud=document.querySelector('#rain'),rainCtx=cloud.getContext('2d'),wolf=document.querySelector('#wolf');
const optionsCode=()=>[skyMode,weather,+pet,+flights,+eco,+showTags].join('');
function illumination(hour){
 const h=hour===undefined?new Date():null;
 if(h)hour=h.getHours()+h.getMinutes()/60;
 const day=skyMode===0?clamp(Math.min((hour-6)/1.5,(18-hour)/1.5),0,1):+(skyMode===1);
 const night=skyMode===0?clamp(Math.max((6-hour)/1.5,(hour-18)/2),0,1):+(skyMode===3);
 return [day,night,weather===2?1:weather*.42];
}
window.applyScene=function(config){
 if(!/^[0-3][0-2][01]{4}$/.test(config))return;
 [skyMode,weather]=[+config[0],+config[1]];
 pet=config[2]==='1';flights=config[3]==='1';eco=config[4]==='1';showTags=config[5]==='1';
 resize();refreshClimate();
};
window.noWallpaper=()=>toast('Wallpaper preview unavailable');
function refreshClimate(){
 dirty=true;
 wolf.hidden=!pet||bare||panel==='detail';
 cloud.hidden=weather===0;
 const air=illumination();
 if(!render)stage.style.backgroundImage='url('+(air[1]>.5?'night':air[0]>.5?'day':'dusk')+'.webp)';
 if(!weather&&rainCtx)rainCtx.clearRect(0,0,cloud.width,cloud.height);
}
function saveClimate(){
 refreshClimate();
 if(location.pathname==='/android_asset/index.html')location.href='wolfgrid://save/'+optionsCode();
}
function sizeRain(){
 if(!rainCtx)return;
 const s=eco?1:Math.min(devicePixelRatio,1.6);
 cloud.width=Math.round(stage.clientWidth*s);cloud.height=Math.round(stage.clientHeight*s);
 rainCtx.setTransform(s,0,0,s,0,0);
}
function rainfall(t){
 if(weather===0||!rainCtx)return;
 const ctx=rainCtx,w=stage.clientWidth,h=stage.clientHeight,strong=weather===2;
 ctx.clearRect(0,0,w,h);
 if(strong){
  const flash=t%11,seed=Math.floor(t/11);
  ctx.fillStyle='#04092148';ctx.fillRect(0,0,w,h);
  if(flash>.95&&flash<1.85){
   const glow=sin(PI*(flash-.95)/.9);
   let x=w*(.32+(seed*.731+.29)%.4),y=0;
   const fill=ctx.createRadialGradient(x,h*.08,1,x,h*.08,h*.46);
   fill.addColorStop(0,'rgba(166,193,255,'+.27*glow+')');fill.addColorStop(1,'rgba(94,72,230,0)');
   ctx.fillStyle=fill;ctx.fillRect(0,0,w,h);
   ctx.beginPath();ctx.moveTo(x,0);
   for(let i=0;i<19;i++){
    const k=sin(i*91+seed)*.026*w;
    x+=k-w*.006;y+=h*(.014+.006*cos(i+seed));ctx.lineTo(x,y);
    if(i===6||i===12){ctx.lineTo(x+.034*w,y+.02*h);ctx.lineTo(x+.025*w,y+.032*h);ctx.lineTo(x+.067*w,y+.06*h);ctx.moveTo(x,y)}
   }
   ctx.save();ctx.strokeStyle='rgba(223,243,255,'+.88*glow+')';ctx.lineWidth=1.4;
   ctx.shadowColor='#81caff';ctx.shadowBlur=9;ctx.stroke();ctx.restore();
  }
 }
 for(let l=0;l<3;l++){
  ctx.strokeStyle='rgba(185,231,255,'+((strong?.21:.15)+.052*l)+')';
  ctx.lineWidth=.53+l*.31;ctx.beginPath();
  const count=Math.ceil(w*h/(strong?2300:4400))*(eco?.65:1);
  for(let i=0;i<count;i++){
   let d=(t*(238+l*180+(i*117)%123)*(strong?1.32:1)+i*97.1)%(h+34);
   let y=d-26,x=(i*387.63+l*198+2*w-d*(strong?.235:.118))%(w+36)-12;
   let len=4+l*5+i%7;
   ctx.moveTo(x,y);ctx.lineTo(x-len*(strong?.235:.118),y+len);
  }
  ctx.stroke();
 }
}
let actionUntil=-1;
function animateShadow(t){
 if(wolf.hidden)return;
 let row=0,col=0;
 const phase=t%12;
 if(t<actionUntil){row=4;col=clamp(Math.floor(5-(actionUntil-t)*5),0,4)}
 else if(mode==='tour'){row=1;col=Math.floor(t*9)%8}
 else if(info.battery!=null&&info.battery<16&&!info.plug){row=5;col=Math.floor(t*5)%8}
 else if(info.plug){row=3;col=Math.floor(t*5)%4}
 else if(phase>8){row=7;col=Math.floor(t*5)%6}
 else col=Math.min(6,Math.floor(t*5)%12);
 wolf.style.backgroundPosition=(col*100/7)+'% '+(row*10)+'%';
}
function shadowCheck(){
 actionUntil=time+1;dirty=true;
 if(!tick){toast('Shadow is waiting for readings');return}
 const hints=['Memory · '+metrics[0].value+metrics[0].unit+' used','Storage · '+metrics[2].value+metrics[2].unit+' used',
  'Battery · '+metrics[1].value+metrics[1].unit+(info.plug?' · Plugged in':''),'Download · '+metrics[3].value+' '+metrics[3].unit];
 toast(hints[shadowCheck.n++%hints.length]);
}
shadowCheck.n=0;wolf.onclick=e=>{e.stopPropagation();shadowCheck()};
function climateUI(){
 const buttons=(a,selected,k)=>a.map((v,i)=>'<button class="'+(i===selected?'selected':'')+'" data-'+k+'="'+i+'">'+v+'</button>').join('');
 const row=(id,text,on)=>'<button class="line" id="'+id+'" style="--c:var(--accent)"><span>'+text+'</span><em>'+(on?'On':'Off')+'</em></button>';
 const keep=box.scrollTop;
 box.insertAdjacentHTML('afterbegin','<div class="sub">SKY</div><div class="tabs skies">'+buttons(['Clock','Day','Sunset','Night'],skyMode,'light')+'</div>'+
  '<div class="sub">WEATHER</div><div class="tabs skies">'+buttons(['Clear','Rain','Storm'],weather,'rain')+'</div>'+
  '<button id="wall" class="cta">'+icon('sky')+'Preview live wallpaper</button>'+
  row('pup','Shadow',pet)+row('traffic','Flying shuttles',flights));
 function change(){
  const y=box.scrollTop;saveClimate();settings();box.scrollTop=y;
 }
 all('[data-light]').forEach(el=>el.onclick=()=>{skyMode=+el.dataset.light;change()});
 all('[data-rain]').forEach(el=>el.onclick=()=>{weather=+el.dataset.rain;change()});
 $('#traffic').onclick=()=>{flights=!flights;change()};
 $('#pup').onclick=()=>{pet=!pet;change()};
 $('#wall').onclick=()=>{if(location.pathname==='/android_asset/index.html')location.href='wolfgrid://wall/'+optionsCode();else window.noWallpaper()};
 box.scrollTop=keep;
}
function flatLoop(now){
 if(render)return;
 requestAnimationFrame(flatLoop);
 if(document.hidden||now-last<65)return;
 if(!paused)time+=last?Math.min(.15,(now-last)/1000):.03;
 last=now;
 if(paused&&!dirty)return;
 refreshClimate();rainfall(time);animateShadow(time);dirty=false;
}
