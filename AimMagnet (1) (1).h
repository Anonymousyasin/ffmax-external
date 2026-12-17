#pragma once

#include <map>
#include <cmath>
#include <mutex>
#include <atomic>
#include <unistd.h>

inline std::map<uintptr_t, Vector3> BasePosMap;
inline std::mutex mapMutex;



float Dot(Vector3 a, Vector3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

inline void UpdateAimMagnet() {
    while (true) {
        usleep(50);
        if (!ShareLocalPlayer || !ShareEnemy || !g_ctrl.AimMagnet) continue;


        bool IsPrepareAttack = mem.read<bool>(ShareLocalPlayer + 0x7D8);

        Vector3 camPos = MainCameraTransformPos;
        camPos.y -= 0.85f;

        if (!IsPrepareAttack) {
            BasePosMap.erase(ShareEnemy);
            continue;
        }


        auto root = mem.read<uintptr_t>(ShareEnemy + 0x668);
        if (!root) {
            BasePosMap.erase(ShareEnemy);
            continue;
        }

        auto tr = get_transform(root);
        if (!tr) {
            BasePosMap.erase(ShareEnemy);
            continue;
        }

        Vector3 enemyPos = get_position(tr);

        std::lock_guard<std::mutex> lock(mapMutex);

        if (BasePosMap.find(ShareEnemy) == BasePosMap.end()) {
            BasePosMap[ShareEnemy] = enemyPos;
        }

        Vector3 basePos = BasePosMap[ShareEnemy];

        Vector3 forward = {
                ViewMatrix.M13,
                ViewMatrix.M23,
                ViewMatrix.M33
        };

        float len = sqrtf(
                forward.x * forward.x +
                forward.y * forward.y +
                forward.z * forward.z
        );

        if (len < 0.001f) continue;

        forward.x /= len;
        forward.y /= len;
        forward.z /= len;

        Vector3 toEnemy = {
                basePos.x - camPos.x,
                basePos.y - camPos.y,
                basePos.z - camPos.z
        };

        float projectedDist = Dot(toEnemy, forward);

        if (projectedDist < 0.0f) continue;

        Vector3 newPos = {
                camPos.x + forward.x * projectedDist,
                camPos.y + forward.y * projectedDist,
                camPos.z + forward.z * projectedDist
        };

        auto p3 = mem.read<uint64_t>(tr + 0x10);

        auto transformPtr = mem.read<uint64_t>(p3 + 0x38);
        mem.write(transformPtr + 0x90, newPos);
        mem.write(transformPtr + 0x90, newPos);
    }
}
