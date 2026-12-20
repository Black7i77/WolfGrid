#version 330 core
in vec2 uv;
out vec4 color;
uniform vec3 forwardV,rightV,upV;
uniform float aspect,clockS;
uniform vec3 atmosphere;
float hash(vec2 p){
    vec3 p3=fract(vec3(p.xyx)*.1031);
    p3+=dot(p3,p3.yzx+33.33);
    return fract((p3.x+p3.y)*p3.z);
}
float noise(vec2 p){
    vec2 i=floor(p), f=fract(p); f=f*f*(3.-2.*f);
    return mix(mix(hash(i),hash(i+vec2(1,0)),f.x),mix(hash(i+vec2(0,1)),hash(i+1.),f.x),f.y);
}
void main() {
    vec3 d=normalize(forwardV+.427*((uv.x*2.-1.)*rightV*aspect+(uv.y*2.-1.)*upV));
    float h=max(d.y,0.);
    vec3 s=normalize(vec3(-.06,.072,-1));
    float a=length(d-s);
    vec3 col=mix(vec3(.023,.032,.123),vec3(.216,.174,.48),1.-smoothstep(.006,.302,h));
    float dawn=exp(-a*a*2.);
    col=mix(col,vec3(.889,.296,.392),(.34+.66*dawn)*exp(-h*12.));
    col+=vec3(.428,.223,.116)*exp(-a*6.4);
    vec2 pt=vec2(atan(d.x,-d.z),d.y);
    vec2 star=pt*326.;
    float n=hash(floor(star));
    if(n>.977)col+=vec3(.63,.89,1.)*smoothstep(.045,.23,h)*(.7+.27*sin(clockS*1.5+313.*n))*
        (1.-smoothstep(.01,.34,length(fract(star)-.5)))*(.25+.65*hash(floor(star)+11.));
    vec2 q=pt*vec2(7.,78.)+vec2(clockS*.01,0.);
    float wisps=noise(q)+.44*noise(q*2.75)+.18*noise(q*6.);
    float strand=smoothstep(.86,1.35,wisps)*exp(-abs(h-.079)*11.);
    col+=vec3(.33,.138,.147)*strand;
    float r=.089;
    float disk=1.-smoothstep(r-.0007,r+.0008,a);
    float y=(d.y-s.y)/r;
    float cut=1.-smoothstep(.158,.174,fract(y*6.8));
    if(y<-.08)disk*=1.-cut*smoothstep(.055,.35,-y);
    vec3 sun=mix(vec3(1.6,.245,.202),vec3(1.54,1.13,.562),smoothstep(-.8,.85,y));
    col=mix(col,sun,disk);
    col+=vec3(.38,.175,.094)*exp(-abs(a-r)*45.);
    // Local-clock daylight and moonlight. The middle of the cycle
    // keeps the synthwave sun from the original desktop scene.
    float day=atmosphere.x,night=atmosphere.y,rain=atmosphere.z;
    vec3 daySky=mix(vec3(.145,.47,.87),vec3(.75,.67,.61),exp(-h*8.));
    daySky+=vec3(.4,.32,.25)*strand+vec3(.2,.17,.10)*exp(-a*8.);
    daySky=mix(daySky,vec3(1.45,1.3,1.12),1.-smoothstep(.054,.056,a));
    vec3 noct=mix(vec3(.005,.011,.062),vec3(.19,.088,.44),exp(-h*9.));
    noct+=vec3(.065,.153,.38)*exp(-a*7.)+vec3(.082,.032,.127)*strand;
    float m=1.-smoothstep(.063,.064,a);
    float crater=noise(pt*117.)*.072+noise(pt*53.)*.135;
    noct+=m*(vec3(.57,.63,.72)-crater*1.45)+vec3(.14,.26,.37)*exp(-abs(a-.064)*64.);
    noct+=vec3(.49,.73,1.1)*step(.966,n)*smoothstep(.018,.12,h)*
      (1.-smoothstep(.015,.33,length(fract(star)-.5)))*(.64+.32*sin(clockS*1.3+117.*n));
    col=mix(mix(col,daySky,day),noct,night);
    float stormCloud=noise(pt*vec2(4.,18.)+vec2(.023*clockS,3.))*.7+wisps*.25;
    col=mix(col,vec3(.05,.08,.18)+vec3(.25,.28,.49)*stormCloud,
            rain*(.17+.51*smoothstep(.34,.98,stormCloud)));
    color=vec4(col,1.);
}
