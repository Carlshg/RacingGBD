#pragma once
void World::wilds(){
    RNG r{711277};
    RNG verge{300519};
    // Twin worn wheel tracks with broken edges. Match the height mesh in
    // short sections so the gravel follows the hills rather than floating.
    for(const auto& line:map.trails){
        for(int i=1;i<int(line.size());i++){
            V a=line[i-1],b=line[i];
            V left=cross(norm(line[i]-line[std::max(0,i-2)]),up);
            V rightEdge=cross(norm(line[std::min(i+1,int(line.size())-1)]-a),up);
            // Alternating banks of grass and flowers on the gravel shoulders.
            for(float side:{-1.f,1.f}){
                V p=mix(a,b,verge.range(.12f,.88f))+left*(side*verge.range(7.7f,11.2f));
                if(water(p)||map.surface(p).edge<6||stuntLane(p,5)||reserved(p))continue;
                auto& d=chunk(p).detail;
                size_t first=d.v.size();
                if(verge.pick(4)==0&&map.trailGap(p)>7.1f){
                    map.plant(p+left*.45f,1.37f,true,0x8ac93b);
                    d.rock(ground(p,.41f),{1.71f,1.36f,1.98f},rgb(0x39854c),MATTE,5);
                    d.rock(ground(p+left,.64f),{1.45f,.93f,1.75f},rgb(0x7dae3f),MATTE,5);
                }
                V blossom=rgb(i%3==0?0xffba24:i%3==1?0xffecd4:0xf764ac);
                for(int k=0;k<23;k++){
                    V foot=p+fwd(verge.range(0,tau))*verge.range(.25f,4.4f);
                    if(map.trailGap(foot)<5.4f)continue;
                    foot=ground(foot,-.28f);
                    V tip=foot+up*verge.range(.8f,1.67f)+left*.32f;
                    V blade=fwd(verge.range(0,tau))*.19f;
                    d.tri(foot-blade,foot+blade,tip,rgb(k%2?0x5c9637:0x84b043),MATTE,up);
                    if(k%2==0)d.tri(tip-blade,tip+blade,tip+up*.29f,blossom,MATTE,up);
                }
                d.foliage(first,height(p)-.28f,true);
            }
            for(int j=0;j<4;j++){
                float t=j*.25f,u=t+.25f;
                V p=mix(a,b,t),q=mix(a,b,u);
                if(map.surface((p+q)*.5f).edge<1.6f||stuntLane(p))continue;
                Mesh& m=chunk(p).base;
                V one=mix(left,rightEdge,t),two=mix(left,rightEdge,u);
                auto strip=[&](float x,float z,V c){
                    m.quad(ground(p+one*x),ground(p+one*z),ground(q+two*z),ground(q+two*x),c,GRAVEL,up);
                };
                V base=rgb(0xae8057)*r.range(.95f,1.05f);
                strip(-1,1,base);
                for(float s:{-1.f,1.f}){
                    strip(s,s*2.35f,base*1.17f);strip(s*2.35f,s*4.74f,base);
                    V point=p+one*s*r.range(4.5f,6.45f);
                    auto& d=chunk(p).detail;
                    d.tri(ground(p+one*s*4.5f),ground(point),ground(q+two*s*4.5f),base,GRAVEL,up);
                    if(j%2)d.rock(ground(point),{.31f,.17f,.26f},rgb(0x91857c),MATTE,4);
                }
            }
        }
        for(int end:{0,1}){
            V p=end?line.back():line.front(),f=norm((end?line[line.size()-2]:line[1])-p);
            V sign=p+f*19+cross(f,up)*6;
            Mesh& m=chunk(sign).detail;m.m=at(ground(sign),yaw(f));
            m.box({0,1.44f,0},{.22f,3.8f,.22f},rgb(0x583f37));
            m.box({0,3.1f,0},{4.32f,1.28f,.22f},rgb(0x206b59));
            m.word({0,3.1f,.14f},{1,0,0},"TRAIL",.78f,white);
            m.m={};
        }
    }
    auto clear=[&](V p,float margin){
        if(water(p)||map.surface(p).edge<margin||map.trailGap(p)<margin+2||reserved(p)||stuntLane(p,margin))return false;
        for(auto& c:cities)if(c.contains(p,34))return false;
        for(auto& w:workshops)if(len2(w.center()-p)<sq(34))return false;
        if(p.z>500&&p.z<1410&&p.x>-990&&p.x<40)return false;
        return true;
    };
    // Small stands of cedar, bamboo, and autumn maple leave open glades
    // between them. The tall silhouettes live in the distant sector pass.
    for(int grove=0;grove<514;grove++){
        V center=flat(r.range(-1930,1930),r.range(-1930,1930));
        if(!clear(center,18))continue;
        int kind=center.z< -745?0:center.x< -600?1:grove%3;
        float radius=r.range(22,66);
        for(int j=0;j<17;j++){
            V p=center+fwd(r.range(0,tau))*r.range(4,radius);
            if(!clear(p,6))continue;
            V a=ground(p,-.4f);
            float h=r.range(4.4f,11.4f);
            V tip=a+up*h;
            Mesh& m=chunk(p).base;
            size_t first=m.v.size(),nearFirst=chunk(p).detail.v.size();
            if(kind==0){
                m.tube(a,tip,.27f,.08f,rgb(0x4c3b39),4,MATTE,false);
                m.tube(a+up*(h*.35f),tip+up*h*.43f,h*.38f,.06f,rgb(0x195958),6,MATTE,false);
                m.tube(a+up*(h*.78f),tip+up*h*.76f,h*.29f,.05f,rgb(j%2?0x238070:0x41865c),5,MATTE,false);
                map.plant(p,.25f,false,0x3c9564,h-.4f);
            }else if(kind==1){
                m.tube(a,tip-up*.6f,.22f,.13f,rgb(0x483337),4,MATTE,false);
                m.rock(tip-up*.75f,V{.52f,.42f,.45f}*h,rgb(j%3==0?0xd52c22:j%3==1?0xff9632:0xbfc930),MATTE,6);
                map.plant(p,.21f,false,j%3==0?0xef4824:j%3==1?0xff9632:0xbfc930,h-1);
            }else{
                auto& d=chunk(p).detail;
                for(int k=-1;k<=1;k++){
                    V base=a+flat(.79f*k,0);
                    V end=tip+flat(k*1.36f,.61f*k);
                    map.plant(base,.13f,false,0x78b951,h-.4f);
                    (k?d:m).tube(base,end,.104f,.072f,rgb(0x578942),4,MATTE,false);
                    for(int i=0;i<5;i++){
                        V b=mix(base,end,.48f+.1f*i);
                        V side=fwd((i+1)*2.399f);
                        d.tri(b,b+up*.62f,b+side*2+up*1.09f,rgb(i%2?0x629f3c:0x2d8460),MATTE,up);
                    }
                }
                m.rock(tip,{2.9f,2.1f,2.62f},rgb(0x64ab45),MATTE,5);
            }
            m.foliage(first,a.y,false);
            chunk(p).detail.foliage(nearFirst,a.y,false);
            pool(p,h*.96f,{},.6f);
        }
    }
    // Volcanic outcrops and meadow patches. Flowers and tall grass use a
    // few triangles each in the near pass only.
    for(int i=0;i<2250;i++){
        V p=flat(r.range(-1970,1970),r.range(-1970,1970));
        if(!clear(p,6))continue;
        if(i%5==0&&clear(p,13)){
            float s=r.range(1.05f,p.z< -730?6.7f:3.5f);
            chunk(p).base.rock(ground(p,-.52f),V{1.13f,.91f,1}*s,rgb(i%2?0x6a7281:0x807975),MATTE,6);
            map.block(p,1.55f*s,1.52f*s);pool(p,s*2.75f,{},.85f);
        }
        int count=i%4==0?76:24;
        V flower=rgb(i%4==0?0xffce36:i%4==1?0xfffbdd:i%4==2?0xf78cae:0x8161dc);
        for(int j=0;j<count;j++){
            V a=p+flat(r.range(-14,14),r.range(-7,7));
            if(map.surface(a).edge<1.2f||map.trailGap(a)<4.7f||stuntLane(a))continue;
            Mesh& m=chunk(a).detail;
            size_t first=m.v.size();
            a=ground(a,-.31f);
            V side=fwd(r.range(0,tau));
            V b=a+up*r.range(.62f,1.26f)+side*.22f;
            m.tri(a-side*.17f,a+side*.17f,b,rgb(0x5e982f),MATTE,up);
            V crossBlade=cross(side,up)*.18f;
            m.tri(a-crossBlade,a+crossBlade,b-side*.46f,rgb(0x94b93a),MATTE,up);
            if(j%3!=0)m.tri(b-side*.27f,b+side*.27f,b+up*.29f,flower,MATTE,up);
            m.foliage(first,a.y,true);
        }
    }
}
