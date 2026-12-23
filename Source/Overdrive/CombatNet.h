#pragma once
#include "CoreMinimal.h"

namespace OD
{
// Fixed-size values only. Clients send view angles and buttons, never
// impact positions, ammo, health, targets, cooldowns or projectile state.
struct FCombatCommand
{
    int16 Yaw=0, Pitch=0;
    uint8 Slot=255, Buttons=0;
    // Independent press counters survive dropped input frames.
    uint8 Equip=0, Fire=0, Reload=0, Flares=0, Detonate=0;
    uint8 Reserved=0;
};

struct FCombatPose
{
    int16 Yaw=0, Pitch=0, Turret=0;
    uint16 Shots=0, Hits=0, Breaks=0, Spare=0;
    uint8 Slot=255, Loaded=0, Shield=0, Locked=255, Equip=0;
    uint8 Wait=0, Reload=0, Counter=0, Cover=0, Jam=0, Overload=0, Warning=0, Spin=0, Kick=0;
};

struct FCombatEffect
{
    float X=0,Y=0,Z=0;
    int16 A=0,B=0,C=0;
    uint16 Id=0;
    uint8 Kind=0, Driver=0, Slot=0, Value=0;
};

struct FCombatEffects
{
    uint32 Sequence=0, Count=0;
    FCombatEffect Items[39];
};
static_assert(sizeof(FCombatCommand)<=12 && sizeof(FCombatPose)<=28 && sizeof(FCombatEffects)<=960);
}
