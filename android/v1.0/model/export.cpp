// Bake the WolfGrid C++ geometry into instanced meshes for mobile WebGL.
#include "city.h"
#include <cstdio>
#include <iostream>
#include <string>
using std::cout;
void writeMesh(const char* name,const vector<Instance>& v) {
    cout<<"const "<<name<<"=new Float32Array([\n";
    for(const Instance& inst:v){
        for(auto val:{inst.pos.x,inst.pos.y,inst.pos.z,inst.size.x,inst.size.y,inst.size.z,
            inst.color.x,inst.color.y,inst.color.z,inst.type,inst.seed,inst.yaw,inst.tilt})
            printf("%.5g,",val);
        cout<<"\n";
    }
    cout<<"]);\n";
}
int main(){
    City c;
    cout<<"const lots=[\n";
    for(int i=0;i<(int)c.sites.size();++i){
        Site p=c.sites[i]; Batch b;
        float h=i<6 ? (i==0?15.5f:i==1?17.f:14.f)*p.scale : (7+(i*31%7))*p.scale;
        if(i==3 || i==5 || i==6)h*=.79f;
        if(i==11 || i==12 || i>19)h*=.66f;
        V cols[]={ice,rose,violet,jade,gold,blue};
        V color=i<6?cols[i]:p.color;
        c.tower(b,p.x,p.z,p.w,p.d,h,color,p.style,i+13,true,true);
        if (i<6){
            b.ring({p.x,h+1.42f,p.z},p.w*.77,color*1.65,.056,0,24);
            b.ring({p.x,h+1.62f,p.z},p.w*.68,color*.89,.03,0,24);
        }
        cout<<"["<<p.x<<","<<p.z<<","<<h<<","<<p.w<<","<<p.d<<","<<b.cubes.size()<<","<<b.rounds.size()<<"],\n";
        for(auto &v:b.cubes)c.live.cubes.push_back(v);
        for(auto &v:b.rounds)c.live.rounds.push_back(v);
    }
    cout<<"];\n";
    writeMesh("blocks",c.base.cubes);writeMesh("curves",c.base.rounds);
    writeMesh("buildings",c.live.cubes);writeMesh("cylinders",c.live.rounds);
}
