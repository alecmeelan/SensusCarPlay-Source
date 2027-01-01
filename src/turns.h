#pragma once
// The iPhone's turns while its CarPlay runs on the cable. On the cable the radio's own program holds the phone's iAP2 line, so they come over one of our own, by
// Bluetooth: in a car 5201 and 5202 came there for three minutes with CarPlay on. SensusCarPlayBluetooth.exe runs for it beside the receiver, which starts it if it is chosen
// (Settings, Driver display), and ends with it. Each turn goes through the shared memory to under.h in the receiver, which has the car show it.
// The phone wants the car's Bluetooth to let go at the start of each session. That is held back only while this line is used, and not in a phone call (release.h).
#include "shared.h"
#include "bluetooth.h"
namespace turns {
enum : unsigned { Silent=15000, Again=20000 };            // ms without a sign of the receiver; ms a lost line may take to come again before the car's Bluetooth lets go
static void run() {
    auto &a=*shared::area; auto &t=a.turns; const auto &status=a.status;
    unsigned ms=status.ms,msAt=GetTickCount(),last=0,openAt=0;
    memcpy(blue::net.number,a.air.number,6);
    blue::turns=true;
    memset(&blue::guide,0,sizeof blue::guide);
    shared::putTurn(Turn{});
    auto over=[&] {
        if(status.ms!=ms) { ms=status.ms; msAt=GetTickCount(); }
        return !t.want || a.stop || status.step==check::StepDone || GetTickCount()-msAt>Silent;
    };
    blue::run(over,[&] {
        static Turn now;
        t.at=GetTickCount()|1;
        const bool on=status.now!=0,good=blue::fine();
        if(on!=blue::wired) { blue::wired=on; ihu_log(L"[turns] CarPlay on the cable: %u, the phone holds our line: %u",(unsigned)on,(unsigned)blue::open_); }
        blue::off=t.off!=0;
        guidance::fill(now,good && on);
        if(memcmp(&now,&a.turns.next,sizeof now)) shared::putTurn(now);
        if(blue::open_) openAt=t.at;
        t.hold=!blue::off && !blue::link.dead && openAt && t.at-openAt<Again;
        t.code=blue::code;
        t.state=blue::off ? shared::Off : blue::link.dead ? shared::Refused : blue::open_ && blue::stalled(blue::Silence) ? shared::Stalled : good ? (now.active ? shared::Coming : shared::Linked) :
            blue::best<blue::Waiting ? (blue::code ? shared::NoService : shared::Starting) : shared::Waiting;
        if(t.state!=last) { last=t.state; ihu_log(L"[turns] state %u (Turns in shared.h), %u",last,t.code); }
    },[]{ return false; },[]{ return 0; });
    ihu_log(L"[turns] the end: wanted %u, stop %u, the receiver at step %u, silent for %u ms",t.want,a.stop,status.step,GetTickCount()-msAt);
    shared::putTurn(Turn{});
    t.hold=0; t.state=blue::best<blue::Waiting ? shared::NoService : shared::NoTurns;
    __atomic_store_n(&t.at,0u,__ATOMIC_RELEASE);
}
}
