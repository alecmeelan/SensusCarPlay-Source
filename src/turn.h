#pragma once
// The next turn of the phone's route: guidance.h makes it of the phone's messages in SensusCarPlayBluetooth.exe, the receiver reads it in the shared
// memory, and under.h has the car draw its sign and writes the words. The numbers of a sign are the car's own. After the branch hud-live by kolsys,
// and through it SensusAndroidAutoPlus by aaayd, both GPL-3.0 (NOTICE.txt).
struct Turn {
    unsigned active,turn;                                 // turn: another number whenever the picture is another one; the words may change under the same one
    int arrow,symbol,direction,left,link,plot,route;      // arrow 0: no picture, only the words
    unsigned short label[32],far[32],road[64],line[128];  // the first three for the driver display, the last for the windshield. Letters of 16 bits, as in the radio
};
