#pragma once
#include <cstdint>
#include "Unity/Vector3.hpp"

#define maxplayerCount 100

enum Mode {
    InitMode = 1,
    HackMode = 2,
    StopMode = 98,
    EspMode = 99
};

enum class TransType : int {
    None = 0,
    Wukong = 1,
    Oreon = 2,
    Ball = 3,
    WukongSpecial = 4
};

// Daemon config messages (Request.Mode), never touch game memory.
enum CfgMode : int {
    CfgTeamCheck = 150,
    CfgMaxDistance = 151,
    CfgShowSkeletonDistance = 152,
    CfgSkeleton = 153
};

struct Request {
    int Mode;
    bool m_IsOn;
    int value;
    int ScreenWidth;
    int ScreenHeight;
};

// Screen-space points are filled with x/y and z = 1 when on-screen,
// z = 0 when behind the camera / unavailable.
struct PlayerData {
    Vector3 Head;
    Vector3 Toe;
    Vector3 Hips;
    Vector3 Spine;
    Vector3 Shoulder;
    Vector3 RightLeg;
    Vector3 LeftAnkle;
    Vector3 RightAnkle;
    Vector3 LeftHand;
    Vector3 RightHand;
    bool HasSkeleton;
    bool IsCaido;
    bool IsBot;
    bool IsTeam;
    float Distancia;
    int Health;
    int MaxHealth;
    int Team;
    char PlayerName[64];
    TransType SpecialAbilities;
    short WeaponId;
};

struct Response {
    bool Success;
    int PlayerCount;
    int EnemiesInFront;
    int EnemiesBehind;
    PlayerData Players[maxplayerCount];
};
