#version 330 core
in vec2 uv;
out vec4 color;
uniform sampler2D src;
uniform int first;
void main(){
    vec2 texel=.71/vec2(textureSize(src,0));
    vec3 a=texture(src,uv+texel).rgb+texture(src,uv-texel).rgb
          +texture(src,uv+texel*vec2(1,-1)).rgb+texture(src,uv+texel*vec2(-1,1)).rgb;
    a*=.25;
    if(first==1)a=max(a-.36,vec3(0.));
    color=vec4(a,1.);
}
