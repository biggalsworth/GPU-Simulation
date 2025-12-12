
#include <GL/glew.h>             // OpenGL extension wrangler
#include "GL/GLU.h"
#include <cuda_runtime.h>        // CUDA Runtime API
#include <cuda_gl_interop.h>     // CUDA OpenGL
#include "device_launch_parameters.h"
#include <stdio.h>
#include "kernel.cuh"
#include<iostream>
#include <curand_kernel.h>

#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include "glm/glm.hpp"
#include "glm/gtc/type_ptr.hpp"
#include "time.h"




Dipole* devPoles;
Dipole* devPole1;
Dipole* devPole2;
Vec6* d_data;
Vec3* d_vel;


Vec6* RandomStats;

// Global variables for OpenGL-CUDA interop
GLuint vao;                         // OpenGL Vertex Buffer Object
GLuint vbo;                         // OpenGL Vertex Buffer Object
cudaGraphicsResource* cudaVboResource; // CUDA resource for OpenGL VBO

//a kernel function to generate random vec3s
__device__ Vec3 generateRandomVec3s(float min, float max) 
{
    // Create a random state
    curandState state;
    int idx = threadIdx.x + blockIdx.x * blockDim.x;

    // Initialize the random state
    curand_init(1234, idx, 0, &state); // Use a seed for reproducibility

    // Generate random numbers between min and max
    float randomX = curand_uniform(&state) * (max - min) + min;
    float randomY = curand_uniform(&state) * (max - min) + min;
    float randomZ = curand_uniform(&state) * (max - min) + min;


    return Vec3(randomX, randomY, randomZ);

}

//a kernel function to generate random vec3s
__device__ float generateRandomFloat(float min, float max) 
{
    // Create a random state
    curandState state;
    int idx = threadIdx.x + blockIdx.x * blockDim.x;

    // Initialize the random state
    curand_init(1234, idx, 0, &state); // Use a seed for reproducibility

    float random = curand_uniform(&state) * (max - min) + min;
    return random;

}


//CUDA updates
__global__ void generatePositions(Vec6* RandomPos)
{
    int i = threadIdx.x;
    int dim = blockDim.x * blockIdx.x;    //build random positions for particles
    RandomPos[i+dim].position = generateRandomVec3s(-1.0f, 1.0f);
    RandomPos[i+dim].velocity = generateRandomVec3s(-0.1f, 0.1f);
}


__global__ void KernelUpdate
(Vec6* array, Dipole* poles, Vec6* RandPos, GLuint shaderID, float delta)
{
    int i = threadIdx.x;
    int dim = blockDim.x * blockIdx.x;


    Vec3 force(0.0f, 0.0f, 0.0f);  // Force output vector
    Dipole* pole;
    for (int p = 0; p < 2; p++)
    {
        pole = &poles[p];

        //array[i + dim];
        
        //if we are too far or too close, move back to the middle
        if (array[i + dim].position.distance(Vec3(0, 0, 0)) > 5.0f || array[i + dim].position.distance(pole->position) <= 0.01f)
        {
            //array[i + dim].position = generateRandomVec3s(-1.0f, 1.0f);
            array[i + dim].position = RandPos[i + dim].position;
            
            array[i + dim].velocity = RandPos[i + dim].velocity;
            //array[i + dim].velocity = generateRandomVec3s(-1.0f, 1.0f);
        }

        // pass this dipole to the force function
        // Vector from the pole's position to the particle
        Vec3 r = array[i + dim].position - pole->position;

        // we use a softening factor to make sure that particles dont get flung too quick when too close to the pole.
        float softening = 0.001f;
        float distanceSquared = r.dot(r) + softening;
        //float distanceSquared = r.dot(r);

        // Distance and distance cubed (r and r^3)
        float distance = sqrt(distanceSquared);
        float mod_r = distance * distance * distance;

        //float constant_pos = k * charge * dipole->MagCharge;
        float constant_pos = 1.0f * 0.1f * pole->MagCharge;
        force = force + (r * (constant_pos / mod_r));
    }
    //totalForce = totalForce + force;

    // acceleration (F = ma, so a = F / m)
    Vec3 acceleration = Vec3(force / 1.0f);

    // Update velocity and position
    array[i + dim].velocity = array[i + dim].velocity + acceleration * delta;    // Update velocity
    array[i + dim].position = array[i + dim].position + array[i + dim].velocity * delta;        // Update position
    

}

//void renderVBO(Vec3* p, float partAmount, GLuint shaderProgram)
void renderVBO(float partAmount, GLuint shaderProgram)
{
    glUseProgram(shaderProgram);

    // Set uniform for point size
    GLint pointSizeLoc = glGetUniformLocation(shaderProgram, "pointSize");
    glUniform1f(pointSizeLoc, 5.0f);
    

    // Set uniform for color
    GLint colorLoc = glGetUniformLocation(shaderProgram, "vertexColour");
    glUniform4f(colorLoc, 1, 1, 1, 1);

    glBindVertexArray(vao);

    // Draw all particles in one call
    glDrawArrays(GL_POINTS, 0, partAmount);

    // Clean up
    glBindVertexArray(0);
    glDisableVertexAttribArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}


Vec3 GetKernelSizes(int dataSize) 
{
    int gridSize = 2; // how many blocks to use in the grid of data
    int threads = dataSize / 2; //how many threads per block

    if (dataSize == 5000)
    {
        threads = 256;
        gridSize = (dataSize + threads - 1) / threads;
    }
    else if (dataSize < 5000 && dataSize >= 1000)
    {
        threads = dataSize / 10;
        gridSize = 10;
    }
    else if (dataSize < 1000 && dataSize >= 500)
    {
        threads = dataSize / 100;
        gridSize = 100;
    }
    else if (dataSize < 500)
    {
        threads = dataSize / 2;
        gridSize = 2;
    }
    return Vec3(gridSize, threads, 0);
}




void CudaParticleSetup(Particle* partArr, int partSize, Dipole* pole1, Dipole* pole2, Particle*& deviceParticles)
{
    std::cout << "PARTICLE DEVICE" << std::endl;

    #pragma region Assign data

    //link the dipole data once
    cudaMalloc(&devPoles, sizeof(Dipole)*2);
    //cudaMalloc(&devPole1, sizeof(Dipole));
    //cudaMalloc(&devPole2, sizeof(Dipole));

    Dipole* poles = new Dipole[2];
    poles[0] = *pole1;
    poles[1] = *pole2;
    //cudaMemcpy(devPole1, pole1, sizeof(Dipole), cudaMemcpyHostToDevice);
    //cudaMemcpy(devPole2, pole2, sizeof(Dipole), cudaMemcpyHostToDevice);
    cudaMemcpy(devPoles, poles, sizeof(Dipole)*2, cudaMemcpyHostToDevice);
    delete[] poles;

    // create the CUDA VAO & VBO
    glGenVertexArrays(1, &vao);
    glBindBuffer(GL_ARRAY_BUFFER, vao);
    glBindVertexArray(vao);

    //assign all the particles to the vbo first thing
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(Vec6) * partSize, nullptr, GL_DYNAMIC_DRAW); //changed to size of vec6 instead of Particle class to make the VBO use less memory

    // register the VBO with CUDA for direct GPU updates
    //cudaGraphicsGLRegisterBuffer(&cudaVboResource, vbo, cudaGraphicsRegisterFlagsWriteDiscard);
    cudaError_t registerErr = cudaGraphicsGLRegisterBuffer(&cudaVboResource, vbo, cudaGraphicsRegisterFlagsWriteDiscard);
    if (registerErr != cudaSuccess) {
        std::cerr << "Error registering VBO with CUDA: " << cudaGetErrorString(registerErr) << std::endl;
    }
    else 
    {
        std::cerr << "Registered VBO with CUDA : " << std::endl;
    }

    Vec6* d_part = new Vec6[partSize];
    for (int i = 0; i < partSize; ++i)
    {
        d_part[i].position = partArr[i].position;
        d_part[i].velocity = partArr[i].velocity;
    }
    cudaDeviceSynchronize();
    
    // map VBO to CUDA
    cudaGraphicsMapResources(1, &cudaVboResource, 0);
    //control the vbo by controlling d_data
    cudaGraphicsResourceGetMappedPointer((void**)&d_data, nullptr, cudaVboResource);

    // copy particle data into the d_data on the GPU
    cudaMemcpy(d_data, d_part, sizeof(Vec6) * partSize, cudaMemcpyHostToDevice);

    // Unmap the VBO to make it accessible to OpenGL
    cudaGraphicsUnmapResources(1, &cudaVboResource, 0);

    //free up data
    delete[] d_part;
    //cudaFree(d_part);

    // Set vertex attribute pointers
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vec6), (void*)offsetof(Vec6, position));
    glEnableVertexAttribArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);    
    
    cudaMalloc(&RandomStats, sizeof(Vec6) * partSize);
    cudaMemcpy(RandomStats, NULL, sizeof(Vec6) * partSize, cudaMemcpyHostToDevice);
    #pragma endregion


    int threads = 128; //how many threads per block
    int gridSize = (partSize + threads - 1) / threads; // how many blocks to use in the grid of data

    //test for different thread sizes
    if (partSize >= 10000) 
    {
        threads = 1024;
        gridSize = (partSize + threads - 1) / threads;
    }
    else if (partSize < 10000 && partSize > 5000)
    {
        threads = 512;
        gridSize = (partSize + threads - 1) / threads;
    }
    else if (partSize <= 5000 && partSize >= 1000)
    {
        threads = 128;
        gridSize = (partSize + threads - 1) / threads;
    }
    else if (partSize < 1000 && partSize >= 500)
    {
        threads = 64;
        gridSize = (partSize + threads - 1) / threads;

    }
    else if (partSize < 500)
    {
        threads = partSize / 2;
        gridSize = (partSize + threads - 1) / threads;
    }
    generatePositions <<< gridSize, threads >>> (RandomStats);

    cudaDeviceSynchronize();
    std::cout << "Kernel execution completed." << std::endl;
}


void CudaParticleUpdate(Particle* partArr, int partSize, GLuint shaderID, float dt, GLFWwindow* window)
{

    //create a new particle pointer
    Vec6* d_ptr;
    cudaGraphicsMapResources(1, &cudaVboResource, 0);  //map to this GPU's rendering VBO
    //this sets the new pointer to the data set in the vbo during the CUDA setup function
    //cudaGraphicsResourceGetMappedPointer((void**)&d_ptr, nullptr, cudaVboResource); //Anytime the new particle pointer's data changes we use cudaVboResource as a middle man to change vbo data
    cudaError_t err = cudaGraphicsResourceGetMappedPointer((void**)&d_ptr, nullptr, cudaVboResource);
    if (err != cudaSuccess) {
        std::cerr << "Error mapping VBO resource: " << cudaGetErrorString(err) << std::endl;    
    }

    int threads = 128; //how many threads per block
    int gridSize = (partSize + threads - 1) / threads; // how many blocks to use in the grid of data

    //test for different thread sizes
    if (partSize >= 100000)
    {
        threads = 1024;
        gridSize = (partSize + threads - 1) / threads;
    }
    else if (partSize > 5000 && partSize < 100000)
    {
        threads = 512;
        gridSize = (partSize + threads - 1) / threads;
    }
    else if (partSize <= 5000 && partSize >= 1000)
    {
        threads = 128;
        gridSize = (partSize + threads - 1) / threads;
    }
    else if (partSize < 1000 && partSize >= 500)
    {
        threads = partSize / 64;        
        gridSize = (partSize + threads - 1) / threads;

    }
    else if (partSize < 500)
    {
        threads = partSize /2 ;        
        gridSize = (partSize + threads - 1) / threads;
    }

    //update all particles - also automatically updates the data on the vbo
    KernelUpdate <<< gridSize, threads >>> (d_ptr, devPoles, RandomStats, shaderID, dt);

    cudaDeviceSynchronize();  // make sure the kernel update is done before we render.

    err = cudaGetLastError();
    if (err != cudaSuccess) {
        std::cerr << "Kernel launch error: " << cudaGetErrorString(err) << std::endl;
    }

    // unmap the resources so OpenGL can use it
    cudaGraphicsUnmapResources(1, &cudaVboResource, 0);

    glPointSize(5.0f);
    renderVBO(partSize, shaderID);     // Render the updated VBO using OpenGL
}

void CudaParticleCleanUp(Particle*& partArr, Particle*& deviceParticles)
{
    cudaFree(partArr);
    cudaFree(d_data);
    //delete[] deviceParticles;
    cudaFree(devPole1);
    cudaFree(devPole2);
    cudaGraphicsUnregisterResource(cudaVboResource);
}

