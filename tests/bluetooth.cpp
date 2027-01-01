// src/bluetooth.h against a pretended Bluetooth library, chip and phone.
#include <ihu/ihu.h>
#include "../src/bluetooth.h"
#include "../src/hotspot.h"
#include "../src/places.h"
#include "../src/traces.h"
#include "../src/turns.h"
#include <algorithm>
using Bytes=std::vector<unsigned char>;
static unsigned clock_=1000; DWORD GetTickCount() { return clock_; } static void phone(); static void (*each)(); void Sleep(DWORD ms) { clock_+=ms; phone(); if(each) each(); } static DWORD lastError; DWORD GetLastError() { return lastError ? lastError : 126; } void SetLastError(DWORD e) { lastError=e; } BOOL CloseHandle(HANDLE) { return 1; }
static std::string said; void ihu_log(const wchar_t *f,...) { wchar_t b[400]; std::wstring s(f); for(size_t i=0;(i=s.find(L"%s",i))!=s.npos;i+=3) s.replace(i,2,L"%ls"); va_list v; va_start(v,f); vswprintf(b,400,s.c_str(),v); va_end(v); for(wchar_t *p=b;*p;p++) said+=(char)*p; said+='\n'; }
static bool there=true; HANDLE LoadLibraryW(const wchar_t *n) { return std::wstring(n)==L"btapi4.dll" && !there ? 0 : (HANDLE)1; }
// The chip: a register is chosen and then read or written
static unsigned char reg; static Bytes asked; static BOOL ctl(HANDLE,DWORD,void *p,DWORD,void*,DWORD,DWORD*,void*) { reg=*(unsigned char*)p; return 1; }
HANDLE CreateFileW(const wchar_t *n,DWORD,DWORD,void*,DWORD,DWORD,HANDLE) { assert(std::wstring(n)==L"IPD1:"); return (HANDLE)5; }
BOOL ReadFile(HANDLE,void *to,DWORD n,DWORD *g,void*) { auto *b=(unsigned char*)to; memset(b,0,n); if(reg==0x30) { b[0]=3; b[1]=0x8c; } if(reg==0x31) memset(b,0x30,n); if(reg==0x11) b[1]=128; if(reg==0x12) memset(b,0x77,n); *g=n; return 1; }
BOOL WriteFile(HANDLE,const void *p,DWORD n,DWORD *g,void*) { if(reg==0x20) asked.assign((const unsigned char*)p+2,(const unsigned char*)p+n); *g=n; return 1; }
// The car's hotspot, as Telematics tells it, and the radio's addresses
static int wifi=2,refuses,mute; static std::vector<int> extra; static unsigned toldOn; static std::vector<Bytes> post; static unsigned process[64]={0,0x3c}; static bool made; static wchar_t queueName[40];
static void *i_get() { return made ? process : 0; } static void i_make(void*) { made=true; } static void *q_new(void *p) { return p; } static int q_open(void*,const wchar_t *n,unsigned size,unsigned count) { wcscpy(queueName,n); assert(size==0x2000 && count==1); return 1; }
static void put32(Bytes &b,size_t at,unsigned v) { for(int i=0;i<4;i++) b[at+i]=(unsigned char)(v>>8*i); }
static int i_ask(const void *to,int c,unsigned,unsigned,unsigned kind,unsigned n,const unsigned char *d) { assert(to==(void*)0x77); if(mute) return 0; if(kind==2) { assert(c==0x400 && n==4 && *d==2); ++toldOn; if(!refuses) wifi=2; return 0; }
    Bytes b(34+(c==0x40b ? 0x70 : 4)); put32(b,0,0x100a); put32(b,14,c); put32(b,26,0x20); put32(b,30,(unsigned)b.size()-34); if(c==0x400) put32(b,34,wifi); else if(c!=0x40b) { assert(!kind && !n && !d); extra.push_back(c); put32(b,34,6); if(c==0x30a) put32(b,26,0xe0); } else { put32(b,34,1); strcpy((char*)&b[38],"My Car"); strcpy((char*)&b[34+0x25],"secret-key"); put32(b,34+0x68,1); } post.push_back(b); return 0; }
static int q_get(void*,unsigned char *to,unsigned cap,unsigned *got,unsigned ms) { if(post.empty()) { clock_+=ms; return 3; } assert(post[0].size()<=cap); memcpy(to,post[0].data(),post[0].size()); *got=post[0].size(); post.erase(post.begin()); return 0; }
HANDLE CreateThread(void*,DWORD,DWORD(*f)(void*),void *a,DWORD,DWORD*) { f(a); return (HANDLE)3; }
int wsprintfW(wchar_t *o,const wchar_t *f,...) { va_list v; va_start(v,f); int n=vswprintf(o,40,f,v); va_end(v); return n; }
static unsigned pageMemory[2][400]; static bool pageThere; static HANDLE c_make(HANDLE,void*,DWORD,DWORD,DWORD,const wchar_t *n) { lastError=pageThere ? 183 : 0; return (HANDLE)(std::wstring(n)==L"UI_FUNCDB_SHAREDINFO_MEMORY" ? 11 : std::wstring(n)==L"UI_FUNCDB_QUEUE_FUNCTION_02" ? 12 : 0); } static void *c_map(HANDLE h,DWORD,DWORD,DWORD,DWORD) { return pageMemory[(size_t)h-11]; }
static unsigned n_cards(void *to,unsigned*) { auto *b=(unsigned char*)to; memset(b,0,4*0x300); const char *a[][2]={{"127.0.0.1","0.0.0.0"},{"198.18.32.17","198.18.32.1"},{"10.0.0.5","0.0.0.0"},{"172.20.10.4","172.20.10.1"}}; for(int i=0;i<4;i++) { unsigned char *c=b+i*0x300,*next=i<3 ? c+0x300 : 0; memcpy(c,&next,sizeof next); strcpy((char*)c+0x1b0,a[i][0]); strcpy((char*)c+0x1d8,a[i][1]); } return 0; }
static unsigned n_links(void *to,unsigned*,int) { const unsigned t[]={3, 2,0,0x84cb,0,0, 4,0,0x84cb,1,1, 5,0,0x1111,1,1}; memcpy(to,t,sizeof t); return 0; }
static unsigned n_routes(void *to,unsigned *size,int) { assert(*size>=4+3*56); unsigned t[1+3*14]={3}; const unsigned r[3][4]={{0,0,0x012012c6,3},{0x0037a8c0,0x00ffffff,0x0137a8c0,4},{0x0000007f,0x000000ff,0x0100007f,1}}; for(int i=0;i<3;i++) { unsigned *o=t+1+14*i; o[0]=r[i][0]; o[1]=r[i][1]; o[3]=r[i][2]; o[4]=r[i][3]; o[9]=20; } memcpy(to,t,sizeof t); return 0; }
static unsigned n_ip(void *to) { auto *s=(unsigned*)to; for(unsigned i=0;i<23;i++) s[i]=100+i; return 0; } static unsigned n_tcp(void *to) { auto *s=(unsigned*)to; for(unsigned i=0;i<15;i++) s[i]=200+i; return 0; }
// The library
static int (*cb)(const unsigned char*); static int started,users,services,records,fails; static bool line; static unsigned credits,chan; static Bytes heard;
static void event(int kind,unsigned which,const Bytes &d={}) { unsigned char e[0x20]={}; e[0]=(unsigned char)kind; unsigned o=blue::Ours+which; memcpy(e+8,&o,4); unsigned short n=(unsigned short)d.size(); memcpy(e+0x10,&n,2); const unsigned char *p=d.data(); memcpy(e+0x14,&p,sizeof p); cb(e); }
static int f_start() { if(fails) { --fails; return 1; } ++started; return 0; } static int f_clean() { assert(!users && !services); --started; return 0; }
static int f_user(int (*f)(const unsigned char*),unsigned *u) { cb=f; ++users; *u=0x51; return 0; } static int f_unuser(unsigned u) { assert(u==0x51 && !services); --users; return 0; }
static int f_chan(unsigned u,unsigned most,unsigned z,unsigned ours,unsigned *s,unsigned *c,unsigned sec,unsigned cr) { assert(u==0x51 && most==0x7db && !z && sec==0x12 && cr==7 && !*s); *s=9+ours-blue::Ours; *c=0x1c+ours-blue::Ours; ++services; return 0; }
static int f_end(unsigned u,unsigned s) { assert(u==0x51 && (s==9 || s==10)); --services; return 0; }
static int f_rec(unsigned k,unsigned z,unsigned s,const unsigned char *n,const wchar_t *name,const wchar_t*,const wchar_t*,unsigned,unsigned *r) { assert(k==0x12 && !z && *name && (s==9 ? n[15]==0xff && n[4]==0xde : n[0]==0xec)); ++records; *r=1; return 0; }
static int f_acc(unsigned c) { chan=c; line=true; return 2; } static int f_rej(unsigned) { return 0; } static int f_close(unsigned c) { assert(c==chan); line=false; return 0; }
static unsigned largest=2000,room=1u<<30,turn_; static int f_send(unsigned c,const unsigned char *p,unsigned n,unsigned) { assert(c==chan && line && n && n<=0x7db); static unsigned used; if(turn_!=clock_) { turn_=clock_; used=0; } if(n>largest || used+n>room) return 18; used+=n; heard.insert(heard.end(),p,p+n); return 2; }
static int f_cred(unsigned,unsigned n) { credits+=n; return 0; } static int f_by(unsigned) { return 1; }
void *GetProcAddressW(HANDLE,const wchar_t *n) { const std::pair<std::wstring,void*> f[]={{L"DeviceIoControl",(void*)ctl},{L"??0NProcMsgReceiver@@QAA@XZ",(void*)q_new},{L"?Create@NProcMsgReceiver@@QAAHPB_WKG@Z",(void*)q_open},{L"?ReceiveMsg@NProcMsgReceiver@@QAA?AW4NPROC_MSG_RESULT@@PAEKPAKK@Z",(void*)q_get},
    {L"?GetInstance@IPI_ExternalInterface@@KAPAV1@XZ",(void*)i_get},{L"??_FIPI_ExternalInterface@@QAAXXZ",(void*)i_make},{L"?RequestTelematicsCommand@IPI_Unknown@@SA?AW4IPI_RESULT@@ABVNString@@HKKKKPAE@Z",(void*)i_ask},{L"?IPI_APLNAME_TELEMATICS@@3VNString@@B",(void*)0x77},
    {L"CreateFileMappingW",(void*)c_make},{L"MapViewOfFile",(void*)c_map},{L"GetAdaptersInfo",(void*)n_cards},{L"GetTcpTable",(void*)n_links},{L"GetIpForwardTable",(void*)n_routes},{L"GetIpStatistics",(void*)n_ip},{L"GetTcpStatistics",(void*)n_tcp},{L"BT_Startup",(void*)f_start},{L"BT_Cleanup",(void*)f_clean},{L"BTRF_RegisterUser",(void*)f_user},{L"BTRF_DeregisterUser",(void*)f_unuser},{L"BTRF_RegisterServerChannelEx",(void*)f_chan},{L"BTRF_DeregisterService",(void*)f_end},{L"BTRF_AddServiceRecord",(void*)f_rec},{L"BTRF_AcceptChannel",(void*)f_acc},{L"BTRF_RejectChannel",(void*)f_rej},{L"BTRF_CloseChannel",(void*)f_close},{L"BTRF_SendData",(void*)f_send},{L"BTRF_AdvanceCredit",(void*)f_cred},{L"BTRF_CreditFlowEnabled",(void*)f_by}}; for(auto &x:f) if(x.first==n) return x.second; assert(!"a name"); return 0; }
// The phone, written from the packets of LIVI
static unsigned char mine,theirs; static int story,refuse; static unsigned stage,visits; static Bytes texts; static bool marked,synced; static std::vector<unsigned> got; static unsigned receipts,starts; static Bytes wifiText,startText,channels;
static unsigned char sum(const unsigned char *p,size_t n) { unsigned char s=0; while(n--) s=(unsigned char)(s-*p++); return s; }
static Bytes pack(unsigned control,unsigned session,const Bytes &d) { const size_t n=d.size() ? d.size()+10 : 9; Bytes b={0xff,0x5a,(unsigned char)(n>>8),(unsigned char)n,(unsigned char)control,mine,theirs,(unsigned char)session}; b.push_back(sum(b.data(),8)); if(d.size()) { b.insert(b.end(),d.begin(),d.end()); b.push_back(sum(d.data(),d.size())); } return b; }
static void give(const Bytes &b,size_t piece=7) { for(size_t i=0;i<b.size();i+=piece) event(5,0,Bytes(b.begin()+i,b.begin()+std::min(b.size(),i+piece))); }
static void say(unsigned id,const Bytes &d={}) { Bytes b={0x40,0x40,(unsigned char)((6+d.size())>>8),(unsigned char)(6+d.size()),(unsigned char)(id>>8),(unsigned char)id}; b.insert(b.end(),d.begin(),d.end()); ++mine; give(pack(0x40,10,b),200); }
static bool has(const Bytes &b,unsigned id) { for(size_t i=6;i+4<=b.size();) { const unsigned n=b[i]<<8|b[i+1]; assert(n>=4 && i+n<=b.size()); if((unsigned)(b[i+2]<<8|b[i+3])==id) return true; i+=n; } return false; }
// For the turns: the proof is asked for only after the identification is accepted, as an iPhone did in a car
static Bytes identity; static bool deafened,picky;
static void answer(const Bytes &b) {
    const unsigned id=b[4]<<8|b[5]; got.push_back(id);
    if(blue::turns) {
        if(id==0x1d01) { identity=b; if(refuse) { say(0x1d03,{0,6,0,6,0x52,0}); return; } say(0x1d02); say(0xaa00); }
        if(id==0xaa01) { Bytes q={0,24,0,0}; q.resize(24,7); say(0xaa02,q); }
        if(id==0xaa03) say(0xaa05);
        return;
    }
    if(id==0x1d01) { assert(has(b,17) && has(b,0) && has(b,13)); if(refuse) { assert(has(b,24)==(std::count(got.begin(),got.end(),0x1d01u)==1)); --refuse; say(0x1d03,{0,4,0,24}); return; } say(0x1d02); say(0xaa00); }
    if(id==0xaa01) { assert(b.size()==6+4+908 && b[10]==0x30); Bytes q={0,24,0,0}; for(int i=0;i<20;i++) q.push_back((unsigned char)(i+1)); say(0xaa02,q); }
    if(id==0xaa03) { assert(b.size()==6+4+128 && b[10]==0x77 && asked.size()==20 && asked[19]==20); say(0xaa05); if(story!=3) { say(0x5702); say(0x4e0d,{0,5,0,0,1}); } }
    if(id==0x5703) { wifiText=b; channels.push_back(b.back()); if(story!=6 && channels.size()==1) say(0x4300,{0,9,0,1,0,5,0,0,1}); }
    if(id==0x4301) { startText=b; ++starts; }
}
static void phone() {
    if(!started || story==2) return;
    if(!line) { if(stage) { stage=0; } if(visits<2 && clock_%1000<60) { ++visits; stage=1; mine=40; theirs=0; marked=synced=false; heard.clear(); texts.clear(); event(1,0); event(2,0); } return; }
    if(story==4 && visits==1 && marked) { line=false; event(4,0); stage=0; return; }       // it goes away in the middle and comes again
    if(deafened) return;
    const unsigned char M[]={0xff,0x55,2,0,0xee,0x10};
    while(heard.size()) {
        if(heard.size()<9 && !(heard.size()>=6 && heard[1]==0x55)) break;
        if(!marked) { assert(heard.size()>=6 && !memcmp(heard.data(),M,6)); heard.erase(heard.begin(),heard.begin()+6); marked=true; give(Bytes(M,M+6),2); continue; }
        if(heard.size()>=6 && !memcmp(heard.data(),M,6)) { heard.erase(heard.begin(),heard.begin()+6); continue; }
        assert(heard.size()>=9 && heard[0]==0xff && heard[1]==0x5a && !sum(heard.data(),9)); const size_t n=heard[2]<<8|heard[3]; if(heard.size()<n) break; assert((n==9 || !sum(&heard[9],n-9)));
        Bytes p(heard.begin(),heard.begin()+n); heard.erase(heard.begin(),heard.begin()+n);
        if(p[4]==0x80 && picky && p[10]==32) { give(pack(0x10,0,{})); continue; }
        if(p[4]==0x80) { theirs=p[5]; if(!synced) { synced=true; give(pack(0xc0,0,{1,4,8,0,5,220,0,100,5,2,10,0,2})); say(0x1d00); } continue; }
        if(n==9) { ++receipts; continue; }
        assert(p[4]==0x40 && p[7]==10 && (unsigned char)(theirs+1)==p[5]); theirs=p[5]; texts.insert(texts.end(),p.begin()+9,p.end()-1); give(pack(0x40,0,{}));
        while(texts.size()>=6) { const size_t k=texts[2]<<8|texts[3]; if(texts.size()<k) break; Bytes t(texts.begin(),texts.begin()+k); texts.erase(texts.begin(),texts.begin()+k); answer(t); }
    }
}
static unsigned after=1,noWay=0,moved=0; static bool have=true; static unsigned go(int s,int r=0,int f=0) {
    using namespace blue; story=s; refuse=r; fails=f; visits=0; stage=0; line=false; best=code=0; starts=0; channels.clear(); memset(&net,0,sizeof net); net.port=52100; strcpy(net.id,"id-1"); strcpy(net.mac,"02:03"); net.ip=places::ours; places::look(); net.ips=noWay ? 0 : places::way; net.all=places::all; in=out=lost=0; up=open_=false; got.clear(); records=0; asked.clear();
    const unsigned began=clock_; unsigned told=0; run([&]{ return s==5 && clock_-began>2000; },[&]{ ++told; if(noWay && clock_-began>noWay) net.ips=places::way; if(moved && clock_-began>moved) net.all=77; },[&]{ if(have && !net.name[0]) { strcpy(net.name,"My Car"); strcpy(net.key,"secret-key"); } return have && clock_-began>9000; },[&]{ static unsigned at; if(starts<after) { at=0; return 0; } if(!at) at=clock_; return clock_-at<5000 ? 2 : 1; }); assert(told && !started && !users && !services && !up); return clock_-began;
}
static std::string part(std::initializer_list<int> v) { std::string s; for(int i:v) s+=(char)i; return s; }
static bool holds(const Bytes &b,const std::string &s) { return std::string(b.begin(),b.end()).find(s)!=std::string::npos; }
// ---- the turns: what the phone said in a car, and what stands in the shared memory for it
static unsigned began_,plugAt,pullAt,endAt,doneAt; static void (*more)(unsigned); static Turn now_;
static unsigned count(unsigned id) { return (unsigned)std::count(got.begin(),got.end(),id); }
static std::string plain(const unsigned short *p) { std::string s; while(*p) s+=(char)*p++; return s; }
static void way(int state,int index=-1,int metres=-1,const char *text="",int unit=-1) {
    Bytes b={0,6,0,0,0,42, 0,5,0,1,(unsigned char)state}; if(index>=0) b.insert(b.end(),{0,8,0,13,0,(unsigned char)index,0,(unsigned char)(index+1)}); if(metres>=0) b.insert(b.end(),{0,8,0,10,0,0,(unsigned char)(metres>>8),(unsigned char)metres});
    const unsigned n=(unsigned)strlen(text); if(n) { b.insert(b.end(),{0,(unsigned char)(5+n),0,11}); b.insert(b.end(),text,text+n+1); } if(unit>=0) b.insert(b.end(),{0,5,0,12,(unsigned char)unit}); say(0x5201,b);
}
static void bend(int index,int type,int angle=1000) { say(0x5202,{0,6,0,0,0,42, 0,6,0,1,0,(unsigned char)index, 0,11,0,2,'S','e','c','r','e','t',0, 0,5,0,3,(unsigned char)type, 0,11,0,4,'S','t','r','e','e','t',0, 0,5,0,8,0, 0,6,0,11,(unsigned char)(angle>>8),(unsigned char)angle}); }
// The order and the pauses of the report of that drive: no route and loading in turns, eight maneuvers at once, and then a word about the way each half minute or minute
static void drive(unsigned t) {
    static unsigned step,of; if(of!=began_) { of=began_; step=0; }
    static const struct { unsigned at; int state,index,metres; const char *text; int unit; } said_[]={{700,0,-1,-1,"",-1},{900,3,-1,-1,"",-1},{1100,0,-1,-1,"",-1},{1300,3,-1,-1,"",-1},{1600,1,0,10,"30",4},{33600,1,1,480,"0.3",1},{93600,1,1,90,"300",4},{116600,4,2,0,"",-1},{153600,1,7,1500,"",-1},{180000,0,-1,-1,"",-1}};
    if(!line || deafened || step>9 || t<plugAt+said_[step].at) return;
    auto &s=said_[step++]; if(step==5) { const int types[]={11,2,2,2,2,2,1,1}; for(int i=0;i<8;i++) bend(i,types[i]); } way(s.state,s.index,s.metres,s.text,s.unit);
}
static void turnTest() {
    using namespace blue; static shared::Area room_; shared::area=&room_; memset(&room_,0,sizeof room_); room_.turns.want=1; room_.status.step=check::StepWait; room_.air.number[0]=2; room_.air.number[5]=9;
    story=1; visits=0; stage=0; line=false; best=code=0; in=out=lost=0; up=open_=off=false; got.clear(); records=0; said.clear(); identity.clear(); doneAt=0; began_=clock_;
    each=[] { auto &a=*shared::area; const unsigned t=clock_-began_; ++a.status.ms; a.status.now=plugAt && t>=plugAt && !(pullAt && t>=pullAt); if(t>=endAt && a.turns.want) { a.turns.want=0; doneAt=clock_; } assert(shared::getTurn(now_)); if(more) more(t); };
    turns::run(); each=0; blue::turns=false; assert(!started && !users && !services && !up && !room_.turns.at && !room_.turns.hold && !room_.turns.next.active && (!doneAt || clock_-doneAt<1000));
}
static bool told(const char *s) { const bool k=said.find(s)!=said.npos; if(!k) printf("missing: %s\n%s",s,said.c_str()); return k; }
static void turnTests() {
    // The drive. Nothing is shown before the cable and the route; then each turn stands until the next word about it, though that takes a minute; after the route it is gone in 3 s
    static std::vector<std::string> seen; seen.clear(); static unsigned states,goneAt; states=goneAt=0;
    plugAt=20000; pullAt=0; endAt=230000; more=[](unsigned t) {
        drive(t); auto &a=shared::area->turns; states|=1u<<a.state; if(t>5000 && t<229000) assert(a.hold);
        std::string s; if(now_.active) s=(now_.arrow ? std::to_string(now_.direction)+" " : "- ")+plain(now_.line); if(seen.empty() || seen.back()!=s) seen.push_back(s);
        if(t>plugAt+1700 && t<plugAt+180000) assert(now_.active); if(!now_.active && t>plugAt+180000 && !goneAt) goneAt=t; };
    turnTest();
    assert(seen==(std::vector<std::string>{"","0 30 ft Street","2 0.3 mi Street","2 300 ft Street","2 Street","6 1.5 km Street",""}) || (([]{ for(auto &s:seen) puts(s.c_str()); })(),0));
    assert(goneAt>plugAt+180000 && goneAt<plugAt+183200 && states==(1u<<shared::Waiting|1u<<shared::Linked|1u<<shared::Coming));
    // Only what the turns need is said, one service only, and the goodbye once. Asked before the proof, after it, at the cable, and now and then
    assert(records==1 && has(identity,17) && has(identity,30) && !has(identity,24) && holds(identity,part({0,8,0,6,0x52,0,0x52,3})) && holds(identity,part({0,8,0,7,0x52,1,0x52,2})) && !holds(identity,part({0x57,3})));
    assert(got[0]==0x1d01 && got[1]==0x5200 && got[2]==0xaa01 && got[3]==0xaa03 && got[4]==0x5200 && count(0x5200)>8 && count(0x5200)<30 && count(0x5203)==1 && got.back()==0x5203 && blue::net.number[5]==9);
    for(const char *s:{"maneuver 0: type 11","maneuver 7: type 1","route: state 1, maneuver 0, 10 m to it, written by the phone 1"}) assert(told(s));
    for(const char *s:{"Secret","Street"}) assert(said.find(s)==said.npos);
    // The cable is pulled: gone at once
    pullAt=60000; more=[](unsigned t) { drive(t); if(t>30000 && t<59000) assert(now_.active); if(t>60100) assert(!now_.active); }; turnTest(); pullAt=0;
    // The phone is deaf while a turn stands: gone within 14 s, and after half a minute the line is made anew, and it comes again
    static unsigned deadAt; for(unsigned at:{30000u,70000u}) { deadAt=at; more=[](unsigned t) { drive(t); deafened=visits==1 && t>deadAt; if(t>deadAt+14300 && t<deadAt+28000) assert(!now_.active && shared::area->turns.state==shared::Stalled); }; turnTest(); deafened=false; assert(told("closed by us") && count(0x1d01)==2); }
    // Its line goes: gone at once. The car's Bluetooth keeps it for a moment, in case it comes again
    more=[](unsigned t) { drive(t); if(t>50000 && line) { story=2; line=false; event(4,0); } if(t>50200) assert(!now_.active); if(t>50200 && t<68000) assert(shared::area->turns.hold); if(t>71000) assert(!shared::area->turns.hold && shared::area->turns.state==shared::Waiting); }; turnTest();
    // The car's Bluetooth lets go, for a call: our service goes with a goodbye, and is there again when the car has it back
    more=[](unsigned t) { drive(t); shared::area->turns.off=t>50000 && t<90000; if(t>51000 && t<90000) assert(!services && !now_.active && !shared::area->turns.hold && shared::area->turns.state==shared::Off); }; turnTest(); assert(count(0x5203)==2 && count(0x1d01)==2);
    // The receiver ends, or is killed
    more=[](unsigned t) { drive(t); if(t>40000) shared::area->status.step=check::StepDone; }; turnTest(); assert(!doneAt && clock_-began_<41000 && count(0x5203)==1);
    more=[](unsigned t) { drive(t); if(t>40000) shared::area->status.ms=7; }; turnTest(); assert(!doneAt && clock_-began_<57000);
    // It refuses us; it does not like how patient we are
    endAt=40000; refuse=1; more=[](unsigned) { if(shared::area->turns.state==shared::Refused) deadAt=1; }; deadAt=0; turnTest(); refuse=0; assert(!count(0x5200) && count(0x1d01)==visits && deadAt==1);
    more=0; picky=true; turnTest(); picky=false; assert(blue::link.plain && count(0x5200));
    // No Bluetooth
    there=false; more=[](unsigned t) { if(t>3000) assert(shared::area->turns.state==shared::NoService || !shared::area->turns.at); }; turnTest(); there=true;
    // What is cut short, too long or nonsense does no harm
    endAt=60000; more=[](unsigned t) { static unsigned n; if(!line || !blue::link.trusted || t<10000) return; ++n;
        static const Bytes bad[]={{},{0},{0,5,0},{0,9,0,1,1},{0,3,0,1},{0xff,0xff,0,13},{0,4,0,1,0,4,0,10,0,5,0,13,1,0,4,0,1},{0,9,0,1,1,2,3,4,5},Bytes(1200,0xff),Bytes(1200,0)}; static const unsigned ids[]={0x5201,0x5202,0x1d02,0xaa05,0x4300,0x5702,0x9999};
        const unsigned k=n%170; if(k<70) say(ids[k%7],bad[k/7]); else if(k<140) { ++mine; give(pack(0x40,10,Bytes(1200,(unsigned char)k)),1300); } else if(k==140) { Bytes b=pack(0x40,10,Bytes(20,1)); b[2]=0xff; give(b); } }; turnTest(); more=0;
    // ---- the numbers of the signs: {type, angle, side} gives {arrow, symbol, direction, route, plot} and the words
    { using namespace guidance; const struct { int type,angle,side,arrow,symbol,direction,route,plot; const char *label; } all[]={{1,1000,0,1,1,6,12,1,""},{2,1000,0,1,1,2,4,1,""},{11,1000,0,1,1,0,0,1,""},{4,1000,1,1,2,0,0,1,""},{30,90,0,1,16,2,3,12,"Roundabout, exit 3"},{30,-90,0,1,16,6,9,12,"Roundabout, exit 3"},{30,180,0,1,16,4,6,12,"Roundabout, exit 3"},{46,1000,0,0,0,0,0,0,"Roundabout, exit 19"},{7,1000,0,0,0,0,0,0,"Roundabout"},{99,1000,0,0,0,0,0,0,""},{12,1000,0,1,64,0,0,1,""}};
      for(auto &x:all) { Turn t; memset(&t,0,sizeof t); char label[40]={}; Maneuver m; memset(&m,0,sizeof m); m.type=x.type; m.angle=x.angle; m.side=x.side; sign(t,m,label,sizeof label); const bool k=t.arrow==x.arrow && t.symbol==x.symbol && t.direction==x.direction && t.route==x.route && t.plot==x.plot && !strcmp(label,x.label); if(!k) printf("type %d: %d %d %d %d %d %s\n",x.type,t.arrow,t.symbol,t.direction,t.route,t.plot,label); assert(k); }
      const std::pair<long,const char*> far[]={{0,""},{1,""},{12,"10 m"},{48,"50 m"},{304,"300 m"},{994,"990 m"},{999,"1.0 km"},{1500,"1.5 km"},{12400,"12 km"}}; for(auto &x:far) { char s[32]; metric(s,x.first); if(strcmp(s,x.second)) printf("%ld: %s\n",x.first,s); assert(!strcmp(s,x.second)); }
      unsigned short w[8]; wide(w,8,"a\xc3\xa9\xe2\x82\xac\xff\xf0\x9f\x98\x80\xc3"); assert(w[0]=='a' && w[1]==0xe9 && w[2]==0x20ac && w[3]=='?' && w[4]=='?'); }
}
int main() {
    using namespace blue;
    turnTests(); got.clear(); said.clear();
    unsigned t=go(1);
    assert(best==Started && records==2 && credits && receipts && !lost && got==(std::vector<unsigned>{0x1d01,0xaa01,0xaa03,0x5703,0x4301}));
    assert(t>90000 && t<130000);                         // it was there, left, and may come again for a while
    assert(wifiText.size()==6+4+7+4+11+5+5 && holds(wifiText,part({0,11,0,1})+"My Car") && holds(wifiText,part({0,15,0,2})+"secret-key") && holds(wifiText,part({0,5,0,3,2,0,5,0,4,6})));
    // The group with the hotspot and all addresses, the one without a way out second, the inner one is not told; then the door, the numbers and the version
    assert(places::count==3 && !strcmp(places::ours[0],"172.20.10.4") && !strcmp(places::ours[1],"10.0.0.5") && !strcmp(places::ours[2],"198.18.32.17") && places::way==2);
    assert(holds(startText,part({0,5,0,4,2}))); assert(has(startText,1) && has(startText,2) && has(startText,5) && holds(startText,part({0,16,0,3})+"172.20.10.4") && holds(startText,part({0,13,0,3})+"10.0.0.5") && !holds(startText,"198.18") && holds(startText,part({0,8,0,2,0,0,0xcb,0x84})) && holds(startText,part({0,10,0,3})+"02:03") && holds(startText,part({0,9,0,4})+"id-1") && holds(startText,"950.7.1"));
    go(6); assert(best==Started && starts==1);            // it does not offer CarPlay: it is told all the same
    after=3; t=go(1); assert(starts==3 && channels==(Bytes{6}) && t>150000);
    after=99; noWay=60000; t=go(1); assert(starts==9 && channels[0]==6); noWay=1u<<30; t=go(1); assert(best==Told && !starts && t>=Limit); noWay=0;      // the way comes later, or never
    after=2; moved=20000; const unsigned still=go(1); moved=0; t=go(1); assert(starts==2 && still<t); after=1;     // another address: told at once, not at the next try after=99; t=go(1); assert(best==Started && starts==9 && t>=Limit); after=1;
    have=false; t=go(1); assert(best==Wanted && t>=Limit && channels.empty()); have=true;      // no hotspot
    for(unsigned l:{667u,255u,127u,30u}) for(unsigned r:{1u<<30,150u,31u}) { largest=l; room=r; go(1); assert(best==Started && starts==1 && holds(startText,"950.7.1")); } largest=2000; room=1u<<30;     // small frames, a line that is full
    go(1,1); assert(best==Started && got[1]==0x1d01 && said.find("refuses way 0, fields 1000000")!=said.npos);     // the second way
    go(1,2); assert(best==Answers);
    t=go(2); assert(best==Waiting && t>=Limit && t<Limit+1000);          // nobody comes
    t=go(3); assert(best==Trusted && t>45000 && t<60000);                // it does not want CarPlay
    go(4); assert(best==Started && visits==2 && records>=2);
    t=go(5); assert(t<4000 && best>=Waiting);                            // stopped
    go(1,0,2); assert(best==Started);                                    // busy at first
    go(1,0,99); assert(best==Starting && code==1); there=false; go(1); assert(best==Starting && code==126);
    unsigned half,open; places::knocks(52100,half,open); assert(half==1 && !open);
    // ---- the readings of the network: kinds and last numbers only
    traces::tell(L"before"); traces::visitors(52100); traces::visitors(52100);
    for(const char *s:{"before: route to any .0/0 by inside the car .1, card 3","before: route to hotspot .0/24 by hotspot .1, card 4","3 routes, 2 shown","came 102, for others 104, sent on 105, thrown away 107, taken 108, no route 112","from here 204, to here 205, failed 206, open 208"}) assert(said.find(s)!=said.npos);
    assert(said.find("at our door: another .0, state 4")!=said.npos && said.find("at our door")==said.rfind("at our door"));
    // ---- the hotspot: on already, off, one that does not go on, one that says nothing
    lastError=0; auto fresh=[](int w,int r) { using namespace hotspot; known=0; mode=-1; onSince=began=refused=nameAt=modeAt=switchAt=switches=devices=0; memset(name,0,sizeof name); wifi=w; refuses=r; toldOn=0; post.clear(); };
    auto wait=[](unsigned ms) { const unsigned from=clock_; while(clock_-from<ms) hotspot::step(); };
    fresh(2,0); wait(1000); assert(hotspot::ready() && !toldOn && !strcmp(hotspot::name,"My Car") && !strcmp(hotspot::key,"secret-key") && hotspot::devices==1 && !wcscmp(queueName,L"ipi_server_3C"));
    // Then the values for the report: read once each, after all that is needed
    wait(8000); assert((extra==std::vector<int>{0x402,0x30a,0x30f}) && hotspot::ready()); wait(20000); assert(extra.size()==3);
    fresh(0,0); wait(1500); assert(toldOn==1 && !hotspot::ready()); wait(8000); assert(hotspot::ready() && toldOn==1 && hotspot::state()==1);
    fresh(1,1); wait(40000); assert(toldOn==2 && !hotspot::ready() && hotspot::state()==3); wifi=2; wait(8000); assert(hotspot::ready());      // by hand, later
    fresh(2,0); mute=1; wait(25000); assert(!hotspot::ready() && hotspot::state()==2);
    // The car's own page: program 2 is WLAN
    { unsigned *l=pageMemory[0]+1; l[0x80/4]=3; auto *w=(WORD*)l+(0x88+256)/2; const char *n="WLAN"; for(int i=0;i<5;i++) w[i]=(WORD)n[i];
      unsigned *q=pageMemory[1]; q[0]=0x400; q+=5; *q++=9; auto put=[&](const char *s) { *q++=(unsigned)strlen(s); auto *c=(WORD*)q; for(size_t i=0;i<strlen(s);i++) c[i]=(WORD)s[i]; q+=(strlen(s)+1)/2; }; put("Other"); put("other-key1"); *q++=0; *q++=1; *q=1; }
    pageThere=true; wait(5000); assert(hotspot::ready() && !strcmp(hotspot::name,"Other") && !strcmp(hotspot::key,"other-key1"));
    for(const char *s:{"My Car","secret","Other","other-key","172.20","198.18"}) assert(said.find(s)==said.npos);      // none of it in the report
    puts(said.substr(0,5000).c_str()); puts("OK");
}
