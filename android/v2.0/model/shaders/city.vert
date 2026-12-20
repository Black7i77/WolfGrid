#version 330 core
layout(location=0) in vec3 point;
layout(location=1) in vec3 normal;
layout(location=2) in vec2 tex;
layout(location=3) in vec3 origin;
layout(location=4) in vec3 size;
layout(location=5) in vec3 tint;
layout(location=6) in vec4 attr;
uniform vec3 eye,forwardV,rightV,upV;
uniform float aspect;
out vec3 world,N;
out vec2 uv;
flat out vec3 c;
flat out vec3 dims;
flat out vec2 data;
mat2 rot(float a){float x=cos(a), y=sin(a);return mat2(x,y,-y,x);}
vec3 turn(vec3 v){
    v.yz=rot(attr.w)*v.yz;
    v.zx=rot(attr.z)*v.zx;
    return v;
}
void main(){
    uv=tex; c=tint; dims=size; data=attr.xy;
    N=turn(normal);
    world=origin+turn(size*point);
    vec3 local=world-eye;
    float z=dot(local,forwardV);
    gl_Position=vec4(dot(local,rightV)/(.427*aspect),dot(local,upV)/.427,1.0007*z-.14,z);
}
