#version 330 core
in vec2 uv;
in vec4 c;
uniform sampler2D atlas;
out vec4 color;
void main(){ color=vec4(c.rgb,c.a*texture(atlas,uv).r); }
