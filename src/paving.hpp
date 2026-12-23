#pragma once
void World::paving(){
    StreetNetwork graph(map);
    V asphalt=rgb(0x4d5061),paint=rgb(0xfff9df),gold=rgb(0xffb03a);
    V walk=rgb(0x9295a2),curb=rgb(0xdcd6cb),concrete=rgb(0x645f75);
    auto roadNormal=[](V p){
        V x=flat(.75f,0),z=flat(0,.75f);
        return norm(cross(ground(p+z)-ground(p-z),ground(p+x)-ground(p-x)));
    };
    // A solid curb with a return down to the verge hides the terrain edge.
    auto edge=[&](Mesh& m,auto section,V n){
        auto strip=[&](float a,float b,float y,float end,V color,int kind){
            m.quad(section(a,y,0),section(b,end,0),section(b,end,1),section(a,y,1),color,kind,n);
        };
        strip(-.74f,-.55f,.061f,.061f,paint,STRIPE);
        strip(0,0,.02f,.10f,concrete,MATTE);
        strip(0,.31f,.10f,.10f,curb,CONCRETE);
        strip(.31f,3.8f,.10f,-.056f,walk,CONCRETE);
        strip(3.8f,3.8f,-.056f,-.79f,concrete,MATTE);
    };
    constexpr int bands=6;
    for(auto& l:graph.links){
        auto& start=graph.nodes[l.start].arms[l.first];
        auto& finish=graph.nodes[l.end].arms[l.last];
        auto& path=l.path;float w=l.half;
        float length=path.total-start.cut-finish.cut;
        // Keep a constant dash pitch across the spline's segment boundaries.
        bool straight=path.points.size()==2;
        bool level=straight&&height(start.p)==0&&height(finish.p)==0&&height((start.p+finish.p)*.5f)==0;
        int count=level?std::max(1,int(roundf(length/6))):2*std::max(1,int(roundf(length/6)));
        auto frame=[&](int i){
            float d=start.cut+length*(float(i)/count);
            V f=i==0?start.f:i==count?-finish.f:path.dir(d,6);
            return at(i==0?start.p:i==count?finish.p:path.atDistance(d),yaw(f));
        };
        Basis a=frame(0);
        for(int i=1;i<=count;i++){
            Basis b=frame(i);
            V p=(a.o+b.o)*.5f,n=roadNormal(p);
            auto& m=chunk(p).base;
            auto pt=[&](float x,float offset,int end){return ground((end?b:a)({x,0,0}),offset);};
            auto strip=[&](float x,float y,float off,V color,int mat=STRIPE){
                m.quad(pt(x,off,0),pt(y,off,0),pt(y,off,1),pt(x,off,1),color,mat,n);
            };
            if(level)strip(-w,w,.02f,asphalt,ROAD);
            else for(int j=0;j<bands;j++)strip(w*(2.f*j/bands-1),w*(2.f*(j+1)/bands-1),.02f,asphalt,ROAD);
            strip(-.11f,.11f,.061f,gold);
            for(float side:{-1.f,1.f}){
                if(w>=9){
                    float x=w*.49f*side;
                    if(level){
                        V u=pt(x-.09f,.063f,0),v=pt(x+.09f,.063f,0),dash=(b.o-a.o)*.5f;
                        m.quad(u,v,v+dash,u+dash,paint,STRIPE,n);
                    }else if(i%2)strip(x-.09f,x+.09f,.063f,paint);
                }
                auto section=[&](float x,float off,int end){return pt((w+x)*side,off,end);};
                if(!water(p))edge(m,section,n);
                else{
                    strip((w-.74f)*side,(w-.55f)*side,.061f,paint);
                    V u=section(0,.02f,0),v=section(0,.02f,1);
                    m.quad(u,v,v-up*4,u-up*4,concrete);
                    shoreRails.push_back({u,v,false});
                }
            }
            a=b;
        }
    }
    // Tessellate a single junction surface from its shared boundary, so
    // neither paint nor sidewalk can project through a crossing street.
    for(auto& node:graph.nodes){
        auto& arms=node.arms;
        std::sort(arms.begin(),arms.end(),[](auto& a,auto& b){return yaw(a.f)<yaw(b.f);});
        auto& m=chunk(node.p).base;
        float radius=0;
        for(auto& arm:arms)radius=std::max(radius,arm.cut+arm.half);
        int rings=height(node.p)>.001f?int(ceilf(radius/4)):1;
        auto fill=[&](V a,V b){
            auto vertex=[&](V p,int j){return ground(mix(node.p,p,float(j)/rings),.02f);};
            m.tri(vertex(a,0),vertex(a,1),vertex(b,1),asphalt,ROAD,roadNormal(node.p));
            for(int j=1;j<rings;j++){
                V u=vertex(a,j),v=vertex(b,j),x=vertex(a,j+1),y=vertex(b,j+1);
                m.quad(u,x,y,v,asphalt,ROAD,roadNormal((u+y)*.5f));
            }
        };
        for(size_t j=0;j<arms.size();j++){
            auto& a=arms[j];auto& b=arms[(j+1)%arms.size()];
            auto at=[&](int i){return a.edge((2.f*i/bands-1)*a.half);};
            for(int i=0;i<bands;i++)fill(at(i),at(i+1));
            int steps=std::max(9,int(ceilf(len(at(bands)-b.edge(-b.half))/2)));
            for(int i=0;i<steps;i++){
                auto section=[&](float x,float y,int end){
                    return ground(StreetNetwork::curve(a,b,x,float(i+end)/steps),y);
                };
                V p=section(0,0,0),q=section(0,0,1);
                fill(p,q);edge(m,section,roadNormal((p+q)*.5f));
            }
        }
    }
}
