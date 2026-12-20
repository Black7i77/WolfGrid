"use strict";
const clamp=(x,l,h)=>Math.max(l,Math.min(h,x)), mix=(a,b,t)=>a+(b-a)*t;
const vadd=(a,b)=>a.map((x,i)=>x+b[i]),mul=(a,v)=>a.map(x=>x*v),dot=(a,b)=>a.reduce((s,x,i)=>s+x*b[i],0);
const sin=Math.sin,cos=Math.cos,PI=Math.PI;
function camera([yaw,pitch,zoom,x,y,z],aspect,heights){
 let target=[x,y,z],s=sin(yaw),c=cos(yaw),u=sin(pitch),v=cos(pitch);
 const f=[-s*v,-u,-c*v],r=[c,0,-s],a=[-s*u,v,-c*u],eye=vadd(target,mul(f,-zoom));
 // Raise the camera smoothly as it passes above rooftops.
 let roof=3;
 function check(X,Z,w,h){
  const k=clamp((Math.max(Math.abs(eye[0]-X),Math.abs(eye[2]-Z))-w)/6,0,1);
  roof=Math.max(roof,mix(h,3,k*k*(3-2*k)));
 }
 for(let i=0;i<lots.length;i++)check(lots[i][0],lots[i][1],2.9,heights[i]*1.22+1.5);
 for(const b of rooftops)check(...b);
 if(eye[1]<roof){
  eye[1]=roof;pitch=Math.atan2(roof-y,zoom*v);u=sin(pitch);v=cos(pitch);
  f.splice(0,3,-s*v,-u,-c*v);a.splice(0,3,-s*u,v,-c*u);
 }
 return {eye,forwardV:f,rightV:r,upV:a,aspect,project(p,w,h){
   let d=vadd(p,mul(eye,-1)),z=dot(d,f);
   return [w/2+dot(d,r)*h/(.854*z),h/2-dot(d,a)*h/(.854*z),z];
 }};
}
const rooftops=[];
for(const src of [blocks,curves])for(let i=0;i<src.length;i+=13){
 if(src[i+9]===1&&src[i+4]>3&&src[i+1]<src[i+4]/2+.6)
   rooftops.push([src[i],src[i+2],Math.max(src[i+3],src[i+5])*.5,src[i+4]*1.14+1.8]);
}
function shape(round){
 const out=[],y=[0,1,0];
 function quad(a,b,c,d,n,u=0,v=1){
  out.push(...a,...n,u,0,...b,...n,v,0,...c,...n,v,1,...c,...n,v,1,...d,...n,u,1,...a,...n,u,0);
 }
 if(!round)for(let k of [-1,1]){
  const h=.5*k;
  quad([-h,-.5,h],[h,-.5,h],[h,.5,h],[-h,.5,h],[0,0,k]);
  quad([h,-.5,h],[h,-.5,-h],[h,.5,-h],[h,.5,h],[k,0,0]);
  quad([-.5,h,h],[.5,h,h],[.5,h,-h],[-.5,h,-h],[0,k,0]);
 }else for(let j=0;j<16;j++){
  const t=2*PI*j/16,u=t+PI/8,m=(t+u)/2,A=[.5*sin(t),-.5,.5*cos(t)],B=[.5*sin(u),-.5,.5*cos(u)];
  quad(A,B,vadd(B,y),vadd(A,y),[sin(m),0,cos(m)],t/2,u/2);
  out.push(...vadd(A,y),...y,.5+A[0],.5+A[2],...vadd(B,y),...y,.5+B[0],.5+B[2],0,.5,0,...y,.5,.5);
 }
 return new Float32Array(out);
}
function engine(cv){
 const g=cv.getContext('webgl2',{alpha:false,antialias:false,depth:false,powerPreference:'low-power'});
 if(!g)throw Error('WebGL 2 unavailable');
 const hdr=g.getExtension('EXT_color_buffer_float')||g.getExtension('EXT_color_buffer_half_float');
 const T=g.TEXTURE_2D,F=g.FRAMEBUFFER,A=g.ARRAY_BUFFER;
 function program(vert,frag){
  let p=g.createProgram(),loc={};
  for(let [k,n] of [[g.VERTEX_SHADER,vert],[g.FRAGMENT_SHADER,frag]]){
   let sh=g.createShader(k);g.shaderSource(sh,shaders[n]);g.compileShader(sh);
   if(!g.getShaderParameter(sh,g.COMPILE_STATUS))throw Error(n+' '+g.getShaderInfoLog(sh));
   g.attachShader(p,sh);g.deleteShader(sh);
  }
  g.linkProgram(p);if(!g.getProgramParameter(p,g.LINK_STATUS))throw Error(g.getProgramInfoLog(p));
  const at=n=>loc[n]===undefined?(loc[n]=g.getUniformLocation(p,n)):loc[n];
  return {use(){g.useProgram(p)},at,
   tex(n,i,target){g.activeTexture(g.TEXTURE0+i);g.bindTexture(T,target?target.tex:null);g.uniform1i(at(n),i)},
   view(cam,t,mirror){g.useProgram(p);for(let name of ['eye','rightV','upV','forwardV']){
    let [x,y,z]=cam[name];g.uniform3f(at(name),x,mirror?-y:y,z);
   }g.uniform1f(at('aspect'),cam.aspect);g.uniform1f(at('clockS'),t)}
  };
 }
 function mesh(round,data){
  const va=g.createVertexArray(),verts=shape(round),buf=g.createBuffer();
  g.bindVertexArray(va);g.bindBuffer(A,g.createBuffer());g.bufferData(A,verts,g.STATIC_DRAW);
  for(let i=0;i<7;i++){
   if(i===3)g.bindBuffer(A,buf);
   g.enableVertexAttribArray(i);g.vertexAttribPointer(i,i===2?2:i===6?4:3,g.FLOAT,false,i<3?32:52,(i<3?i:i-3)*12);
   if(i>=3)g.vertexAttribDivisor(i,1);
  }
  if(data)g.bufferData(A,data,g.STATIC_DRAW);
  let count=data?data.length/13:0;
  return {upload(d){g.bindBuffer(A,buf);g.bufferData(A,d,g.DYNAMIC_DRAW);count=d.length/13},
   draw(skip=0){g.bindVertexArray(va);g.drawArraysInstanced(g.TRIANGLES,0,verts.length/8,count-skip)}};
 }
 function target(depth){
  const fb=g.createFramebuffer(),tex=g.createTexture(),dep=depth?g.createRenderbuffer():null;
  let w,h;
  return {tex,resize(W,H){
   w=Math.max(1,W);h=Math.max(1,H);g.bindFramebuffer(F,fb);g.bindTexture(T,tex);
   g.texImage2D(T,0,hdr?g.RGBA16F:g.RGBA8,w,h,0,g.RGBA,hdr?g.HALF_FLOAT:g.UNSIGNED_BYTE,null);
   for(let a of [g.TEXTURE_MIN_FILTER,g.TEXTURE_MAG_FILTER])g.texParameteri(T,a,g.LINEAR);
   for(let a of [g.TEXTURE_WRAP_S,g.TEXTURE_WRAP_T])g.texParameteri(T,a,g.CLAMP_TO_EDGE);
   g.framebufferTexture2D(F,g.COLOR_ATTACHMENT0,T,tex,0);
   if(dep){g.bindRenderbuffer(g.RENDERBUFFER,dep);g.renderbufferStorage(g.RENDERBUFFER,g.DEPTH_COMPONENT24,w,h);
    g.framebufferRenderbuffer(F,g.DEPTH_ATTACHMENT,g.RENDERBUFFER,dep)}
   if(g.checkFramebufferStatus(F)!==g.FRAMEBUFFER_COMPLETE)throw Error('Framebuffer unavailable');
  },bind(){g.bindFramebuffer(F,fb);g.viewport(0,0,w,h);return [w,h]}};
 }
 const sky=program('base.vert','sky.frag'),city=program('city.vert','city.frag'),down=program('base.vert','down.frag'),finish=program('base.vert','finish.frag');
 const frame=target(true),ref=target(true),bloom=Array.from({length:5},()=>target(false));
 const solid=mesh(false,blocks),round=mesh(true,curves),towers=[mesh(false),mesh(true)],cars=mesh(false);
 const shapes=[buildings,cylinders],cache=shapes.map(a=>a.slice()),vehicles=new Float32Array(13*600);
 let prev='',W=0,H=0;
 function draw(cam,t,heights,focus,power,rx,tx,air=[0,0,0],traffic=true){
  let w=cv.width,h=cv.height;
  if(W!==w||H!==h){
   frame.resize(w,h);ref.resize(w>>1,h>>1);bloom.forEach((b,i)=>b.resize(w>>(i+1),h>>(i+1)));W=w;H=h;
  }
  const signature=focus+':'+heights.map(v=>v.toFixed(2)).join(',');
  if(signature!==prev){
   shapes.forEach((src,j)=>{
    let dst=cache[j],i=0;
    lots.forEach((lot,index)=>{
     const k=heights[index]/lot[2],gain=index===focus?2.15:1;
     for(let end=i+lot[5+j]*13;i<end;i+=13){
      dst[i+1]=.46+(src[i+1]-.46)*k;dst[i+4]=src[i+4]*k;
      for(let c=6;c<9;c++)dst[i+c]=src[i+c]*gain;
     }
    });towers[j].upload(dst);
   });prev=signature;
  }
  let n=0;
  function mover(x,y,z,w,h,d,c){vehicles.set([x,y,z,w,h,d,...c,7,0,0,0],n);n+=13}
  for(let i=0;i<218;i++){
   let side=i%2*2-1,m=((i*73.67+t*(2.8+.47*(i%7)))%96-48)*side;
   const c=i%3===0?[4,1.4,.2]:side>0?[4,.2,.75]:[.14,2.5,4];
   if(i<118)mover(((i>>1)%2?1:-1)*(6.23+7.01*((i>>2)%4))+.26*side,.56,m,.095,.08,.37,c);
   else {let z=[-30,-16,6,16,25,35][(i>>1)%6];mover(m,z===6?2.95:1.83,z+.27*side,.4,.085,.11,c)}
  }
  let total=rx+tx,flow=clamp(Math.log10(1+total/1024)/4.75,0,1);
  for(let i=0;i<Math.round(flow*60);i++){
   let d=i*.618%1<rx/total?1:-1,z=d*((i*19.67+t*(5.2+i%6))%126-63),x=d*(.36+i*1.768%4.1),y=6.54+i*2.311%8.94+.41*sin(z*.19+i);
   let c=d>0?[.14,2,4]:[4,.1,.5];
   mover(x,y,z,.13,.07,.29,[1.5,2,3]);mover(x,y,z-.08*d,.38,.036,.072,c);mover(x,y,z-d*.57,.038,.035,.88,c);
  }
  // Passenger shuttles have dark hulls, twin thrust pods, a windscreen
  // and swept glow strips. Network trails remain a separate layer.
  if(traffic)for(let i=0;i<12;i++){
   const side=i%2?1:-1,across=i%3===0;
   const route=side*((i*23.1+t*(3.7+i%5*.77))%104-52);
   const y=7.6+(i*2.65%7.3)+.18*sin(t*1.5+i),lane=side*(1.2+(i*.93%2.4));
   const neon=i%3===0?[.54,.32,4]:i%3===1?[.07,1.64,3.4]:[3.1,.12,.59];
   function part(dx,dy,dz,w,h,d,c){
    if(across)mover(route+side*dz,y+dy+7.3,-12+i*1.93+dx,d,h,w,c);
    else mover(lane+dx,y+dy,route+side*dz,w,h,d,c);
   }
   part(0,0,0,.52,.15,1.04,[.053,.073,.17]);
   part(0,.097,-.03,.39,.115,.55,[.15,.27,.61]);
   part(0,.085,.26,.37,.076,.07,[.47,.83,1.5]);
   part(0,0,.53,.39,.042,.047,[1.6,1.8,2.5]);
   for(let k of [-1,1]){
    part(.34*k,.012,-.12,.27,.093,.36,[.079,.087,.19]);
    part(.45*k,.023,-.24,.129,.16,.69,[.15,.18,.27]);
    part(.45*k,.109,-.24,.077,.024,.56,neon);
    part(.45*k,.032,-.65,.105,.089,.19,neon);
    part(.45*k,.032,-1.11,.041,.04,.77,mul(neon,.71));
    part(.45*k,.032,-1.81,.024,.025,.69,mul(neon,.29));
   }
  }
  cars.upload(vehicles.subarray(0,n));
  for(const m of [true,false]){
   const [rw,rh]=(m?ref:frame).bind();
   g.disable(g.DEPTH_TEST);g.disable(g.CULL_FACE);g.clear(g.DEPTH_BUFFER_BIT);
   sky.view(cam,t,m);g.uniform3fv(sky.at("atmosphere"),air);g.bindVertexArray(null);g.drawArrays(g.TRIANGLES,0,3);
   g.enable(g.DEPTH_TEST);g.enable(g.CULL_FACE);g.frontFace(m?g.CW:g.CCW);
   city.view(cam,t,m);g.uniform3fv(city.at("atmosphere"),air);g.uniform1f(city.at('power'),power);g.uniform2f(city.at('screen'),rw,rh);
   city.tex('reflection',0,m?null:ref);
   solid.draw(m?1:0);round.draw();towers[0].draw();towers[1].draw();cars.draw();
  }
  g.disable(g.CULL_FACE);g.disable(g.DEPTH_TEST);g.bindVertexArray(null);down.use();
  bloom.forEach((b,i)=>{b.bind();down.tex('src',0,i?bloom[i-1]:frame);g.uniform1i(down.at('first'),i?0:1);g.drawArrays(g.TRIANGLES,0,3)});
  g.bindFramebuffer(F,null);g.viewport(0,0,w,h);finish.use();finish.tex('src',0,frame);
  bloom.forEach((b,i)=>finish.tex('b'+(i+1),i+1,b));g.drawArrays(g.TRIANGLES,0,3);
 }
 return draw;
}
