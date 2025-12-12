//define structs
// OpenCL Vec3 struct
typedef struct {
    float x;
    float y;
    float z;
} Vec3;

// OpenCL Vec6 struct (flattened version)
typedef struct {
    float px, py, pz;  // Position
    float vx, vy, vz;  // Velocity
} Vec6;

//struct operations
// Addition of two Vec3
Vec3 vec3_add(Vec3 a, Vec3 b) {
    Vec3 result = { a.x + b.x, a.y + b.y, a.z + b.z };
    return result;
}

// Subtraction of two Vec3
Vec3 vec3_sub(Vec3 a, Vec3 b) {
    Vec3 result = { a.x - b.x, a.y - b.y, a.z - b.z };
    return result;
}

// Dot product of two Vec3
float vec3_dot(Vec3 a, Vec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

// Magnitude of Vec3
float vec3_magnitude(Vec3 v) {
    return sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
}

// Normalize Vec3
Vec3 vec3_normalize(Vec3 v) {
    float mag = vec3_magnitude(v);
    return (mag > 0) ? (Vec3) { v.x / mag, v.y / mag, v.z / mag } : (Vec3) { 0, 0, 0 };
}

// Cross product of two Vec3
Vec3 vec3_cross(Vec3 a, Vec3 b) {
    Vec3 result = {
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    };
    return result;
}


float vec3_distance(Vec3 a, Vec3 b) {
    Vec3 diff = vec3_sub(b, a);
    return sqrt(vec3_dot(diff, diff));
}


// Scalar multiplication
Vec3 vec3_scale(Vec3 v, float scalar) {
    Vec3 result = { v.x * scalar, v.y * scalar, v.z * scalar };
    return result;
}

// Scalar division
Vec3 vec3_divide(Vec3 v, float scalar) {
    Vec3 result = { v.x / scalar, v.y / scalar, v.z / scalar };
    return result;
}

// Random vector generator (placeholder)
Vec3 generateRandomVec3s(float minVal, float maxVal) {
    // Implement a fixed vector for testing since OpenCL doesn’t support true RNG
    Vec3 result = { minVal, minVal, minVal }; // Replace with deterministic values if needed
    return result;
}


// openCL struct for Dipole
typedef struct {
    float MagCharge;
    float k;
    float dt;
    float positionX, positionY, positionZ;
    float pointSize;
    float colorR, colorG, colorB, colorA;
} OpenCLDipole;


__kernel void KernelUpdate(__global Vec6* array, __global OpenCLDipole* poles, float delta)
{
    int i = get_global_id(0);

    //int local_id = get_local_id(0);
    //int group_id = get_group_id(0);
    //int work_group_size = get_local_size(0);
    //
    //int i = local_id + work_group_size * group_id; // Equivalent to get_global_id(0)

    // Initialize force vector
    Vec3 force = { 0.0f, 0.0f, 0.0f };
    Vec3 particlePosition = { array[i].px, array[i].py, array[i].pz };
    Vec3 particleVelocity = { array[i].vx, array[i].vy, array[i].vz };

    // Loop through each dipole
    for (int p = 0; p < 2; p++)
    {
        // Convert dipole position from OpenCLDipole struct to Vec3
        Vec3 polePosition = { poles[p].positionX, poles[p].positionY, poles[p].positionZ };

        // Check distance constraints
        if (vec3_distance(particlePosition, (Vec3) { 0, 0, 0 }) > 10.0f ||
            vec3_distance(particlePosition, polePosition) <= 0.01f)
        {
            //particlePosition = generateRandomVec3s(-0.5f, 0.5f);
            particlePosition = (Vec3){ 0, 0, 0 };
            particleVelocity = (Vec3){ 0, 0, 0 };
            //particleVelocity = generateRandomVec3s(-0.1f, 0.1f);
        }

        // Calculate the force
        Vec3 r = vec3_sub(particlePosition, polePosition);
        float softening = 0.001f;
        float distanceSquared = vec3_dot(r, r) + softening;
        float distance = sqrt(distanceSquared);
        float mod_r = distance * distance * distance;

        //float constant_pos = poles[p].k * 0.1f * poles[p].MagCharge;
        float constant_pos = poles[p].k * 0.1f * poles[p].MagCharge;
        //float constant_pos = k * charge * dipole->MagCharge;
        //force = force + (r * (constant_pos / mod_r));
        force = vec3_add(force, (vec3_scale(r, (constant_pos / mod_r))));
    }

    // Acceleration (assuming mass = 1.0f)
    Vec3 acceleration = vec3_divide(force, 1.0f);

    // Update velocity and position with the given delta
    particleVelocity = vec3_add(particleVelocity, vec3_scale(acceleration, delta));
    particlePosition = vec3_add(particlePosition, vec3_scale(particleVelocity, delta));

    // Write back to global memory
    array[i].px = particlePosition.x;
    array[i].py = particlePosition.y;
    array[i].pz = particlePosition.z;

    array[i].vx = particleVelocity.x;
    array[i].vy = particleVelocity.y;
    array[i].vz = particleVelocity.z;

    //printf("Particle[%d] Position: (%f, %f, %f)\n", i, array[i].px, array[i].py, array[i].pz);
}