#ifndef COMMON_H
#define COMMON_H

#pragma once

#include <iostream>
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <fstream>
#include <sstream>
#include <vector>
#include "glm/glm.hpp"
#include "glm/gtc/type_ptr.hpp"
#include <glm/glm.hpp>
//#include <glm/gtx/string_cast.hpp>

#include "cuda_runtime.h"
#include "device_launch_parameters.h"

#include <thread>
#include <stdio.h>
#include <chrono>

/*
struct Vec3
{
    //i use floats for the memory and perfomance, but doubles would provide more accuracy
    float x, y, z;
    Vec3(float x = 0, float y = 0, float z = 0) : x(x), y(y), z(z) {}

    //vector math

    // addition
    Vec3 operator+(const Vec3& other) const
    {
        return Vec3(x + other.x, y + other.y, z + other.z);
    }

    // subtraction
    Vec3 operator-(const Vec3& other) const
    {
        return Vec3(x - other.x, y - other.y, z - other.z);
    }

    // multiplication
    Vec3 operator*(const float& other) const
    {
        return Vec3(x * other, y * other, z * other);
    }

    // division by another vec3
    Vec3 operator/(const Vec3& other) const
    {
        // make sure we dont divide by zero
        return Vec3(
            other.x != 0 ? x / other.x : 0,
            other.y != 0 ? y / other.y : 0,
            other.z != 0 ? z / other.z : 0
        );
    }

    // division by a float
    Vec3 operator/(const float& other) const
    {
        // make sure we dont divide by zero
        return Vec3(
            other != 0 ? x / other : 0,
            other != 0 ? y / other : 0,
            other != 0 ? z / other : 0
        );
    }

    // Compare to another vec3 to see if equal
    bool isEqual(const Vec3& other, float epsilon = 1e-6f) const {
        return (fabs(x - other.x) < epsilon) &&
            (fabs(y - other.y) < epsilon) &&
            (fabs(z - other.z) < epsilon);
    }

    // dot product
    double dot(const Vec3& other) const
    {
        return x * other.x + y * other.y + z * other.z;
    }

    // Magnitude of vector
    double magnitude() const
    {
        return std::sqrt(x * x + y * y + z * z);
    }

    // normalize vector
    Vec3 normalize() const
    {
        double mag = magnitude();
        return (mag > 0) ? Vec3(x / mag, y / mag, z / mag) : Vec3();
    }

    //get the cross product
    Vec3 cross(const Vec3& other) const {
        return Vec3(
            y * other.z - z * other.y, // Cx
            z * other.x - x * other.z, // Cy
            x * other.y - y * other.x  // Cz
        );
    }

    //get the cross product
    float distance(const Vec3& other) const {

        Vec3 diff = other - Vec3(x,y,z); 
        float distance = sqrtf(diff.dot(diff));
        return distance;
    }

    std::string to_string() const
    {
        std::string out;
        out = "Vec3(" + std::to_string(x) + ", " + std::to_string(y) + ", " + std::to_string(z) + ")";
        return(out);
    }
};
*/

//struct of vec3, compatible with CUDA
struct Vec3
{
    // i use floats for the memory and performance, but doubles would provide more accuracy
    float x, y, z;  // Added 'w' to ensure 16-byte alignment

    // Constructor with default values
    __host__ __device__ Vec3(float x = 0, float y = 0, float z = 0)
        : x(x), y(y), z(z) {}  // Initialized 'w' to 0.0f

    // vector math

    // addition
    __host__ __device__ Vec3 operator+(const Vec3& other) const
    {
        return Vec3(x + other.x, y + other.y, z + other.z);
    }

    // subtraction
    __host__ __device__ Vec3 operator-(const Vec3& other) const
    {
        return Vec3(x - other.x, y - other.y, z - other.z);
    }

    // multiplication
    __host__ __device__ Vec3 operator*(const float& other) const
    {
        return Vec3(x * other, y * other, z * other);
    }

    // division by another vec3
    __host__ __device__ Vec3 operator/(const Vec3& other) const
    {
        // make sure we don't divide by zero
        return Vec3(
            other.x != 0 ? x / other.x : 0,
            other.y != 0 ? y / other.y : 0,
            other.z != 0 ? z / other.z : 0
        );
    }

    // division by a float
    __host__ __device__ Vec3 operator/(const float& other) const
    {
        // make sure we don't divide by zero
        return Vec3(
            other != 0 ? x / other : 0,
            other != 0 ? y / other : 0,
            other != 0 ? z / other : 0
        );
    }

    // Compare to another vec3 to see if equal
    __host__ __device__ bool isEqual(const Vec3& other, float epsilon = 1e-6f) const {
        return (fabs(x - other.x) < epsilon) &&
            (fabs(y - other.y) < epsilon) &&
            (fabs(z - other.z) < epsilon);
    }

    // dot product
    __host__ __device__ double dot(const Vec3& other) const
    {
        return x * other.x + y * other.y + z * other.z;
    }

    // Magnitude of vector
    __host__ __device__ double magnitude() const
    {
        return sqrt(x * x + y * y + z * z);
    }

    // normalize vector
    __host__ __device__ Vec3 normalize() const
    {
        double mag = magnitude();
        return (mag > 0) ? Vec3(x / mag, y / mag, z / mag) : Vec3();
    }

    // get the cross product
    __host__ __device__ Vec3 cross(const Vec3& other) const {
        return Vec3(
            y * other.z - z * other.y, // Cx
            z * other.x - x * other.z, // Cy
            x * other.y - y * other.x  // Cz
        );
    }

    // get the distance to another vec3
    __host__ __device__ float distance(const Vec3& other) const {
        Vec3 diff = other - Vec3(x, y, z);
        float distance = sqrtf(diff.dot(diff));
        return distance;
    }

    // convert to a string representation
    __host__ __device__ std::string to_string() const
    {
        std::string out;
        out = "Vec3(" + std::to_string(x) + ", " + std::to_string(y) + ", " + std::to_string(z) + ")";
        return out;
    }
};

struct Vec6 
{

    Vec3 position, velocity;

    // Constructor with default values
    __host__ __device__ Vec6(Vec3 pos = Vec3(0, 0, 0), Vec3 vel = Vec3(0,0,0))
        : position(pos), velocity(vel) {}

};

struct CLVec6 {
    float px, py, pz;  // Position components
    float vx, vy, vz;  // Velocity components
};

#endif 
