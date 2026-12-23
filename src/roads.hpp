#pragma once
#include "map.hpp"

// Cut all through streets at the same nodes as side streets. Each curb
// return connects two consecutive arms in clockwise order.
struct StreetNetwork {
    struct Mouth {
        V f,p;
        float half,cut;
        V edge(float x)const{return p+cross(f,up)*x;}
    };
    struct Crossing {V p;vector<Mouth> arms;};
    struct Link {Path path;float half;int start,end,first,last;};
    vector<Crossing> nodes;
    vector<Link> links;
    static float wedge(V a,V b){return a.x*b.z-a.z*b.x;}
    static float angle(const Mouth& a,const Mouth& b){return modulo(yaw(b.f)-yaw(a.f),tau);}
    explicit StreetNetwork(const Map& map){
        auto junction=[&](V p){
            for(auto& n:nodes)if(len2(n.p-p)<.04f)return;
            nodes.push_back({p,{}});
        };
        // Include elbows, but keep the short chords of a mountain bend
        // together so a bend never turns into a chain of intersections.
        for(auto& r:map.roads){
            junction(r.pts.front());junction(r.pts.back());
            for(size_t i=1;i+1<r.pts.size();i++)
                if(dot(norm(r.pts[i]-r.pts[i-1]),norm(r.pts[i+1]-r.pts[i]))<.75f)junction(r.pts[i]);
        }
        for(size_t i=0;i<map.roads.size();i++)for(size_t j=0;j<i;j++){
            auto& a=map.roads[i].pts;auto& b=map.roads[j].pts;
            for(size_t m=1;m<a.size();m++)for(size_t n=1;n<b.size();n++){
                V u=a[m]-a[m-1],v=b[n]-b[n-1],delta=b[n-1]-a[m-1];
                float det=wedge(u,v);
                if(fabsf(det)<.0001f)continue;
                float t=wedge(delta,v)/det,s=wedge(delta,u)/det;
                if(t>=0&&t<=1&&s>=0&&s<=1)junction(a[m-1]+u*t);
            }
        }
        for(auto& r:map.roads){
            Path line;line.append(r.pts);
            vector<std::pair<float,int>> cuts;
            for(int i=0;i<int(nodes.size());i++)for(size_t j=1;j<line.points.size();j++){
                V a=line.points[j-1],d=line.points[j]-a;
                float t=clamp(dot(nodes[i].p-a,d)/len2(d));
                if(len2(a+d*t-nodes[i].p)<.04f){
                    cuts.push_back({line.dist[j-1]+t*len(d),i});break;
                }
            }
            std::sort(cuts.begin(),cuts.end());
            for(size_t i=1;i<cuts.size();i++){
                auto [a,start]=cuts[i-1];auto [b,end]=cuts[i];
                Path p;p.add(nodes[start].p);
                for(size_t k=1;k+1<line.points.size();k++)
                    if(line.dist[k]>a+.1f&&line.dist[k]<b-.1f)p.add(line.points[k]);
                p.add(nodes[end].p);
                auto arm=[&](int id,V dir){
                    auto& arms=nodes[id].arms;
                    arms.push_back({dir,{},r.width*.5f,18.f});
                    return int(arms.size()-1);
                };
                links.push_back({p,r.width*.5f,start,end,arm(start,p.dir(0)),arm(end,-p.dir(p.total))});
            }
        }
        for(auto& n:nodes)for(auto& a:n.arms)for(auto& b:n.arms)if(&a!=&b){
            float theta=acosf(clamp(dot(a.f,b.f),-1,1));
            if(theta<pi*.51f)a.cut=std::max(a.cut,std::min(51.f,5.f+std::max(a.half,b.half)/tanf(std::max(.08f,theta*.5f))));
        }
        for(auto& link:links){
            auto& p=link.path;
            auto place=[&](Mouth& m,bool back){
                m.cut=std::min(m.cut,p.total*.44f);
                float d=back?p.total-m.cut:m.cut;
                m.p=p.atDistance(d);m.f=p.dir(d,3)*(back?-1:1);
            };
            place(nodes[link.start].arms[link.first],false);
            place(nodes[link.end].arms[link.last],true);
        }
    }
    static V curve(const Mouth& a,const Mouth& b,float offset,float t){
        V p=a.edge(a.half+offset),q=b.edge(-b.half-offset);
        float theta=angle(a,b),d=len(q-p);
        float handle=theta>pi+.02f?d*.66f:theta<pi-.02f?d*.39f:d/3;
        float s=1-t;
        return p*(s*s*s)+(p-a.f*handle)*(3*t*s*s)+(q-b.f*handle)*(3*t*t*s)+q*(t*t*t);
    }
};
