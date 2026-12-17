#pragma once

//
// Created by huuho on 4/9/2026.


struct Matrix4x4 {
    float M11, M12, M13, M14;
    float M21, M22, M23, M24;
    float M31, M32, M33, M34;
    float M41, M42, M43, M44;
};

struct Vector2 {
    float x, y;
};

struct Vector3 {
    float x, y, z;

    Vector3() : x(0), y(0), z(0) {}

    Vector3(float X, float Y, float Z) : x(X), y(Y), z(Z) {}


    Vector3 operator+(const Vector3 &v) const {
        return {x + v.x, y + v.y, z + v.z};
    }

    Vector3 operator-(const Vector3 &v) const {
        return {x - v.x, y - v.y, z - v.z};
    }

    Vector3 operator*(float s) const {
        return {x * s, y * s, z * s};
    }

    Vector3 operator/(float s) const {
        return {x / s, y / s, z / s};
    }

    static float Dot(const Vector3 &a, const Vector3 &b) {
        return a.x * b.x + a.y * b.y + a.z * b.z;
    }

    static Vector3 Cross(const Vector3 &a, const Vector3 &b) {
        return {
                a.y * b.z - a.z * b.y,
                a.z * b.x - a.x * b.z,
                a.x * b.y - a.y * b.x
        };
    }
};

struct Vector4 {
    float x, y, z, w;
};

struct Quaternion {
    float x, y, z, w;

    Quaternion() : x(0), y(0), z(0), w(1) {}

    Quaternion(float X, float Y, float Z, float W)
            : x(X), y(Y), z(Z), w(W) {}

    Quaternion(const Vector3 &v, float W)
            : x(v.x), y(v.y), z(v.z), w(W) {}
};

struct TMatrix {
    Vector4 position{};   // 0x00
    Quaternion rotation{};   // 0x10
    Vector4 scale{};      // 0x20
};