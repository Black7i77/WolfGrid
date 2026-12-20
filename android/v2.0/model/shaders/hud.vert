#version 330 core
layout(location=0) in vec2 pos;
layout(location=1) in vec2 tc;
layout(location=2) in vec4 tint;
uniform vec2 size;
out vec2 uv;
out vec4 c;
void main(){
    gl_Position=vec4(pos*vec2(2.,-2.)/size+vec2(-1.,1.),0,1);
    uv=tc;c=tint;
}
