#version 330 core
in vec3 world,N;
in vec2 uv;
flat in vec3 c;
flat in vec3 dims;
flat in vec2 data;
out vec4 color;
uniform vec3 eye;
uniform vec3 atmosphere;
uniform vec2 screen;
uniform float clockS,power,heat;
uniform sampler2D reflection;
float hash(vec2 p){
    vec3 p3=fract(vec3(p.xyx)*.1031);
    p3+=dot(p3,p3.yzx+33.33);
    return fract((p3.x+p3.y)*p3.z);
}
float noise(vec2 p){
    vec2 i=floor(p),f=fract(p); f=f*f*(3.-2.*f);
    return mix(mix(hash(i),hash(i+vec2(1,0)),f.x),mix(hash(i+vec2(0,1)),hash(i+1.),f.x),f.y);
}
float bar(float dist,float width,float aa) {
    return 1.-smoothstep(width-aa,width+aa,abs(dist));
}
void main() {
    int type=int(data.x+.5);
    float seed=data.y;
    float day=atmosphere.x,night=atmosphere.y,rain=atmosphere.z;
    vec3 v=world-eye;
    float dist=length(v);
    vec3 dir=v/dist;
    vec3 n=normalize(N);
    float face=.5+.5*n.x;
    float sh=smoothstep(0.,17.,world.y);
    float light=(.68+power*.72)*(1.-.33*day+.085*night);
    vec3 accent=mix(c,vec3(1.86,.025,.045),heat*.92);
    vec3 col=vec3(.008,.014,.049)+vec3(.021,.034,.068)*face;
    float brilliance=0.;
    if(type==5) {
        vec2 u=gl_FragCoord.xy/screen;
        vec2 p=world.xz*vec2(2.2,14.);
        float w=noise(p+vec2(.42,1.04)*clockS)+.55*noise(p*1.7-clockS*.72)+.31*noise(p*4.8+clockS);
        vec2 q=u+vec2(.010,.060)*((w-.92)*(1.+rain*.6))*(.38+.94*abs(dir.y));
        vec3 ref=texture(reflection,q).rgb;
        col=ref*vec3(.63,.73,.87)+vec3(.009,.036,.086);
        col+=vec3(.045,.33,.51)*smoothstep(1.18,1.48,w)*.49;
        col+=vec3(.0,.12,.2)*exp(-abs(abs(world.x)-5.5)*1.55);
        float end=smoothstep(65.,157.,dist);
        col=mix(col,mix(mix(vec3(.67,.337,.5),vec3(.67,.75,.97),day),vec3(.12,.06,.31),night),end);
        color=vec4(col,1.);
        return;
    } else if(type==2||type==3||type==7){
        float pulse=type==3?(.17+1.02*pow(max(0.,cos(clockS*3.8+seed)),6.)):1.;
        if(type==7)accent=c*smoothstep(.3,4.5,dist);
        col=accent*light*pulse*(n.y>.5?.24:1.);
        brilliance=1.;
    } else if(type==4) {
        float lane=bar(uv.x-.5,.012,.009)*step(.54,fract(uv.y*dims.z*1.5));
        col+=vec3(.41,.55,.68)*lane;
        col+=mix(vec3(.0,.16,.29),vec3(.32,.045,.12),uv.x)*pow(abs(2.*uv.x-1.),4.);
    } else if(type==6) {
        // Holographic signs on the central towers.
        vec2 a=uv*2.-1.;
        float num=mod(seed,4.);
        float edge=max(abs(a.x),abs(a.y));
        float band=bar(edge-.96,.028,.024);
        float ink=0.;
        if(num<1.){
            ink=bar(fract(a.y*1.66+.38*abs(a.x)-.23*clockS)-.5,.114,.038)*step(abs(a.x),.66);
        } else if(num<2.){
            vec2 p=a*vec2(1.,dims.y/dims.x);
            ink=bar(length(p)-.55,.091,.04)+bar(length(p)-.29,.065,.038);
            ink+=bar(abs(p.x)-.08,.035,.022)*step(.83,abs(p.y));
        } else if(num<3.){
            ink=bar(abs(a.x)-.5,.061,.041)*step(abs(a.y),.73);
            ink+=bar(a.x,.083,.045)*step(abs(a.y),.48);
            ink+=bar(abs(a.y)-.36,.044,.027)*step(abs(a.x),.62);
        } else {
            ink=bar(abs(a.x)-.27*abs(1.+a.y),.082,.041)*step(abs(a.y),.8);
            ink+=bar(abs(a.x)-.57+.27*abs(1.+a.y),.063,.026)*step(abs(a.y),.8);
        }
        col=accent*(.105+band*.93+ink*1.41)*(.86+.14*sin(world.y*37.-clockS*4.));
        brilliance=.7;
    } else if(type==1 && abs(n.y)<.5) {
        // A stable window layout with a small subset of lights changing over time.
        vec2 wall=vec2(uv.x*(abs(n.x)>.9?dims.z:dims.x),world.y);
        float style=mod(seed,5.);
        vec2 grid=wall*vec2(3.6+mod(seed,3.)*.58,3.3+mod(seed,4.)*.405);
        vec2 block=floor(grid), phase=fract(grid)-.5;
        vec2 aa=min(fwidth(grid)*.47,vec2(.39));
        vec2 id=block+vec2(seed,13.*seed+floor(n.x*3.));
        float rand=hash(id);
        float row=hash(vec2(block.y,seed));
        float section=hash(vec2(floor(block.x/3.),seed));
        float occupancy=hash(floor(grid/vec2(3.,2.))+seed);
        float glow=smoothstep(.6,1.,rand*.55+.30*occupancy+.23*row+.21*power);
        if(rand>.86)glow*=.83+.17*sin(clockS*(.5+rand)+id.x*43.);
        float pane=bar(phase.x,style<1.?.436:.326,aa.x+.002)*bar(phase.y,style==2.?.137:.197,aa.y+.002);
        float angle=pow(1.-abs(dot(n,dir)),3.);
        vec3 glass=vec3(.014,.026,.071)+vec3(.018,.048,.101)*face+sh*vec3(.056,.019,.081);
        glass+=accent*.034*section+vec3(.084,.043,.084)*angle;
        glass+=vec3(.21,.047,.036)*max(-n.x*sign(world.x),0.)*sh*sh;
        glass*=.69+.14*section+.22*row;
        vec3 tint=mix(vec3(.19,.52,.94),accent,style==3.?.37:.77);
        if(occupancy>.87)tint=mix(tint,vec3(1.47,.69,.28),.74);
        if(rand>.956)tint+=vec3(.38,.32,.29);
        col=glass+pane*tint*(glow*1.42+.047)*light;
        if(style==1.||style==4.){
            float strip=bar(fract(grid.y*.2)-.018,.029,aa.y*.23+.006);
            col+=accent*.39*strip;
        }
        if(style==3.)col+=accent*.17*bar(fract(grid.x*.333)-.5,.057,.045);
    } else {
        col+=c*.42+vec3(.047,.039,.112)*max(n.y,0.)+vec3(.045,.014,.042)*sh;
        if(n.y>.8) {
            float edge=max(abs(uv.x-.5),abs(uv.y-.5));
            col+=vec3(.042,.083,.154)*bar(edge-.445,.012,.013);
            col+=vec3(.03,.026,.064)*step(.48,fract(uv.x*19.));
        }
    }
    float f=max(0.,dist-18.);
    float sun=exp(-abs(dir.x+.015)*3.7)*max(-dir.z,0.);
    vec3 haze=mix(vec3(.15,.144,.391),vec3(.472,.232,.446),smoothstep(27.,124.,f));
    haze+=vec3(.31,.131,.025)*sun*smoothstep(34.,108.,f);
    col+=day*(1.-brilliance)*vec3(.106,.143,.217)*(.62+face*.47+sh*.53);
    col+=rain*vec3(.017,.023,.042)*max(0.,n.y);
    haze=mix(mix(haze,vec3(.42,.54,.71),day),vec3(.071,.049,.221)+.094*sun,night);
    haze=mix(haze,vec3(.19,.25,.47),rain*.36);
    float fog=1.-exp(-f*f*.000147*(1.+.4*rain));
    col=mix(col,haze,fog*(1.-brilliance*.11));
    col+=vec3(.008,.037,.08)*exp(-max(0.,world.y)*.31);
    color=vec4(col,1.);
}
