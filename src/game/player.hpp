#pragma once
#include "../Unity/Vector3.hpp"

struct PlayerData {
    Vector3 Head;
    Vector3 Toe;
    bool IsDown;
    float Distance;
    int Health;
    bool IsBot;
    char PlayerName[64];
    char WeaponName[32];
    
    // Default constructor
    PlayerData() : Head(Vector3::Zero()), Toe(Vector3::Zero()), IsDown(false), Distance(0), Health(0), IsBot(false) {
        PlayerName[0] = '\0';
        WeaponName[0] = '\0';
    }
};
