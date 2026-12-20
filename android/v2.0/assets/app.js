"use strict";
const $=s=>document.querySelector(s),all=s=>[...document.querySelectorAll(s)];
const paths={
 sky:'M2 21h20M4 21V9h5v12M9 21V4h6v17M15 21V12h5v9M12 4V2',
 air:'M3 3h7v7H3zM14 3h7v7h-7zM3 14h7v7H3zM14 14h7v7h-7z',
 tour:'M3 11L21 3l-7 18-3-8zM11 13L21 3',
 pause:'M8 5v14M16 5v14', play:'M7 4v16l12-8z',
 settings:'M3 7h5m5 0h8M3 17h10m5 0h3M8 7a2.5 2.5 0 1 0 5 0 2.5 2.5 0 1 0-5 0M13 17a2.5 2.5 0 1 0 5 0 2.5 2.5 0 1 0-5 0',
 close:'M6 6l12 12M6 18L18 6',arrow:'M9 6l6 6-6 6',
 memory:'M2 6h20v11H2zM6 10v3m4-3v3m4-3v3m4-3v3M5 17v2m5-2v2m4-2v2m5-2v2',
 battery:'M2 6h17v12H2zM22 10v4M6 10v4m4-4v4m4-4v4',
 storage:'M3 14l3-9h12l3 9v5H3zM3 14h18m-14 2.5h.1m3 0h.1',
 down:'M12 3v17M5 13l7 7 7-7',up:'M12 21V4M5 11l7-7 7 7',
 temp:'M9 14V5a3 3 0 0 1 6 0v9a5 5 0 1 1-6 0M12 10v8M18 5h3M18 9h2',
 tag:'M3 4h10l9 9-9 9-10-10zM8 9h.1',eco:'M5 18C-1 7 13 7 20 3c1 12-3 19-15 15zm-2 3L15 10',
 clear:'M4 9V4h5m6 0h5v5M4 15v5h5m6 0h5v-5'
};
const icon=n=>'<svg viewBox="0 0 24 24" aria-hidden="true" fill="none" stroke="currentColor" stroke-width="'+(n==='pause'?3:1.85)+'" stroke-linecap="round" stroke-linejoin="round"><path d="'+paths[n]+'"/></svg>';
const esc=s=>String(s).replace(/[&<>"']/g,c=>'&#'+c.charCodeAt(0)+';');
const cv=$('#world'),stage=$('#stage'),sheet=$('#sheet'),box=$('#content');
const defs=[['Memory','memory','#54eeff'],['Battery','battery','#ff609e'],['Storage','storage','#c297ff'],['Download','down','#51f0c3'],['Upload','up','#ffad65'],['Batt. temp','temp','#71acff']];
let paused=false,eco=false,showTags=true,bare=false,render=null,mode='sky',focus=-1,panel='',tab='device',appMode=false;
let tick=0,apps=[],access='off',info={},last=0,tourStart=0,time=0,toastTimer,dirty=true;
const hist=defs.map(()=>[]),height=lots.map(l=>l[2]),goal=height.slice();
let metrics=defs.map(([name,sym,color])=>({name,sym,color,v:null,value:'—',level:.44,unit:'',description:'Waiting for the first Android reading.'}));
let targets=metrics, appKey='';
const dtstr=s=>s>=3600?Math.floor(s/3600)+'h '+Math.floor(s%3600/60)+'m':s>=60?Math.floor(s/60)+'m '+Math.floor(s%60)+'s':Math.floor(s)+'s';
function speed(n){
 if(n==null)return ['—',''];
 let i=0;while(n>=1000&&i<3){i++;n/=1000}
 return [n.toFixed(i&&n<10?1:0),['B/s','KB/s','MB/s','GB/s'][i]];
}
const space=x=>(x/1073741824).toFixed(1)+' GiB';
function pulse(s){
 if(paused)return;
 info=s;tick++;
 const ram=s.total>0?clamp(1-s.free/s.total,0,1):null,used=s.disk>0?clamp(1-s.avail/s.disk,0,1):null;
 const values=[ram==null?null:ram*100,s.battery,used==null?null:used*100,s.rx,s.tx,s.temp];
 const descriptions=[
  ram==null?'Memory data unavailable.':space(s.total-s.free)+' in use out of '+space(s.total)+'. Android reports '+space(s.free)+' available to apps.',
  s.battery==null?'Battery data unavailable.':(s.plug?'Connected to power. ':'Running on battery. ')+(s.mv>0?'Battery voltage is '+(s.mv/1000).toFixed(2)+' V.':''),
  used==null?'Storage data unavailable.':space(s.avail)+' available out of '+space(s.disk)+' on the internal data volume. The tower includes space reserved by Android.',
  'Incoming data across the phone’s network interfaces. Cyan aircraft follow download traffic.',
  'Outgoing data across the phone’s network interfaces. Pink aircraft follow upload traffic.',
  'Temperature reported by the battery sensor. The temperature tower scales from 0 to 60 °C.'
 ];
 metrics.forEach((m,i)=>{
  const v=values[i];m.v=v;
  [m.value,m.unit]=v==null?['—','']:i<3?[Math.round(v),'%']:i===5?[v.toFixed(1),'°C']:speed(v);
  m.description=descriptions[i];
  if(v!=null){hist[i].push(v);if(hist[i].length>60)hist[i].shift()}
  m.level=v==null?.36:clamp(i<3?v/100:i===5?v/60:Math.log10(1+v/1000)/4.8,0,1);
 });
 if(s.apps!==undefined&&appKey!==s.access+JSON.stringify(s.apps)){
  appKey=s.access+JSON.stringify(s.apps);
  apps=s.apps.map(([name,pkg,ms],i)=>({name,pkg,sym:'sky',color:defs[i%6][2],value:dtstr(ms/1000),unit:'',description:pkg+' · Foreground time in Android’s latest daily usage period.',level:Math.sqrt(ms/Math.max(1,s.apps[0][2]))}));
  access=s.access;
  if(appMode&&!apps.length){appMode=false;home('sky');if(panel==='detail')closePanel()}
  if(panel==='list'&&tab==='apps')listView('apps');
 }
 targets=appMode?apps:metrics;
 goal.forEach((v,i)=>goal[i]=lots[i][2]*(targets[i]?(.62+.57*targets[i].level):1));
 if(tick===1)height.splice(0,height.length,...goal);
 updateUI();
}
window.pulse=pulse;
function plot(samples,big=false){
 if(!samples.length)return '';
 const data=samples.slice(big?-60:-30),min=Math.min(...data),max=Math.max(...data),d=max-min;
 const p=data.map((v,i)=>[(1-(data.length-1-i)/(big?59:29))*200,d?22-20*(v-min)/d:12]);
 const pts=[[0,p[0][1]],...p].map(([x,y])=>x.toFixed(1)+','+y.toFixed(1)).join(' ');
 return '<svg class="plot" viewBox="0 0 200 24" preserveAspectRatio="none"><polygon points="0,24 '+pts+' 200,24" fill="currentColor" opacity=".09"/><polyline points="'+pts+'" fill="none" stroke="currentColor" stroke-width="1.6" vector-effect="non-scaling-stroke"/></svg>';
}
function updateUI(){
 $('#status').textContent=paused?'PAUSED':tick?'LIVE':'STARTING';
 $('#status').className=paused?'still':'';
 $('#pause').innerHTML=icon(paused?'play':'pause');$('#pause').ariaLabel=paused?'Resume':'Pause';
 all('.cell').forEach((el,i)=>{
  const m=metrics[i];el.querySelector('.value').innerHTML=m.value+'<small>'+m.unit+'</small>';
  el.querySelector('.spark').innerHTML=plot(hist[i]);
 });
 if(panel==='detail')details();
 if(panel==='list'&&tab==='device')all('.row em').forEach((el,i)=>{el.textContent=metrics[i].value+' '+metrics[i].unit});
 if(!render||!showTags||bare)$('#tags').hidden=true;
}
function toast(msg){clearTimeout(toastTimer);$('#notice').textContent=msg;$('#notice').hidden=false;toastTimer=setTimeout(()=>$('#notice').hidden=true,2400)}
function dialog(name,title){
 panel=name;refreshClimate();sheet.hidden=$('#shade').hidden=false;sheet.className=$('#shade').className=name;
 $('#title h2').textContent=title;box.innerHTML='';box.scrollTop=0;
}
function closePanel(){
 if(panel==='detail')home('sky');
 sheet.hidden=$('#shade').hidden=true;panel='';refreshClimate();
}
function listView(which){
 if(panel!=='list'||tab!==which)dialog('list','Towers');
 tab=which;
 const rows=tab==='apps'?apps:metrics;
 let html='<div class="tabs"><button id="sys" class="'+(tab==='device'?'selected':'')+'">Device</button><button id="apps" class="'+(tab==='apps'?'selected':'')+'">Apps</button></div>';
 if(tab==='apps')html+='<p>'+(access==='on'?'Foreground time in Android’s latest daily period. Taller towers mean more time in an app.':access==='empty'?'Android returned no foreground time yet. Check Usage Access or come back later.':access==='error'?'App usage is unavailable on this phone. Device readings still work.':'To map apps to towers, allow WolfGrid to read app usage in Android settings. Names and foreground times stay on this phone. You can turn access off anytime.')+'</p>';
 else html+='<p>Tap a reading to visit its tower.</p>';
 rows.forEach((r,i)=>html+='<button class="line row" style="--c:'+r.color+'">'+icon(r.sym)+'<span>'+esc(r.name)+'</span><em>'+r.value+' '+r.unit+'</em>'+icon('arrow')+'</button>');
 if(rows.length)html+='<button class="cta" id="map">Show '+tab+' towers</button>';
 if(tab==='apps')html+='<button class="cta" id="usage">'+(rows.length?'Manage':'Open')+' Usage Access</button>';
 const pos=box.scrollTop;box.innerHTML=html;box.scrollTop=pos;
 $('#sys').onclick=()=>listView('device');$('#apps').onclick=()=>listView('apps');
 if($('#usage'))$('#usage').onclick=()=>{if(paused)pause();location.href='wolfgrid://usage'};
 if($('#map'))$('#map').onclick=()=>{switchMap(tab==='apps');closePanel();home('sky');toast(tab==='apps'?'App time mapped':'Device readings mapped')};
 all('.row').forEach((el,i)=>el.onclick=()=>{switchMap(tab==='apps');visit(i)});
}
function switchMap(appsView){
 appMode=appsView;targets=appMode?apps:metrics;
 goal.forEach((_,i)=>goal[i]=lots[i][2]*(targets[i]?(.62+.57*(targets[i].level)):1));dirty=true;
}
function visit(i){
 if(!targets[i])return;
 focus=i;mode='focus';setNav();
 const [x,z]=lots[i],h=goal[i];
 desired=[turn(x>0?-.61:.61),.35,Math.max(21,h*1.65),x,h*(wide()?.6:.31),z];
 dialog('detail',targets[i].name);details();dirty=true;
}
function details(){
 let m=targets[focus];if(!m){closePanel();return}
 $('#title h2').textContent=m.name;
 let html='<div style="--c:'+m.color+'"><div class="big">'+m.value+'<small>'+m.unit+'</small></div>';
 if(!appMode&&hist[focus].length){
  const h=hist[focus];html+='<div class="history">'+plot(h,true)+'</div><div class="sub">Last '+h.length+' reading'+(h.length===1?'':'s')+' · Auto scale</div>';
 }
 if(!$('#backList'))box.innerHTML='<div id="detailBody"></div><button class="cta" id="backList">All towers</button>';
 $('#detailBody').innerHTML=html+'<p>'+esc(m.description)+'</p></div>';
 $('#backList').onclick=()=>{home('sky');listView(appMode?'apps':'device')};
}
function settings(){
 const scroll=panel==='settings'?box.scrollTop:0;
 dialog('settings','City controls');
 box.innerHTML=[['tag','Tower labels',showTags],['eco','Eco mode',eco],['clear','Hide controls',null]].map(([sym,name,on])=>'<button class="line pref" style="--c:var(--accent)">'+icon(sym)+'<span>'+name+'</span>'+(on===null?icon('arrow'):'<em>'+(on?'On':'Off')+'</em>')+'</button>').join('')+
 '<p>'+(render?'Clock follows local time. Rain and storms are visual effects. Tap Shadow for readings or drag to orbit. Eco mode lowers resolution and limits animation to 15 frames per second.':'3D is unavailable here. The skyline is a still image. Live readings remain available.')+'</p><p>The wallpaper uses rendered backgrounds with animated overlays. Android asks before applying it. The app’s towers show device or app readings.</p><div class="sub">WOLFGRID 2.0 &nbsp; / &nbsp; WOLF STUDIO</div>';
 const [tags,e,hide]=all('.pref');
 tags.onclick=()=>{showTags=!showTags;saveClimate();settings()};e.onclick=()=>{eco=!eco;resize();saveClimate();settings()};
 if(!render)tags.hidden=true;climateUI();box.scrollTop=scroll;
 hide.onclick=()=>{closePanel();setBare(true);toast('Tap anywhere to restore')};
}
function setBare(on){
 bare=on;for(const e of all('header,footer,nav'))e.hidden=on||(!render&&e.tagName==='NAV');
 stage.style.bottom=bare?'0':'';resize();refreshClimate();
}
window.back=()=>{if(panel)closePanel();else if(bare)setBare(false);else if(mode!=='sky')home('sky');else return false;return true};
window.unavailable=()=>toast('Usage settings unavailable');
function pause(){paused=!paused;last=0;dirty=true;updateUI()}
function wide(){return innerWidth>innerHeight}
function sky(){return wide()?[.19,.115,41,0,10,0]:[.07,.086,Math.max(49,32*stage.clientHeight/stage.clientWidth),0,10,0]}
let view=sky(),desired=view.slice(),cam;
function turn(a){return view[0]+Math.atan2(sin(a-view[0]),cos(a-view[0]))}
function setNav(){all('nav button').forEach(el=>el.classList.toggle('selected',el.dataset.mode===mode))}
function home(m){
 focus=-1;mode=m;desired=m==='air'?[0,1.16,wide()?55:68,0,5,0]:sky();desired[0]=turn(desired[0]);tourStart=time;setNav();dirty=true;
}
function resize(){
 sizeRain();
 const w=stage.clientWidth,h=stage.clientHeight;
 const scale=Math.min(devicePixelRatio||1,Math.sqrt((eco?290000:830000)/(w*h)),2.6);
 cv.width=Math.round(w*scale);cv.height=Math.round(h*scale);
 if(mode==='sky'||mode==='air')home(mode);
 dirty=true;
}
function labels(){
 const wrap=$('#tags'),w=stage.clientWidth,h=stage.clientHeight;
 wrap.hidden=!showTags||bare||!render||panel==='detail';if(wrap.hidden)return;
 const rects=[];let idx=0;
 for(let i=0;i<targets.length&&idx<(wide()?3:2);i++){
  const m=targets[i],[x,z]=lots[i];
  let [px,py,d]=cam.project([x,height[i]+1.35,z],w,h);
  if(d<5||px<8||px>w-8||py<55||py>h-(wide()?76:105))continue;
  let el=wrap.children[idx];
  if(!el){el=document.createElement('button');el.className='tag';wrap.appendChild(el)}
  const txt=esc(m.name)+' '+m.value+m.unit;
  if(el.dataset.txt!==txt){el.innerHTML='<span>'+esc(m.name)+'</span>'+m.value+m.unit+'<i></i>';el.dataset.txt=txt}
  el.hidden=false;el.style.setProperty('--c',m.color);const ww=el.offsetWidth;
  const left=clamp(px-ww/2,9,w-ww-9),above=py>130,top=above?py-58:py+25;
  if(top>h-(wide()?94:125)||(!wolf.hidden&&left+ww>w-105&&top>h-207))continue; if(rects.some(([x,y,a])=>Math.abs(y-top)<85&&left<x+a+9&&x<left+ww+9)){el.hidden=true;continue}
  rects.push([left,top,ww]);idx++;
  el.style.transform='translate('+Math.round(left)+'px,'+Math.round(top)+'px)';
  const line=el.querySelector('i');line.style.left=clamp(px-left,6,ww-6)+'px';line.style.height=(above?28:25)+'px';line.style.transform=above?'':'translateY(-31px) rotate(180deg)';
  el.onclick=()=>visit(i);
 }
 for(let i=idx;i<wrap.children.length;i++)wrap.children[i].hidden=true;
}
function fallback(){
 render=null;cv.hidden=true;$('#views').hidden=true;$('#tags').hidden=true;
 toast('Still skyline · 3D unavailable');refreshClimate();requestAnimationFrame(flatLoop);
}
function loop(now){
 if(!render)return;
 requestAnimationFrame(loop);
 if(document.hidden||now-last<(eco?65:32))return;
 const dt=last?Math.min((now-last)/1000,.13):.033;last=now;
 if(!paused)time+=dt;
 if(mode==='tour'&&!paused){
  const p=time-tourStart;
  desired=[turn(.13+sin(p*.157)*1.05),.36-.24*cos(p*.245),sky()[2]+6*sin(p*.216),0,8.6,0];
 }
 let moving=false;
 function smooth(a,b,k){if(Math.abs(b-a)<.001)return b;moving=true;return mix(a,b,1-Math.exp(-dt*k))}
 view=view.map((v,i)=>smooth(v,desired[i],touches.size?21:5.4));
 height.forEach((v,i)=>height[i]=smooth(v,goal[i],3));
 if(paused&&!dirty&&!moving)return;
 dirty=false;
 cam=camera(view,cv.width/cv.height,height);
 try{render(cam,time,height,focus,.22+.63*(metrics[0].level),info.rx||0,info.tx||0,illumination(),flights);rainfall(time);animateShadow(time);labels()}catch(e){console.error(e);fallback()}
}
let touches=new Map(),moved=false;
const gap=()=>{const [a,b]=[...touches.values()];return Math.hypot(a.x-b.x,a.y-b.y)};
cv.onpointerdown=e=>{
 if(!touches.size)moved=false;else moved=true;
 touches.set(e.pointerId,{x:e.clientX,y:e.clientY,x0:e.clientX,y0:e.clientY});
 cv.setPointerCapture(e.pointerId);
};
cv.onpointermove=e=>{
 const a=touches.get(e.pointerId);if(!a)return;
 let dx=e.clientX-a.x,dy=e.clientY-a.y,dist=touches.size===2?gap():0;
 a.x=e.clientX;a.y=e.clientY;
 if(!moved&&Math.hypot(a.x-a.x0,a.y-a.y0)<5)return;
 moved=true;mode='free';setNav();dirty=true;
 if(touches.size===1){desired[0]-=dx*.008;desired[1]=clamp(desired[1]+dy*.006,.05,1.43)}
 if(touches.size===2&&dist>0)desired[2]=clamp(desired[2]*dist/Math.max(1,gap()),22,82);
};
cv.onpointercancel=e=>touches.delete(e.pointerId);
cv.onpointerup=e=>{
 touches.delete(e.pointerId);if(moved||!cam||bare)return;
 let best=-1,nearest=Infinity;
 for(let i=0;i<targets.length;i++){
  const [x,z]=lots[i],p=cam.project([x,height[i]+.5,z],stage.clientWidth,stage.clientHeight),q=cam.project([x,0,z],stage.clientWidth,stage.clientHeight);
  if(p[2]>0&&p[2]<nearest&&Math.abs(p[0]-e.clientX)<Math.max(18,stage.clientHeight*2.4/p[2])&&e.clientY>=p[1]-9&&e.clientY<=q[1]){best=i;nearest=p[2]}
 }
 if(best>=0)visit(best);else toast('Drag to orbit · Pinch to zoom');
};
stage.onclick=()=>{if(bare&&!moved)setBare(false)};
all('nav button').forEach(el=>{el.insertAdjacentHTML('afterbegin',icon(el.dataset.mode));el.onclick=()=>home(el.dataset.mode)});
$('#cells').innerHTML=metrics.map(m=>'<button class="cell" style="--c:'+m.color+'"><div class="label">'+icon(m.sym)+m.name+'</div><div class="value"></div><div class="spark" style="display:flex"></div></button>').join('');
all('.cell').forEach((el,i)=>el.onclick=()=>{switchMap(false);visit(i)});
$('#options').innerHTML=icon('settings');$('#options').onclick=settings;
$('#list').insertAdjacentHTML('beforeend',icon('air'));$('#list').onclick=()=>listView(appMode?'apps':'device');
$('#pause').onclick=pause;$('#close').innerHTML=icon('close');$('#close').onclick=$('#shade').onclick=closePanel;
window.onresize=resize;cv.addEventListener('webglcontextlost',e=>{e.preventDefault();fallback()});
cv.addEventListener('webglcontextrestored',()=>location.reload());
try{render=engine(cv)}catch(e){console.warn(e.message);fallback()}
resize();refreshClimate();updateUI();home('sky');if(render)requestAnimationFrame(loop);
