#pragma once

#include <random>
#include <unistd.h>
#include <cmath>
#include <cstdint>

inline float FastRandomFloat() {
    static uint32_t x = 123456789;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;

    float normalized = x / 4294967295.0f;
    return (normalized - 0.5f) * 2.0f * 0.033;
}

inline float RandomPercentage() {
    static uint32_t x = 987654321;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;

    return (x / 4294967295.0f) * 100.0f;
}

inline void StartAimSilent() {
    const float centerX = (float) screenWidth * 0.5f;
    const float centerY = (float) screenHeight * 0.5f;

    while (true) {
        uintptr_t ShareLocalPlayer2 = ShareLocalPlayer;
        uintptr_t ShareEnemy2 = ShareEnemy;
        if (!g_ctrl.AimSilent || !ShareLocalPlayer2 || !ShareEnemy2) {
            usleep(1000);
            continue;
        }

        usleep(2);

        bool IsPrepareAttack = mem.read<bool>(ShareLocalPlayer2 + 0x7D8);
        if (!IsPrepareAttack) continue;

        auto hitInfo = mem.read<uintptr_t>(ShareLocalPlayer2 + 0xD78);
        if (!hitInfo) continue;

        auto headNode = mem.read<uintptr_t>(ShareEnemy2 + 0x640);
        if (!headNode) continue;

        uintptr_t headTr = get_transform(headNode);
        if (!headTr) continue;

        Vector3 head = get_position(headTr);

        Vector2 screen = WorldToScreen(ViewMatrix, head);

        if (screen.x < 0 || screen.y<0 || screen.x>(float)
            screenWidth || screen.y > (float) screenHeight) continue;

        float dx = screen.x - centerX;
        float dy = screen.y - centerY;
        float dist2 = dx * dx + dy * dy;

        auto start = mem.read<Vector3>(hitInfo + 0x4c);

        if (start.x == 0 && start.y == 0 && start.z == 0) continue;

        Vector3 dir{};
        dir.x = (head.x - FastRandomFloat()) - start.x;
        dir.y = (head.y - FastRandomFloat()) - start.y;
        dir.z = (head.z - FastRandomFloat()) - start.z;

        float len = sqrtf(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
        if (len > 0.0001f) {
            dir.x /= len;
            dir.y /= len;
            dir.z /= len;
        }

        auto dir2 = mem.read<Vector3>(hitInfo + 0x40);

        if (dir2.x == 0 && dir2.y == 0 && dir2.z == 0) continue;

        float randomPercent = RandomPercentage();
        bool isHeadshot = (randomPercent <= (float) g_ctrl.HeadshotRate);

        if (isHeadshot) {
            mem.write(hitInfo + 0x40, dir);
            mem.write(hitInfo + 0x40, dir);
        }
    }
}