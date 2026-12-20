#version 330 core
in vec2 uv;
out vec4 color;
uniform sampler2D src,b1,b2,b3,b4,b5;
uniform float heat;
void main(){
    vec3 a=texture(src,uv).rgb;
    vec3 bloom=texture(b1,uv).rgb*.22+texture(b2,uv).rgb*.34+texture(b3,uv).rgb*.42+
        texture(b4,uv).rgb*.48+texture(b5,uv).rgb*.46;
    a+=bloom*.71;
    a=min(a,vec3(.69))+.322*(1.-exp(-max(vec3(0.),a-.69)*3.12));
    vec2 v=uv-.5;
    a*=1.02-.29*dot(v,v);
    a+=vec3(.45,.0,.02)*heat*dot(v,v);
    float d=fract(52.982*fract(dot(gl_FragCoord.xy,vec2(.06711,.00584))));
    color=vec4(a+(d-.5)/255.,1.);
}
