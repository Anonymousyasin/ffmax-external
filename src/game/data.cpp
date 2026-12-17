#include "data.hpp"
#include "utils.hpp"
#include "math.hpp"
#include "../other/memory.hpp"
#include "../Unity/Quaternion.hpp"
#include "../ui/cfg.hpp"
#include <mutex>
#include <thread>
#include <chrono>
#include <atomic>
#include <cmath>

namespace data {

    std::vector<PlayerData> players;
    std::mutex players_mutex;

    // Shared globals for AimSilent thread
    std::atomic<uint64_t> ShareLocalPlayer{0};
    std::atomic<uint64_t> ShareEnemy{0};
    D3DMatrix SharedViewMatrix{};

    // ─── AimSilent (from AimSilent.h, adapted) ───────────────────────────────

    inline float FastRandomFloat() {
        static uint32_t x = 123456789;
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        float normalized = x / 4294967295.0f;
        return (normalized - 0.5f) * 2.0f * 0.033f;
    }

    inline float RandomPercentage() {
        static uint32_t x = 987654321;
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        return (x / 4294967295.0f) * 100.0f;
    }

    void StartAimSilent() {
        while (true) {
            uint64_t ShareLocalPlayer2 = ShareLocalPlayer.load();
            uint64_t ShareEnemy2 = ShareEnemy.load();

            if (!cfg::aim::silent || !ShareLocalPlayer2 || !ShareEnemy2) {
                usleep(1000);
                continue;
            }

            usleep(2);

            const float centerX = g_sw * 0.5f;
            const float centerY = g_sh * 0.5f;

            bool IsPrepareAttack = rpm<bool>(ShareLocalPlayer2 + 0x7D8);
            if (!IsPrepareAttack) continue;

            auto hitInfo = rpm<uint64_t>(ShareLocalPlayer2 + 0xD78);
            if (!hitInfo) continue;

            auto headNode = rpm<uint64_t>(ShareEnemy2 + 0x640);
            if (!headNode) continue;

            uint64_t headTr = GetPlayerHeadTF(ShareEnemy2);
            if (!headTr) continue;

            Vector3 head = GetNodePosition(headTr);

            Vector3 screen = WorldToScreenPoint(SharedViewMatrix, head);

            if (screen.X < 0 || screen.Y < 0 || screen.X > g_sw || screen.Y > g_sh) continue;

            float dx = screen.X - centerX;
            float dy = screen.Y - centerY;
            float dist2 = dx * dx + dy * dy;

            auto start = rpm<Vector3>(hitInfo + 0x4c);

            if (start.X == 0 && start.Y == 0 && start.Z == 0) continue;

            Vector3 dir;
            dir.X = (head.X - FastRandomFloat()) - start.X;
            dir.Y = (head.Y - FastRandomFloat()) - start.Y;
            dir.Z = (head.Z - FastRandomFloat()) - start.Z;

            float len = sqrtf(dir.X * dir.X + dir.Y * dir.Y + dir.Z * dir.Z);
            if (len > 0.0001f) {
                dir.X /= len;
                dir.Y /= len;
                dir.Z /= len;
            }

            auto dir2 = rpm<Vector3>(hitInfo + 0x40);

            if (dir2.X == 0 && dir2.Y == 0 && dir2.Z == 0) continue;

            float randomPercent = RandomPercentage();
            bool isHeadshot = (randomPercent <= (float)cfg::aim::headshot_rate);

            if (isHeadshot) {
                wpm<Vector3>(hitInfo + 0x40, dir);
            }
        }
    }

    // ─── Helper functions ─────────────────────────────────────────────────────

    bool isWithinFOV(Vector3 screenPos, float fovRadius) {
        float screenCenterX = g_sw / 2.0f;
        float screenCenterY = g_sh / 2.0f;
        float deltaX = screenPos.X - screenCenterX;
        float deltaY = screenPos.Y - screenCenterY;
        float distanceFromCenter = sqrt(deltaX * deltaX + deltaY * deltaY);
        return distanceFromCenter <= fovRadius;
    }

    Quaternion GetRotationToTheLocation(Vector3 Target, float Height, Vector3 MyEnemy) {
        return Quaternion::LookRotation((Target + Vector3(0, Height, 0)) - MyEnemy, Vector3(0, 1, 0));
    }

    // ─── Main update loop ─────────────────────────────────────────────────────

    void update() {
        if (!proc::pid || !proc::lib) return;

        // Start AimSilent thread only once
        static bool aimSilentStarted = false;
        if (!aimSilentStarted) {
            std::thread(StartAimSilent).detach();
            aimSilentStarted = true;
        }

        std::vector<PlayerData> tempPlayers;

        auto GameFacade_c = proc::lib + 0xA53E000;
        
        float bestDistance = 99999;
        bool hasValidTarget = false;
        Vector3 bestTargetPos = Vector3::Zero();
        uint64_t bestTargetObj = 0;

        if (GameFacade_c) {
            auto chain1 = rpm<uint64_t>(GameFacade_c + 0x31F8D0);
            if(!chain1) return;
            
            auto P2 = rpm<uint64_t>(chain1+0xB8);
            if(!P2) return;
            
            auto BaseGame = rpm<uint64_t>(P2);
            if (!BaseGame) return;
            
            auto m_Match = rpm<uint64_t>(BaseGame + 0x90);
            if (!m_Match) return;
            
            auto MatchIsRunning = rpm<int>(m_Match + 0xcc);
            
            if(MatchIsRunning != 4 && MatchIsRunning != 0 && MatchIsRunning == 1) {
                auto localPlayer = rpm<uint64_t>(m_Match + 0xd8);
                
                if (localPlayer != 0) {
                    ShareLocalPlayer.store(localPlayer);
                    auto FollowCamera = rpm<uint64_t>(localPlayer + 0x630);
                    
                    if (FollowCamera != 0) {
                        auto Camera = rpm<uint64_t>(FollowCamera + 0x30);
                        
                        if (Camera != 0) {
                            auto IntPtrCam = rpm<uint64_t>(Camera + 0x10);
                            
                            if (IntPtrCam != 0) {
                                uint64_t matrixOffset = string2Offset("0x100");
                                auto matrix = rpm<D3DMatrix>(IntPtrCam + matrixOffset);
                                SharedViewMatrix = matrix;
                                
                                uint64_t dictAddr = rpm<uint64_t>(BaseGame + 0xc0);
                                MonoDictionary dictionary(dictAddr);
                                
                                if (dictAddr) {
                                    int numValues = dictionary.getNumValues();
                                    auto LocalPosition = GetNodePosition(GetPlayerHeadTF(localPlayer));
                                    
                                    for (int x = 0; x < numValues+500; x++) {
                                        auto enemyList = rpm<uint64_t>(dictionary.getValues() + 0x8 * x);
                                        
                                        if (enemyList != 0) {
                                            auto isClientBot = rpm<bool>(enemyList + 0x448);
                                            
                                            auto AvatarManager = rpm<uint64_t>(enemyList + 0x710);
                                            if (AvatarManager != 0 && enemyList != localPlayer) {
                                                auto UmaAvatarSimple = rpm<uint64_t>(AvatarManager + 0x128);
                                                if (UmaAvatarSimple != 0) {
                                                    auto IsVisible = rpm<bool>(UmaAvatarSimple + 0x101);
                                                    if (IsVisible == 1) {
                                                        auto UmaData = rpm<uint64_t>(UmaAvatarSimple + 0x28);
                                                        if (UmaData != 0) {
                                                            auto HHCBNAPCKHF = rpm<uint64_t>(enemyList + 0x1fd8);
                                                            if (HHCBNAPCKHF != 0) {
                                                                bool isDieing = false;
                                                                auto maybeDead = rpm<uint64_t>(HHCBNAPCKHF + 0x20);
                                                                if (maybeDead && rpm<int>(maybeDead + 0x10) == 8) isDieing = true;
                                                                
                                                                if (rpm<bool>(UmaData + 0x81) != 0) continue;
                                                                if (rpm<bool>(enemyList + 0x7c) != 0) continue;
                                                                
                                                                int Health = 0;
                                                                auto GetCurHP = rpm<uint64_t>(enemyList + 0x70);
                                                                if (GetCurHP != 0) {
                                                                    auto GetCur = rpm<uint64_t>(GetCurHP + 0x10);
                                                                    if (GetCur != 0) {
                                                                        auto HP = rpm<uint64_t>(GetCur + 0x20);
                                                                        if (HP != 0) Health = (int)rpm<short>(HP + 0x18);
                                                                    }
                                                                }
                                                                
                                                                auto HedColider = rpm<uint64_t>(enemyList + 0x6d8);
                                                                if (cfg::aim::aimlock) wpm<uint64_t>(enemyList + 0x80, HedColider);
                                                                
                                                                auto weapon = rpm<uint64_t>(localPlayer + 0x368);
                                                                if (cfg::aim::aimlock && weapon != 0) {
                                                                    float newAimLock = 0.0f;
                                                                    wpm<float>(weapon + 0x7d8, newAimLock);
                                                                }
                                                                
                                                                auto EnemyPosition = GetNodePosition(GetPlayerHeadTF(enemyList));
                                                                auto EnemyPositionPe = GetNodePosition(GetPlayerPeTF(enemyList));
                                                                
                                                                if (LocalPosition == Vector3::Zero() || EnemyPosition == Vector3::Zero()) continue;
                                                                
                                                                float distanceToEnemy = Vector3::Distance(LocalPosition, EnemyPosition);
                                                                auto screenPos = WorldToScreenPoint(matrix, EnemyPosition);
                                                                float fovRadius = (cfg::aim::fov / 180.0f) * (g_sh / 2.0f);
                                                                
                                                                // Target selection for silent aim
                                                                if (cfg::aim::silent && isWithinFOV(screenPos, fovRadius) && distanceToEnemy <= cfg::aim::range) {
                                                                    if (distanceToEnemy < bestDistance) {
                                                                        bestDistance = distanceToEnemy;
                                                                        bestTargetPos = EnemyPosition;
                                                                        bestTargetObj = enemyList;
                                                                        hasValidTarget = true;
                                                                    }
                                                                }
                                                                
                                                                auto LocationHeadBox = WorldToScreenPoint(matrix, EnemyPosition);
                                                                auto LocationToeBox = WorldToScreenPoint(matrix, EnemyPositionPe);
                                                                
                                                                if (LocationHeadBox.X < 0 || LocationToeBox.X < 0) continue;
                                                                
                                                                PlayerData data;
                                                                data.Head = LocationHeadBox;
                                                                data.Toe = LocationToeBox;
                                                                data.IsDown = isDieing;
                                                                data.Distance = distanceToEnemy;
                                                                data.IsBot = isClientBot;
                                                                data.Health = Health;
                                                                
                                                                if (isClientBot) {
                                                                    strcpy(data.PlayerName, "Enemy");
                                                                } else {
                                                                    uint64_t NamePtr = rpm<uint64_t>(enemyList + 0x448); 
                                                                    if (NamePtr > 0x10000000) {
                                                                        getUTF8(data.PlayerName, NamePtr);
                                                                    }
                                                                    if (data.PlayerName[0] == '\0') strcpy(data.PlayerName, "Enemy");
                                                                }
                                                                
                                                                auto weaponPtr1 = rpm<uint64_t>(enemyList + 0x70);
                                                                if (weaponPtr1 != 0) {
                                                                    auto weaponPtr2 = rpm<uint64_t>(weaponPtr1 + 0x10);
                                                                    if (weaponPtr2 != 0) {
                                                                        auto weaponPtr3 = rpm<uint64_t>(weaponPtr2 + 0x40);
                                                                        if (weaponPtr3 != 0) {
                                                                            int weaponID = rpm<int>(weaponPtr3 + 0x18);
                                                                            const char* weaponName = GetWeaponName(weaponID);
                                                                            strncpy(data.WeaponName, weaponName, sizeof(data.WeaponName) - 1);
                                                                            data.WeaponName[sizeof(data.WeaponName) - 1] = '\0';
                                                                        }
                                                                    }
                                                                }
                                                                
                                                                // AIMBOT - Only work if player is firing
                                                                if (cfg::aim::aimbot) {
                                                                    auto mIsFiring = rpm<int>(localPlayer + 0x758);
                                                                    
                                                                    if (mIsFiring > 0) {
                                                                        Vector3 CameraPosition = GetNodePosition(GetPlayerHeadTF(localPlayer));
                                                                        
                                                                        // Calculate screen distance for FOV check
                                                                        float screenCenterX = g_sw / 2.0f;
                                                                        float screenCenterY = g_sh / 2.0f;
                                                                        float deltaX = LocationHeadBox.X - screenCenterX;
                                                                        float deltaY = LocationHeadBox.Y - screenCenterY;
                                                                        float screenDist = sqrt(deltaX * deltaX + deltaY * deltaY);
                                                                        float aimFovRadius = (cfg::aim::fov / 180.0f) * (g_sh / 2.0f);
                                                                        
                                                                        if (screenDist < aimFovRadius) {
                                                                            Quaternion desiredRot = GetRotationToTheLocation(EnemyPosition, 0.0f, CameraPosition);
                                                                            wpm<Quaternion>(localPlayer + 0x7d8, desiredRot);
                                                                        }
                                                                    }
                                                                }
                                                                
                                                                if (data.WeaponName[0] == '\0') {
                                                                    strcpy(data.WeaponName, "Unknown");
                                                                }
                                                                
                                                                tempPlayers.push_back(data);
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    
                                    // Update ShareEnemy for AimSilent thread
                                    if (cfg::aim::silent && hasValidTarget) {
                                        ShareEnemy.store(bestTargetObj);
                                    } else {
                                        ShareEnemy.store(0);
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }

        {
            std::lock_guard<std::mutex> lock(players_mutex);
            players = tempPlayers;
        }
    }
}
