#pragma once

#include <unistd.h>
#include <cmath>
#include <string>
#include <vector>
#include <cfloat>
#include <cstring>
#include <atomic>
#include "il2cpp.h"

extern int screenWidth, screenHeight;
extern std::atomic<pid_t> g_pid;
extern std::atomic<uintptr_t> g_base;


enum EBitArrayBooleanMode {

    AND_TURE = 0,
    OR_TRUE = 1,
};

bool IsVisible(uintptr_t instance) {
    //protected BitArrayBoolean FAGCPHGJGPI; // 0xA38
    auto BitArrayBoolean = mem.read<uintptr_t>(instance + 0xA38);

    //protected uint m_Value; // 0x10
    uint m_Value = mem.read<uint>(BitArrayBoolean + 0x10);

    //protected BitArrayBoolean.EBitArrayBooleanMode m_Mode; // 0x18
    auto m_Mode = mem.read<EBitArrayBooleanMode>(BitArrayBoolean + 0x18);

    if (m_Mode == OR_TRUE) {
        if (m_Value != 0)
            return true;
        else
            return false;
    } else {
        if (m_Value == -1)
            return true;
        else
            return false;
    }
    return false;
}

bool isTeammate(uintptr_t instance) {

    //protected AvatarManager FOGJNGDMJKJ; // 0x710
    auto AvatarManager = mem.read<uintptr_t>(instance + 0x710);
    if (!AvatarManager) return false;

    //internal IUmaAvatar EEAGBKBMBLD; // 0x128
    auto IUmaAvatar = mem.read<uintptr_t>(AvatarManager + 0x128);
    if (!IUmaAvatar) return false;

    //class UMAAvatarBase | public UMAData umaData; // 0x28
    auto UMAData = mem.read<uintptr_t>(IUmaAvatar + 0x28);
    if (!UMAData) return false;

    //public bool isTeammate; // 0x81
    bool isTeammate = mem.read<bool>(UMAData + 0x81);
    if (isTeammate) return true;

    return false;
}

enum EPHYSXPOSE {
    EPHYSXPOSE_STANDING = 0,
    EPHYSXPOSE_CROUCHING = 1,
    EPHYSXPOSE_DASHING = 2,
    EPHYSXPOSE_CREEPING = 3,
    EPHYSXPOSE_SWIMDASH = 4,
    EPHYSXPOSE_SKYDIVING = 5,
    EPHYSXPOSE_CROSSOVER = 6,
    EPHYSXPOSE_CLIMBOVER = 7,
    EPHYSXPOSE_KNOCKDOWN = 8,
    EPHYSXPOSE_SWIMSURFING = 9,
    EPHYSXPOSE_HIGHFALLING = 10,
    EPHYSXPOSE_LOWFALLING = 11,
    EPHYSXPOSE_JETFLYRUSH = 12,
    EPHYSXPOSE_SECONDFALLING = 13,
    EPHYSXPOSE_SITTING = 14,
    EPHYSXPOSE_CATAPULTFALLING = 15,
    EPHYSXPOSE_CATAPULTSTANDING = 16,
    EPHYSXPOSE_GLIDING = 17,
    EPHYSXPOSE_GLIDEFALLING = 18,
    EPHYSXPOSE_FOUNTAINFALLING = 19,
    EPHYSXPOSE_HUMANTIREFALLING = 20,
    EPHYSXPOSE_PARTYDANCE = 21,
    EPHYSXPOSE_FLIGHTROAMRUSH = 22,
    EPHYSXPOSE_CANNONSTANDING = 23,
    EPHYSXPOSE_PLATFORM_FALLING = 24,
    EPHYSXPOSE_JUMPPADFALLING = 25,
    EPHYSXPOSE_STROPFALLING = 26,
    EPHYSXPOSE_SLIDE_OFF_FALLING = 27,
    EPHYSXPOSE_DASH_FALLING = 28,
    EPHYSXPOSE_FAST_FALLING = 29,
    EPHYSXPOSE_SNOWSLIDE_GRAB = 30,
    EPHYSXPOSE_PARACHUT_FALLING = 31,
    EPHYSXPOSE_COUNT = 32,
};

bool get_IsDieing(uintptr_t instance) {
    //protected Player.KHDMPGBLNCM IBHJOIGFAEH; // 0x19E0
    auto Player_PhysXData = mem.read<uintptr_t>(instance + 0x19E0);
    if (Player_PhysXData) {
        //private Player.GHGCGGOLKIP <NPEONONOGEO>k__BackingField; // 0x20
        auto CurrPhysXStateClass = mem.read<uintptr_t>(Player_PhysXData + 0x20);
        if (CurrPhysXStateClass) {
            //protected FBCAHNCLMDC BDHNFGPDEBH; // 0x10
            auto EPlayerPhysXPose = mem.read<EPHYSXPOSE>(CurrPhysXStateClass + 0x10);
            if (EPlayerPhysXPose == EPHYSXPOSE_KNOCKDOWN)
                return true;
        }
    }
    return false;
}

float Distance(Vector3 a, Vector3 b) {
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float dz = a.z - b.z;
    return sqrtf(dx * dx + dy * dy + dz * dz);
}

#include <vector>

std::string ReadUnicodeString(uintptr_t address, int length) {
    if (length <= 0 || length > 256)
        return "";

    int size = length * 2;

    std::vector<char16_t> buffer(length);

    if (!mem.readBuf(address, buffer.data(), size))
        return "";

    std::string result;
    result.reserve(length);

    for (int i = 0; i < length; i++) {
        char16_t ch = buffer[i];

        if (ch == u'\0')
            break;

        if (ch <= 0x7F) {
            result.push_back((char) ch);
        } else if (ch <= 0x7FF) {
            result.push_back(0xC0 | (ch >> 6));
            result.push_back(0x80 | (ch & 0x3F));
        } else {
            result.push_back(0xE0 | (ch >> 12));
            result.push_back(0x80 | ((ch >> 6) & 0x3F));
            result.push_back(0x80 | (ch & 0x3F));
        }
    }

    return result;
}

std::string ReadIl2CppString(uintptr_t stringObj) {
    if (!stringObj)
        return "";

    int length = 0;

    if (!mem.read(stringObj + 0x10, length))
        return "";

    if (length <= 0 || length > 256)
        return "";

    return ReadUnicodeString(stringObj + 0x14, length);
}

int get_CurHP(uintptr_t instance) {
    int Hp = 0;
    //protected IPRIDataPool m_PRIDataPool; // 0x70
    auto IPRIDataPool = mem.read<uintptr_t>(instance + 0x70);
    if (IPRIDataPool) {
        //protected ReplicationData[] m_Datas; // 0x10
        auto ReplicationData = mem.read<uintptr_t>(IPRIDataPool + 0x10);
        if (ReplicationData) {
            uintptr_t items = ReplicationData + 0x20;
            auto element = mem.read<uintptr_t>(items + 0 * sizeof(uintptr_t));
            Hp = mem.read<int>(element + 0x18);
        }
    }
    return Hp;
}

int get_MaxHP(uintptr_t instance) {
    int MaxHp = 0;
    //protected IPRIDataPool m_PRIDataPool; // 0x70
    auto IPRIDataPool = mem.read<uintptr_t>(instance + 0x70);
    if (IPRIDataPool) {
        //protected ReplicationData[] m_Datas; // 0x10
        auto ReplicationData = mem.read<uintptr_t>(IPRIDataPool + 0x10);
        if (ReplicationData) {
            uintptr_t items = ReplicationData + 0x20;
            auto element = mem.read<uintptr_t>(items + 1 * sizeof(uintptr_t));
            MaxHp = mem.read<int>(element + 0x18);
        }
    }
    return MaxHp;
}

enum WeaponNum {
    //Player
    HoldHand = 1,

    //Throw
    Grenade = 601,
    IceWall = 1204,

    //Cận Chiến
    Pan = 16,
    Knife = 17,
    BaseballBat = 27,
    KatanaSword = 34,
    Sickle = 51,

};

int GetWeaponId(uintptr_t instance) {
    //protected NPCNMJAGIKI COLEAPKGFLK; // 0x6E0
    auto InventoryManager = mem.read<uintptr_t>(instance + 0x6E0);
    if (InventoryManager) {
        //private AAHMJHHPECM LFEPIIENLAF; // 0xA0
        auto Item = mem.read<uintptr_t>(InventoryManager + 0xA0);
        if (Item) {
            //public LGCOKIBHIJL DPNIEEPJIBP; // 0x28
            auto ItemData = mem.read<uintptr_t>(Item + 0x28);
            if (ItemData) {
                //public uint AGOAJIHKFNJ; // 0x40
                int iID = mem.read<int>(ItemData + 0x40);
                return iID;
            }
        }
    }
    return 0;
}

uintptr_t GetWeaponOnHand(uintptr_t instance) {
    //protected NPCNMJAGIKI COLEAPKGFLK; // 0x6E0
    auto InventoryManager = mem.read<uintptr_t>(instance + 0x6E0);
    if (InventoryManager) {
        //private bool GGPGMNMBEIL; // 0x148
        bool m_IsWeaponCombined = mem.read<bool>(InventoryManager + 0x148);
        if (m_IsWeaponCombined) {
            //private HMNOKCEINKD AIOLLDLNKFG; // 0xA8
            auto CombinedWeapon = mem.read<uintptr_t>(InventoryManager + 0xA8);
            return CombinedWeapon;
        } else {
            //private HMNOKCEINKD AIOLLDLNKFG; // 0xA8
            auto Item = mem.read<uintptr_t>(InventoryManager + 0xA0);
            return Item;
        }
    }
    return 0;
}

bool IsFiring(uintptr_t instance) {
    uintptr_t Weapon = GetWeaponOnHand(instance);
    if (Weapon) {
        //protected BIEJHPCGHAJ FOBPFEDOBJL; // 0x98
        auto WeaponStateMachine = mem.read<uintptr_t>(Weapon + 0x98);
        if (WeaponStateMachine) {
            //protected BMAJGLCJBFM DHDBGKDIHHO; // 0x18
            auto WeaponState = mem.read<uintptr_t>(WeaponStateMachine + 0x18);
            if (WeaponState) {
                //private BMELIBDDBNL <NCCPBBMFGLP>k__BackingField; // 0x10
                auto EWeaponState = mem.read<uintptr_t>(WeaponState + 0x10);
                if (EWeaponState) {
                    EWeaponState -= 3;
                    if (WeaponStateMachine && EWeaponState <= 14)
                        return (32671 >> EWeaponState) & 1;
                    else
                        return false;
                }
            }
        }
    }
    return false;
}

bool get_IsSighting(uintptr_t instance) {
    bool IsSighting = false;
    //protected IPRIDataPool m_PRIDataPool; // 0x70
    auto IPRIDataPool = mem.read<uintptr_t>(instance + 0x70);
    if (IPRIDataPool) {
        //protected ReplicationData[] m_Datas; // 0x10
        auto ReplicationData = mem.read<uintptr_t>(IPRIDataPool + 0x10);
        if (ReplicationData) {
            uintptr_t items = ReplicationData + 0x20;
            auto element = mem.read<uintptr_t>(items + 12 * sizeof(uintptr_t));
            IsSighting = mem.read<bool>(element + 0x18);
        }
    }
    return IsSighting;
}

uintptr_t get_transform(uintptr_t transform) {
    // private Transform <transform>k__BackingField; // 0x10
    auto transformValue = mem.read<uintptr_t>(transform + 0x10);
    return transformValue;
}

Vector3 get_position(uint64_t transform) {
    Vector3 worldPos{0.f, 0.f, 0.f};

    // UnityEngine.Object::m_CachedPtr
    auto cachedPtr = mem.read<uint64_t>(transform + 0x10);
    if (!cachedPtr) return worldPos;

    // LDR             X0, [X20,#0x38]
    auto transformData = mem.read<uint64_t>(cachedPtr + 0x38);
    if (!transformData) return worldPos;

    // LDR             W11, [X20,#0x40]
    auto transformIndex = mem.read<uint32_t>(cachedPtr + 0x40);

    // LDP             X9, X8, [X0,#0x18]
    auto matricesBase = mem.read<uint64_t>(transformData + 0x18);

    // LDP             X9, X8, [X0,#0x18] (X8 = indices / parentIndices)
    auto indicesBase = mem.read<uint64_t>(transformData + 0x20);
    if (!matricesBase || !indicesBase) return worldPos;

    worldPos = mem.read<Vector3>(matricesBase + transformIndex * 0x30);

    // LDR             W11, [X8,X11,LSL#2]
    int parentIndex = mem.read<int>(indicesBase + transformIndex * 4);

    int depth = 0;
    const int maxDepth = 64;

    while (parentIndex >= 0 && depth++ < maxDepth) {

        // MOV             W10, #0x30    sizeof(TMatrix) = 0x30
        auto parentMatrix = mem.read<TMatrix>(matricesBase + parentIndex * 0x30);

        float qx = parentMatrix.rotation.x;
        float qy = parentMatrix.rotation.y;
        float qz = parentMatrix.rotation.z;
        float qw = parentMatrix.rotation.w;

        float sx = worldPos.x * parentMatrix.scale.x;
        float sy = worldPos.y * parentMatrix.scale.y;
        float sz = worldPos.z * parentMatrix.scale.z;

        worldPos.x = parentMatrix.position.x + sx +
                     (sx * ((qy * qy * -2.f) + (qz * qz * -2.f))) +
                     (sy * ((qw * qz * -2.f) + (qy * qx * 2.f))) +
                     (sz * ((qz * qx * 2.f) + (qw * qy * 2.f)));

        worldPos.y = parentMatrix.position.y + sy +
                     (sx * ((qx * qy * 2.f) + (qw * qz * 2.f))) +
                     (sy * ((qz * qz * -2.f) + (qx * qx * -2.f))) +
                     (sz * ((qw * qx * -2.f) + (qz * qy * 2.f)));

        worldPos.z = parentMatrix.position.z + sz +
                     (sx * ((qw * qy * -2.f) + (qx * qz * 2.f))) +
                     (sy * ((qy * qz * 2.f) + (qw * qx * 2.f))) +
                     (sz * ((qx * qx * -2.f) + (qy * qy * -2.f)));

        // LDR             W11, [X8,X11,LSL#2]
        parentIndex = mem.read<int>(indicesBase + parentIndex * 4);
    }

    return worldPos;
}

Vector2 WorldToScreen(Matrix4x4 viewMatrix, Vector3 pos) {
    Vector2 screenPos = {-1, -1};

    float clipx = pos.x * viewMatrix.M11 + pos.y * viewMatrix.M21 + pos.z * viewMatrix.M31 +
                  viewMatrix.M41;
    float clipy = pos.x * viewMatrix.M12 + pos.y * viewMatrix.M22 + pos.z * viewMatrix.M32 +
                  viewMatrix.M42;
    float clipW = pos.x * viewMatrix.M14 + pos.y * viewMatrix.M24 + pos.z * viewMatrix.M34 +
                  viewMatrix.M44;

    if (clipW > 0.001f) {
        float halfWidth = (float) screenWidth / 2.0f;
        float halfHeight = (float) screenHeight / 2.0f;
        screenPos.x = halfWidth + (clipx * halfWidth) / clipW;
        screenPos.y = halfHeight - (clipy * halfHeight) / clipW;
    }
    return screenPos;
}

#pragma pack(push, 1)
struct ESPPlayer {
    uint8_t FixEsp;
    uint8_t IsDieing;
    Vector3 HeadPos;
    Vector3 RootPos;
    int MaxHp;
    int Hp;
    float distance;
    char name[32];

    Vector3 pos_BloodEffect;
    Vector3 pos_Flight;
    Vector3 pos_LeftAnkle;
    Vector3 pos_RightAnkle;
    Vector3 pos_LeftToe;
    Vector3 pos_RightToe;
    Vector3 pos_LeftArm;
    Vector3 pos_RightArm;
    Vector3 pos_RightHand;
    Vector3 pos_LeftHand;
    Vector3 pos_RightForeArm;
    Vector3 pos_LeftForeArm;
};
#pragma pack(pop)

struct ControlPacket {
    bool EnableEsp;
    bool EspTarget;
    bool EspDistance;
    bool EspName;
    bool EspHealth;
    bool EspSkeleton;
    bool AimBotLite;
    int WhenAim;
    int AimFov;
    bool AimHoldHand, AimGrenade, AimIceWall, AimPan, AimKnife, AimBaseballBat, AimKatanaSword, AimSickle;
    int TargetIn;
    bool AimLegit;
    bool AimSilent;
    int HeadshotRate;
    float AIM_SMOOTH;
    bool AimMagnet;
};

#include "Client/Socket.h"

inline uintptr_t ShareLocalPlayer;
inline uintptr_t ShareEnemy;
inline Matrix4x4 ViewMatrix;
inline Vector3 MainCameraTransformPos;
#include "AimSilent.h"
#include "AimBot.h"
#include "AimMagnet.h"

inline void Data() {

    if (!socket_connect()) return;

    while (true) {
        usleep(8333);

        recv_control();

        if (!g_ctrl.EnableEsp) continue;

        ESPPacket packet{};
        packet.count = 0;

        auto GameFacade_TypeInfo = mem.read<uintptr_t>(g_base.load() + 0xA984D48);
        if (!GameFacade_TypeInfo) {
            socket_send(&packet, sizeof(packet));
            continue;
        }

        auto GameFacade_Fields = mem.read<uintptr_t>(GameFacade_TypeInfo + 0xB8);
        if (!GameFacade_Fields) {
            socket_send(&packet, sizeof(packet));
            ShareLocalPlayer = 0;
            ShareEnemy = 0;
            continue;
        }

        // public static MatchGame CurrentMatchGame; // 0x8
        auto MatchGame = mem.read<uintptr_t>(GameFacade_Fields + 0x8);
        if (!MatchGame) {
            socket_send(&packet, sizeof(packet));
            ShareLocalPlayer = 0;
            ShareEnemy = 0;
            continue;
        }

        //protected NFJPHMKKEBF m_Match; // 0x90
        auto Match = mem.read<uintptr_t>(MatchGame + 0x90);
        if (!Match) {
            socket_send(&packet, sizeof(packet));
            ShareLocalPlayer = 0;
            ShareEnemy = 0;
            continue;
        }

        //protected Player FJPEHEGICBO; // 0xD8
        auto m_LocalPlayer = mem.read<uintptr_t>(Match + 0xD8);
        if (!m_LocalPlayer) {
            socket_send(&packet, sizeof(packet));
            ShareLocalPlayer = 0;
            ShareEnemy = 0;
            continue;
        }

        ShareLocalPlayer = m_LocalPlayer;

        //protected FollowCamera CHDOHNOEBML; // 0x638
        auto FollowCamera = mem.read<uintptr_t>(m_LocalPlayer + 0x638);
        if (!FollowCamera) continue;

        //class CameraControllerBase || protected Camera FCKFGJMEECI; // 0x30
        auto Camera = mem.read<uintptr_t>(FollowCamera + 0x30);
        if (!Camera) continue;

        //private IntPtr m_CachedPtr; // 0x10
        auto CameraCached = mem.read<uintptr_t>(Camera + 0x10);
        if (!CameraCached) continue;

        //Offset for unity
        ViewMatrix = mem.read<Matrix4x4>(CameraCached + 0x100);
        packet.ViewMatrix = ViewMatrix;

        //=============== Get Local Root Pos ===============//
        //protected ITransformNode MPJBGDJJJMJ; // 0x670
        auto localPosNode = mem.read<uintptr_t>(m_LocalPlayer + 0x670);
        Vector3 localPos = get_position(get_transform(localPosNode));

        //=============== Get Main Camera Pos ===============//
        //public Transform MainCameraTransform; // 0x398
        auto MainCameraTransform = mem.read<uintptr_t>(m_LocalPlayer + 0x398);
        MainCameraTransformPos = get_position(MainCameraTransform);
        packet.MainCameraTransformPos = MainCameraTransformPos;

        auto m_ReplicationEntitis = mem.read<uintptr_t>(Match + 0x128);
        if (!m_ReplicationEntitis) continue;

        auto entries = mem.read<uintptr_t>(m_ReplicationEntitis + 0x18);
        if (!entries) return;

        auto count = mem.read<int32_t>(m_ReplicationEntitis + 0x20);

        if (count < 1) return;

        uintptr_t m_Items = 0x20;

        float minDistance = FLT_MAX;
        uintptr_t closestEnemy = 0;

        for (int i = 0; i < count; i++) {

            uintptr_t entryBase = entries + m_Items + (uintptr_t) i * 0x28;
            auto Enemy = mem.read<uintptr_t>(entryBase + m_Items);

            if (!Enemy) continue;

            if (!IsVisible(Enemy)) continue;

            //private bool FHMPKFMFEPM; // 0x7C
            bool m_IsDead = mem.read<bool>(Enemy + 0x7C);
            if (m_IsDead) continue;

            if (isTeammate(Enemy)) continue;

            bool IsDieing = get_IsDieing(Enemy);

            auto &p = packet.players[packet.count];

            //=============== Get Head Pos ===============//
            //protected ITransformNode OLCJOGDHJJJ; // 0x640
            auto HeadNode = mem.read<uintptr_t>(Enemy + 0x640);
            if (!HeadNode) continue;
            Vector3 HeadPos = get_position(get_transform(HeadNode));
            Vector2 HeadPosScreen = WorldToScreen(ViewMatrix, HeadPos);

            //protected ITransformNode MPJBGDJJJMJ; // 0x668
            auto m_RootNode = mem.read<uintptr_t>(Enemy + 0x668);
            if (!m_RootNode) continue;
            Vector3 RootPos = get_position(get_transform(m_RootNode));

            float centerX = (float) screenWidth * 0.5f;
            float centerY = (float) screenHeight * 0.5f;

            float dx = HeadPosScreen.x - centerX;
            float dy = HeadPosScreen.y - centerY;
            float distance2 = sqrtf(dx * dx + dy * dy);

            if (distance2 < (float) g_ctrl.AimFov && distance2 < minDistance) {
                minDistance = distance2;
                closestEnemy = Enemy;
            }

            if (packet.count < 64) {
                p.HeadPos = HeadPos;
                p.RootPos = RootPos;
                p.IsDieing = IsDieing;

                if (g_ctrl.EspSkeleton) {

                    //protected ITransformNode HCLMADAFLPD; // 0x650
                    auto m_BloodEffectNode = mem.read<uintptr_t>(Enemy + 0x650);

                    //protected ITransformNode CENAIGAFGAG; // 0x660
                    auto m_FlightNode = mem.read<uintptr_t>(Enemy + 0x660);

                    //protected ITransformNode BMGCHFGEDDA; // 0x678
                    auto m_LeftAnkleNode = mem.read<uintptr_t>(Enemy + 0x678);

                    //protected ITransformNode AGHJLIMNPJA; // 0x680
                    auto m_RightAnkleNode = mem.read<uintptr_t>(Enemy + 0x680);

                    //protected ITransformNode FDMBKCKMODA; // 0x688
                    auto m_LeftToeNode = mem.read<uintptr_t>(Enemy + 0x688);

                    //protected ITransformNode CKABHDJDMAP; // 0x690
                    auto m_RightToeNode = mem.read<uintptr_t>(Enemy + 0x690);

                    //protected ITransformNode LIBEIIIAGIK; // 0x6A8
                    auto m_LeftArmNode = mem.read<uintptr_t>(Enemy + 0x6A8);

                    //protected ITransformNode HDEPJIBNIIK; // 0x6B0
                    auto m_RightArmNode = mem.read<uintptr_t>(Enemy + 0x6B0);

                    //protected ITransformNode NJDDAPKPILB; // 0x6B8
                    auto m_RightHandNode = mem.read<uintptr_t>(Enemy + 0x6B8);

                    //protected ITransformNode JHIBMHEMJOL; // 0x6C0
                    auto m_LeftHandNode = mem.read<uintptr_t>(Enemy + 0x6C0);

                    //protected ITransformNode JBACCHNMGNJ; // 0x6C8
                    auto m_RightForeArmNode = mem.read<uintptr_t>(Enemy + 0x6C8);

                    //protected ITransformNode FGECMMJKFNC; // 0x6D0
                    auto m_LeftForeArmNode = mem.read<uintptr_t>(Enemy + 0x6D0);

                    Vector3 pos_BloodEffect = get_position(get_transform(m_BloodEffectNode));
                    Vector3 pos_Flight = get_position(get_transform(m_FlightNode));
                    Vector3 pos_LeftAnkle = get_position(get_transform(m_LeftAnkleNode));
                    Vector3 pos_RightAnkle = get_position(get_transform(m_RightAnkleNode));
                    Vector3 pos_LeftToe = get_position(get_transform(m_LeftToeNode));
                    Vector3 pos_RightToe = get_position(get_transform(m_RightToeNode));
                    Vector3 pos_LeftArm = get_position(get_transform(m_LeftArmNode));
                    Vector3 pos_RightArm = get_position(get_transform(m_RightArmNode));
                    Vector3 pos_RightHand = get_position(get_transform(m_RightHandNode));
                    Vector3 pos_LeftHand = get_position(get_transform(m_LeftHandNode));
                    Vector3 pos_RightForeArm = get_position(get_transform(m_RightForeArmNode));
                    Vector3 pos_LeftForeArm = get_position(get_transform(m_LeftForeArmNode));

                    p.pos_BloodEffect = pos_BloodEffect;
                    p.pos_Flight = pos_Flight;
                    p.pos_LeftAnkle = pos_LeftAnkle;
                    p.pos_RightAnkle = pos_RightAnkle;
                    p.pos_LeftToe = pos_LeftToe;
                    p.pos_RightToe = pos_RightToe;
                    p.pos_LeftArm = pos_LeftArm;
                    p.pos_RightArm = pos_RightArm;
                    p.pos_RightHand = pos_RightHand;
                    p.pos_LeftHand = pos_LeftHand;
                    p.pos_RightForeArm = pos_RightForeArm;
                    p.pos_LeftForeArm = pos_LeftForeArm;
                }

                if (g_ctrl.EspDistance) {
                    float distance = Distance(localPos, HeadPos);
                    p.distance = distance;
                }

                if (g_ctrl.EspName) {

                    std::string name;

                    //protected string OIAJCBLDHKP; // 0x438
                    auto m_NickName = mem.read<uintptr_t>(Enemy + 0x438);
                    if (!m_NickName) {
                        //public bool IsClientBot; // 0x448
                        bool IsClientBot = mem.read<bool>(Enemy + 0x448);

                        //private bool FHGIKLGCPJE; // 0x449
                        bool FHGIKLGCPJE = mem.read<bool>(Enemy + 0x449);

                        if (IsClientBot || FHGIKLGCPJE) {
                            memset(p.name, 0, sizeof(p.name));
                            strncpy(p.name, "BOT", sizeof(p.name) - 1);
                        } else {
                            memset(p.name, 0, sizeof(p.name));
                            strncpy(p.name, "NULL", sizeof(p.name) - 1);
                        }
                    } else {
                        name = ReadIl2CppString(m_NickName);
                        if (name.empty()) memset(p.name, 0, sizeof(p.name));
                        strncpy(p.name, "NULL", sizeof(p.name) - 1);
                        strncpy(p.name, name.c_str(), sizeof(p.name) - 1);
                    }
                }

                if (g_ctrl.EspHealth) {
                    p.Hp = get_CurHP(Enemy);
                    p.MaxHp = get_MaxHP(Enemy);
                }

                packet.count++;
            }
        }

        Vector3 AimPos;

        if (closestEnemy) {
            bool Active = true;

            int WeaponId = GetWeaponId(m_LocalPlayer);

            if (WeaponId == WeaponNum::HoldHand && g_ctrl.AimHoldHand)
                Active = false;
            else if (WeaponId == WeaponNum::Grenade && g_ctrl.AimGrenade)
                Active = false;
            else if (WeaponId == WeaponNum::IceWall && g_ctrl.AimIceWall)
                Active = false;
            else if (WeaponId == WeaponNum::Pan && g_ctrl.AimPan)
                Active = false;
            else if (WeaponId == WeaponNum::Knife && g_ctrl.AimKnife)
                Active = false;
            else if (WeaponId == WeaponNum::BaseballBat && g_ctrl.AimBaseballBat)
                Active = false;
            else if (WeaponId == WeaponNum::KatanaSword && g_ctrl.AimKatanaSword)
                Active = false;
            else if (WeaponId == WeaponNum::Sickle && g_ctrl.AimSickle)
                Active = false;

            if (Active) ShareEnemy = closestEnemy;


            if (g_ctrl.TargetIn == 1) {
                //protected ITransformNode OLCJOGDHJJJ; // 0x640
                auto HeadNode = mem.read<uintptr_t>(closestEnemy + 0x640);
                Vector3 HeadPos = get_position(get_transform(HeadNode));
                AimPos = HeadPos;
            } else if (g_ctrl.TargetIn == 2) {
                //protected ITransformNode HCLMADAFLPD; // 0x650
                auto m_BloodEffectNode = mem.read<uintptr_t>(closestEnemy + 0x650);
                Vector3 BloodEffectNodePos = get_position(get_transform(m_BloodEffectNode));
                BloodEffectNodePos.y -= 0.12f;
                AimPos = BloodEffectNodePos;
            } else if (g_ctrl.TargetIn == 3) {
                //protected ITransformNode HCLMADAFLPD; // 0x650
                auto m_BloodEffectNode = mem.read<uintptr_t>(closestEnemy + 0x650);
                Vector3 BloodEffectNodePos = get_position(get_transform(m_BloodEffectNode));
                BloodEffectNodePos.y -= 0.23f;
                AimPos = BloodEffectNodePos;
            }

            if (g_ctrl.AimBotLite && Active && AimPos.x != 0 && AimPos.y != 0 && AimPos.z != 0) {
                if (g_ctrl.WhenAim == 1) {
                    UpdateAimRotation(m_LocalPlayer, AimPos, MainCameraTransformPos);
                } else if (g_ctrl.WhenAim == 2 && IsFiring(m_LocalPlayer)) {
                    UpdateAimRotation(m_LocalPlayer, AimPos, MainCameraTransformPos);
                } else if (g_ctrl.WhenAim == 3 && get_IsSighting(m_LocalPlayer)) {
                    UpdateAimRotation(m_LocalPlayer, AimPos, MainCameraTransformPos);
                } else if (g_ctrl.WhenAim == 4) {
                    if (get_IsSighting(m_LocalPlayer) || IsFiring(m_LocalPlayer)) {
                        UpdateAimRotation(m_LocalPlayer, AimPos, MainCameraTransformPos);
                    }
                }
            }
        }
        if (g_ctrl.EspTarget)
            packet.Taget = AimPos;
        socket_send(&packet, sizeof(packet));
    }
}
