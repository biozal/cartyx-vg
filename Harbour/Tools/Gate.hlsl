// The masonry, roofing, iron and silk use one mineral texture at different scales.
float id=round(Finish.x), seed=Finish.y;
float2 p=Tile*256., size=Dimensions*256.;
float2 uv=p/138.+frac(seed*float2(17.74,39.22));
float3 rock=Texture2DSample(Stone,StoneSampler,uv).rgb;
float2 slope=rock.r-float2(Texture2DSample(Stone,StoneSampler,uv+float2(.009,0)).r,
                           Texture2DSample(Stone,StoneSampler,uv+float2(0,.009)).r);
float2 edge=min(p,size-p);
float lip=min(edge.x,edge.y);
float mar=smoothstep(.15,2.25,lip+1.8*(rock.r-.28));
float grit=rock.r-.3;
float3 col=lerp(rock,float3(.31,.31,.32),.30);
col*=lerp(float3(.42,.45,.51),float3(.87,.84,.83),seed);
col*=lerp(.46,1.,mar);
col+=.052*(1.-smoothstep(1.5,3.9,lip+grit*7.))*mar;
float foot=smoothstep(0.,82.,Pos.z+grit*55.);
float cornice=1.-.44*smoothstep(365.,411.,Pos.z)*(1.-step(406.,Pos.z));
col*=lerp(float3(.49,.52,.59),float3(1.,1.,1.),foot)*cornice;
Rough=clamp(.71-grit*.6,.47,.88);
Relief=normalize(float3(clamp(slope,-.25,.25)*1.23,1.));
Metal=0.;
Bounce=0.;
if(id==1.) {
    col=col*1.16+float3(.045,.032,.02)*mar;
} else if(id==2.) {
    col*=.16;
} else if(id==3.) {
    // Exposed copper beneath streaks of green patina and darker lapped edges.
    float verdigris=smoothstep(.04,.37,rock.r+seed*.09-.04);
    float course=frac((Pos.z+1.)/28.);
    float joint=smoothstep(.0,.07,course);
    col=lerp(float3(.106,.082,.063),float3(.055,.179,.159),verdigris);
    col*=max(.15,.45+seed*.35+grit*.91)*(.53+.47*joint)*lerp(.35,1.,mar);
    col+=.036*smoothstep(.943,1.,course);
    Rough=.33+.27*verdigris;
    Metal=.68-.47*verdigris;
    Relief=normalize(float3(slope*.47,1.));
    Bounce=col*float3(.096,.137,.134);
} else if(id==4. || id==5.) {
    float brass=1.-step(4.5,id);
    col=lerp(float3(.048,.052,.067),float3(.57,.262,.049),brass);
    col*=.84+grit*1.65+seed*.17;
    Rough=.38+grit;
    Metal=.74;
    Relief=normalize(float3(slope*.56,1.));
    Bounce=col*float3(.148,.134,.112);
} else if(id==6.) {
    col=float3(.95,.33,.046);
    Bounce=col*5.45*(1.+grit*.69);
    Rough=.27;
} else if(id==8.) {
    // One light behind each lancet, continuous across the seven strips
    // beneath the real mullions and arch stones.
    bool gallery=Pos.z>226.;
    float2 q=(Pos.yz-float2(956.,gallery?312.:166.))/(gallery?float2(38.,61.):float2(16.,28.));
    float2 d=q-float2(gallery?-.24:.28,-.26);
    float fire=.075+1.68*exp(-dot(d,d)*2.6);
    float reveal=(1.-.79*smoothstep(.47,.98,abs(q.x)))*(1.-.89*smoothstep(.09,.94,q.y));
    float shade=.22+.78*smoothstep(-.96,-.63,q.y);
    float lead=max(abs(sin((Pos.y+Pos.z)*.18)),abs(sin((Pos.y-Pos.z)*.18)));
    float transmission=1.-.69*smoothstep(.923,1.,lead);
    float intensity=fire*reveal*shade*transmission*(.91+grit*.26);
    float3 tint=lerp(float3(.97,.217,.027),float3(1.,.56,.164),saturate(intensity));
    col=float3(.011,.018,.036);
    Bounce=tint*intensity+float3(.009,.024,.048)*saturate(q.y);
    // Fanlight and rear inspection grilles in the passage.
    if(Pos.x>500.) Bounce=float3(.98,.385,.079)*(.48+.66*seed)*transmission;
    Rough=.21;
    Relief=normalize(float3(slope*.13,1.));
} else if(id==7.) {
    // A single long shaft of sunlight over the open sea, worked in gilt thread.
    float x=p.x-63., y=p.y;
    float2 q=float2(x,y-82.);
    float d=length(q);
    float2 v=abs(q);
    float major=min(v.x+.094*v.y,v.y+.094*v.x);
    float minor=min(abs(v.x-v.y)*.79+.139*d,min(abs(.92*v.x-.38*v.y),abs(.38*v.x-.92*v.y))+.435*d);
    float sun=max(1.-smoothstep(4.1,5.05,major),1.-smoothstep(3.68,4.73,minor));
    float ray=(1.-smoothstep(2.4,3.55,abs(x)+.008*(y-80.)))*step(82.,y)*step(y,184.);
    float sea=abs(y-195.-sin(x*.173)*4.6);
    float waves=(1.-smoothstep(2.25,3.15,min(sea,abs(y-214.-sin(x*.173)*4.6))))*step(abs(x),48.);
    float hem=min(63.-abs(x),298.-y-abs(x)*.794);
    float trim=max(1.-smoothstep(3.,4.,hem),1.-smoothstep(.6,1.45,abs(hem-8.)));
    float tassels=step(hem,5.)*(.62+.38*cos(x*1.63));
    float lozenges=step(54.,abs(x))*step(abs(x),60.)*step(abs(frac(y/13.)-.5)*5.+abs(abs(x)-57.),1.55);
    float gilt=max(max(sun,ray),max(waves,max(trim,lozenges)));
    col=lerp(float3(.007,.018,.093),float3(.91,.482,.073),gilt);
    col*=.94+grit*.58+.053*sin(p.x*2.5)+tassels*.36;
    Bounce=col*lerp(.08,.42,gilt);
    Rough=lerp(.77,.36,gilt);
    Metal=.36*gilt;
    Relief=normalize(float3(slope*.22,1.));
} else if(id==9.) {
    col*=.86;
    Rough=.27+.45*grit;
} else if(id==10.) {
    col*=float3(.6,.28,.14);
}
if(id<3. || id>=9.) {
    // Deep shade behind the portcullis, rain staining under the coping.
    float passage=smoothstep(155.,345.,Pos.x)*smoothstep(583.,640.,Pos.y)*(1.-smoothstep(790.,848.,Pos.y));
    float stain=smoothstep(324.,420.,Pos.z)*smoothstep(.46,.71,.54+.15*sin(Pos.y*.45)+grit);
    col*=1.-stain*.35;
    col*=lerp(1.,.51,passage);
    Bounce=col*float3(.051,.066,.115);
}
return col;
