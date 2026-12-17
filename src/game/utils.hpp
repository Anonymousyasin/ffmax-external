#pragma once
#include "../other/memory.hpp"
#include <string>
#include <sstream>

class MonoDictionary {
public:
    uint64_t address;

    MonoDictionary(uint64_t addr) : address(addr) {}

    uint64_t getValues() const {
        return rpm<uint64_t>(address + 0x18) + 0x20;
    }
    
    int getNumValues() const {
        return rpm<int>(address + 0x20);
    }
};

inline uint64_t string2Offset(const char *c) {
    std::string str(c);
    if (str.empty()) return 0;
    
    if (str.size() > 2 && str[0] == '0' && (str[1] == 'x' || str[1] == 'X')) {
        str = str.substr(2);
    }
    
    uint64_t result = 0;
    std::stringstream ss;
    ss << std::hex << str;
    ss >> result;
    
    return result;
}

// Simplified UTF8 helper for name reading, assuming basic ascii or simple unicode
inline void getUTF8(char* dst, uint64_t addr) {
    if (addr < 0x10000000) {
        dst[0] = '\0';
        return;
    }

    int stringLen = rpm<int>(addr + 0x10);
    if (stringLen <= 0 || stringLen > 64) {
        stringLen = 32; 
    }

    unsigned char raw[128]; 
    for (int i = 0; i < (stringLen * 2); i++) {
        raw[i] = rpm<unsigned char>(addr + 0x14 + i);
    }

    int j = 0;
    for (int i = 0; i < (stringLen * 2); i += 2) {
        unsigned short unicode = raw[i] | (raw[i + 1] << 8);
        if (unicode == 0) break;
        if (unicode < 0x80) {
            dst[j++] = (char)unicode;
        } else if (unicode < 0x800) {
            dst[j++] = (char)((unicode >> 6) | 0xC0);
            dst[j++] = (char)((unicode & 0x3F) | 0x80);
        } else if (unicode >= 0xD800 && unicode <= 0xDBFF) { 
            i += 2;
            unsigned short low = raw[i] | (raw[i + 1] << 8);
            unsigned int codepoint = 0x10000 + ((unicode - 0xD800) << 10) + (low - 0xDC00);
            dst[j++] = (char)((codepoint >> 18) | 0xF0);
            dst[j++] = (char)(((codepoint >> 12) & 0x3F) | 0x80);
            dst[j++] = (char)(((codepoint >> 6) & 0x3F) | 0x80);
            dst[j++] = (char)((codepoint & 0x3F) | 0x80);
        } else {
            dst[j++] = (char)((unicode >> 12) | 0xE0);
            dst[j++] = (char)(((unicode >> 6) & 0x3F) | 0x80);
            dst[j++] = (char)((unicode & 0x3F) | 0x80);
        }
        if (j >= 60) break; 
    }
    dst[j] = '\0';
}

// Weapon ID to name mapping for Free Fire Max
inline const char* GetWeaponName(int wp) {
    switch (wp) {
        // Hand & Assault Rifles
        case 1: return "HAND";
        case 2: return "M4A1";
        case 80: return "M4A1-LV1";
        case 81: return "M4A1-LV2";
        case 82: return "M4A1-LV3";
        
        case 12: return "SCAR";
        case 178: return "SCAR-LV1";
        case 179: return "SCAR-LV2";
        case 180: return "SCAR-LV3";
        
        case 14: return "GROZA";
        case 70: return "GROZA-X";
        
        case 24: return "FAMAS";
        case 67: return "FAMAS-LV1";
        case 130: return "FAMAS-LV2";
        case 131: return "FAMAS-LV3";
        
        case 39: return "PLASMA";
        case 46: return "AUG";
        case 6: return "AK-47";
        case 28: return "XM8";
        case 33: return "AN94";
        case 47: return "PARAFAL";
        case 57: return "KINGFISHER";
        case 73: return "G36";
        case 99: return "SHIELD GUN";
        
        // Marksman Rifles
        case 11: return "M14";
        case 63: return "M14-LV1";
        case 126: return "M14-LV2";
        case 127: return "M14-LV3";
        case 18: return "SKS";
        case 26: return "SVD";
        case 72: return "SVD-Y";
        case 48: return "WOODPECKER";
        case 89: return "AC80";
        
        // LMGs
        case 19: return "M249";
        case 71: return "M249-X";
        case 30: return "M60";
        case 61: return "M60-LV1";
        case 122: return "M60-LV2";
        case 123: return "M60-LV3";
        case 54: return "KORD";
        
        // SMGs
        case 7: return "UMP";
        case 8: return "MP5";
        case 60: return "MP5-LV1";
        case 120: return "MP5-LV2";
        case 121: return "MP5-LV3";
        case 15: return "MP40";
        case 32: return "P90";
        case 35: return "CG15";
        case 43: return "THOMSON";
        case 49: return "VECTOR";
        case 88: return "MAC10";
        case 150: return "PP19";
        
        // Shotguns
        case 5: return "M1014";
        case 184: return "M1014-LV1";
        case 185: return "M1014-LV2";
        case 186: return "M1014-LV3";
        case 29: return "SPAS12";
        case 41: return "M1887";
        case 119: return "M1887-X";
        case 50: return "MAG-7";
        case 86: return "CHARGE BUSTER";
        case 181: return "TROGON";
        case 21002: return "M590";
        
        // Sniper Rifles
        case 4: return "AWM";
        case 65: return "AWM-Y";
        case 30060: return "AWM-INFINITE";
        case 21: return "KAR98K";
        case 64: return "KAR98K-LV1";
        case 128: return "KAR98K-LV2";
        case 129: return "KAR98K-LV3";
        case 45: return "M82B";
        case 75: return "M24";
        case 197: return "VSK94";
        case 13: return "VSS";
        
        // Pistols
        case 3: return "USP";
        case 9: return "DESERT EAGLE";
        case 10: return "G18";
        case 20: return "M1873";
        case 25: return "M500";
        case 55: return "M1917";
        case 56: return "USP-2";
        case 58: return "MINI UZI";
        
        // Melee
        case 16: return "PAN";
        case 17: return "PARANG";
        case 27: return "BAT";
        case 34: return "KATANA";
        case 51: return "SCYTHE";
        
        // Special
        case 93: return "HEALING PISTOL";
        case 21001: return "HEALING PISTOL-Y";
        case 78: return "HEALING SNIPER";
        case 100: return "FGL-24";
        case 1201: return "GLOO WALL";
        case 617: return "GLOO MELTER";
        case 601: return "GRENADE";
        
        default: return "Unknown";
    }
}
