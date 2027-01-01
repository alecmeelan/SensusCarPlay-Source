#pragma once
// The phone's directions, iAP2 messages 5201 (the route) and 5202 (one maneuver), made into the car's numbers for a sign and the words beside it (turn.h).
// The store of maneuvers, the numbers and the metres are from the branch hud-live by kolsys, GPL-3.0; the names of the parameters after
// mib2q-carplay-rgi by LuKa; see NOTICE.txt. The names of roads are never in a report.
#include "turn.h"
namespace guidance {
using U=unsigned; using u8=unsigned char;
enum : U { Stored=16, Pause=3000, Search=15000 };         // maneuvers; ms the last turn stays when the phone stops leading, which may be for a moment only, and for so long it may look for another way
enum : int { NoAngle=1000 };
struct Maneuver { bool used; U index; int type,side,angle; char road[128]; };
// state, after mib2q-carplay-rgi: 0 no route, 1 a route, 2 arrived, 3 loading, 4 locating, 5 another way is looked for, 6 on the way to the route
static struct { int state,current; long metres; char far[32]; Maneuver man[Stored]; Turn last; U at,number; } nav;
static void reset() { const U n=nav.number; memset(&nav,0,sizeof nav); nav.state=nav.current=-1; nav.metres=-1; nav.number=n; }
static bool leads() { return nav.state==1 || nav.state==4 || nav.state==6; }
static void copy(char *to,U room,const u8 *p,U n) {
    U k=0;
    while(k<n && k+1<room && p[k]) { to[k]=(char)p[k]; ++k; }
    to[k]=0;
}
static void add(char *to,U room,const char *s) {
    U n=0; while(to[n]) ++n;
    if(!*s) return;
    if(n && n+1<room) to[n++]=' ';
    copy(to+n,room-n,(const u8*)s,~0u);
}
static Maneuver *stored(U index,bool create) {
    int empty=-1;
    for(U i=0;i<Stored;i++) { if(nav.man[i].used && nav.man[i].index==index) return &nav.man[i]; if(!nav.man[i].used && empty<0) empty=(int)i; }
    if(!create) return 0;
    Maneuver &m=nav.man[empty>=0 ? (U)empty : index%Stored];
    memset(&m,0,sizeof m); m.used=true; m.index=index; m.type=-1; m.angle=NoAngle;
    return &m;
}
// P: as Parts in bluetooth.h has the parameters of a message
template<class P> static int number(const P &p) { U v=0; if(!p.size || p.size>4) return -1; for(U i=0;i<p.size;i++) v=v<<8|p.at[i]; return (int)v; }
// The phone writes the distance itself as its screen shows it, in miles and feet where the driver has chosen those; only the unit comes as a number
template<class P> static void route(P p) {
    static const char *const units[]={"km","mi","m","yd","ft"};
    char text[24]={}; int unit=-1; long metres=-1;
    while(p.next()) {
        const int v=number(p);
        if(p.id==1) { if(v>=0) nav.state=v; }
        else if(p.id==10) metres=v;
        else if(p.id==11) copy(text,sizeof text,p.at,p.size);
        else if(p.id==12) unit=v;
        else if(p.id==13 && p.size>=2) nav.current=p.at[0]<<8|p.at[1];      // the list of those that are next, this one first
    }
    if(metres<0 && !text[0]) return;
    nav.metres=metres; nav.far[0]=0;
    if(metres && text[0] && unit>=0 && unit<5) { copy(nav.far,sizeof nav.far,(const u8*)text,~0u); add(nav.far,sizeof nav.far,units[unit]); }
}
// Which one it was, -1: not said
template<class P> static int maneuver(P p,int &type) {
    int index=-1,side=0,angle=NoAngle; char road[128]={}; type=-1;
    while(p.next()) {
        if(p.id==1) index=number(p);
        else if(p.id==3) type=number(p);
        else if(p.id==4) copy(road,sizeof road,p.at,p.size);
        else if(p.id==8) side=number(p);
        else if(p.id==11 && p.size==2) angle=(short)(p.at[0]<<8|p.at[1]);
    }
    if(index<0 || type<0) return index;
    Maneuver &m=*stored((U)index,true);
    m.type=type; m.side=side; m.angle=angle; memcpy(m.road,road,sizeof road);
    return index;
}
static void digits(char *to,U v) { char d[12]; U k=0,n=0; do d[k++]=(char)('0'+v%10); while(v/=10); while(to[n]) ++n; while(k) to[n++]=d[--k]; to[n]=0; }
static void metric(char *to,long m) {
    to[0]=0;
    if(m<=0) return;
    m=m<50 ? (m+2)/5*5 : (m+5)/10*10;
    if(!m) return;
    if(m<1000) { digits(to,(U)m); add(to,32,"m"); return; }
    digits(to,(U)(m<10000 ? (m+50)/1000 : (m+500)/1000));
    if(m<10000) { U n=0; while(to[n]) ++n; to[n]='.'; to[n+1]=(char)('0'+(m+50)/100%10); to[n+2]=0; }
    add(to,32,"km");
}
// The car's numbers for a maneuver (the types of mib2q-carplay-rgi). No arrow for what it does not say: a wrong one is worse than none
static void sign(Turn &t,const Maneuver &m,char *label,U room) {
    const bool left=m.side==1; int direction=-1;
    t.symbol=1; t.link=19; t.plot=1;
    const int k=m.type;
    if(k==0 || k==3 || k==5 || k==9 || k==11 || k==16 || k==17 || k==51) { direction=0; if(k==9) copy(label,room,(const u8*)"Merge",~0u); }
    else if(k==1 || k==20) direction=6;
    else if(k==2 || k==21) direction=2;
    else if(k==47) direction=5;
    else if(k==48) direction=3;
    else if(k==49) direction=7;
    else if(k==50) direction=1;
    else if(k==13 || k==22 || k==52) { t.symbol=4; t.plot=20; direction=7; }
    else if(k==8 || k==14 || k==23 || k==53) { t.symbol=4; t.plot=20; direction=1; }
    else if(k==4 || k==18 || k==26) { t.symbol=2; t.left=left; direction=0; }
    else if(k==10 || k==12 || k==24 || k==25 || k==27) { t.symbol=64; t.link=1; direction=0; }
    else if(k==15) { t.symbol=256; direction=0; }
    else if(k==6 || k==7 || k==19 || (k>=28 && k<=46)) {
        copy(label,room,(const u8*)(k>=28 ? "Roundabout, exit " : "Roundabout"),~0u);
        if(k>=28) digits(label,(U)k-27);
        if(m.angle>=-180 && m.angle<=180) {
            const int b=(m.angle+360)%360;                // clockwise from straight on; the car counts the exits of its ring in twelfths
            t.symbol=16; t.plot=12; t.left=left; t.arrow=1; t.direction=(2*b+45)/90%8; t.route=(b+15)/30%12;
            return;
        }
    }
    if(direction<0) { t.symbol=t.link=t.plot=0; return; }
    t.arrow=1; t.direction=direction; t.route=direction*2;
}
static void wide(unsigned short *to,U room,const char *s) {
    U n=0; const u8 *p=(const u8*)s;
    while(*p && n+1<room) {
        U c=*p++; const U more=c<0x80 ? 0 : (c&0xe0)==0xc0 ? 1 : (c&0xf0)==0xe0 ? 2 : (c&0xf8)==0xf0 ? 3 : 4;
        c=more>3 ? '?' : more ? c&(0x3fu>>more) : c;
        for(U i=0;i<more && more<4;i++) { if((*p&0xc0)!=0x80) { c='?'; break; } c=c<<6|(*p++&0x3f); }
        to[n++]=(unsigned short)(c>0xffff || c<0x20 ? '?' : c);
    }
}
// What the car is to show now. alive: the line to the phone is good
static void fill(Turn &t,bool alive) {
    const U now=GetTickCount();
    memset(&t,0,sizeof t);
    if(!alive) { nav.last.active=0; return; }
    if(leads()) {
        char label[40]={},far[32],line[256]={};
        const Maneuver *m=nav.current>=0 ? stored((U)nav.current,false) : 0;
        if(m) sign(t,*m,label,sizeof label);
        if(nav.far[0]) memcpy(far,nav.far,sizeof far); else metric(far,nav.metres);
        if(!t.arrow) add(line,sizeof line,label);
        add(line,sizeof line,far); if(m) add(line,sizeof line,m->road);
        wide(t.label,32,label); wide(t.far,32,far); wide(t.road,64,m ? m->road : ""); wide(t.line,128,line);
        t.active=t.arrow || line[0];
    }
    if(t.active) {
        if(!nav.number || memcmp(&t.arrow,&nav.last.arrow,7*sizeof t.arrow)) ++nav.number;
        t.turn=nav.number; nav.last=t; nav.at=now;
    } else if(nav.last.active && now-nav.at<Pause) t=nav.last;
    else if(nav.last.active && now-nav.at<Search && (nav.state==3 || nav.state==5)) { t.active=1; t.turn=nav.number; wide(t.label,32,"New route"); wide(t.line,128,"New route"); }
    else nav.last.active=0;
}
}
