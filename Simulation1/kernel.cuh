#include <iostream>
#include "cuda_runtime.h"
#include "device_launch_parameters.h"
#include "Particle.h"



void CudaTest();

void CudaParticleSetup(Particle* partArr, int partSize, Dipole* pole1, Dipole* pole2, Particle*& deviceParticles);
void CudaParticleUpdate(Particle* partArr, int partSize, GLuint shaderID, float dt, GLFWwindow* window);
void CudaParticleCleanUp(Particle*& partArr, Particle*& deviceParticles);