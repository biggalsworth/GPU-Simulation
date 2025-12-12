#define GLFW_STATIC
#define GLM_SWIZZLE
#include "Main.h"
#include <typeinfo>
#include "common.h"
#include "kernel.cuh"
#include <random>
#include <CL/cl.h>
#include <CL/cl_gl.h>
#include <GL/glew.h>
#include <Windows.h>
#include <iostream>
#include "../Tracy.hpp"


// Error callback function for GLFW
void errorCallback(int error, const char* description) {
    std::cerr << "Error: " << description << std::endl;
}

int ScreenWidth = 800;
int ScreenHeight = 800;

float horizontal = 0.0f;    // Horizontal camera angle
float verticle = 0.0f;   // Vertical camera angle
float radius = 7.5f;      // Distance from the center
static float lastX = 400;  // Initial x position (center of the screen)
static float lastY = 400;  // Initial y position (center of the screen)
static bool firstMouse = true;

glm::mat4 viewMat;
glm::mat4 projMat;

Shader* shader1;


void OpenCLMainFunc(Particle* partArray, int partSize, Dipole* pole1, Dipole* pole2);
void OpenCLUpdateFunc(Particle* parts, int partSize, float dt, GLuint shaderID);
void OpenCLRender(int partAmount, GLuint shaderProgram);
void OpenCLCleanup();

void CudaCall(Particle* partArr, int partSize, GLuint shaderID, float dt, GLFWwindow* window) 
{
#ifdef TRACY_ENABLE //if this throws an error, switch to release mode. The preprocessor setting needs NDEBUG but that is not an option I use in debug mode.
    ZoneScopedN("CUDA Physics");
#endif
    CudaParticleUpdate(partArr, partSize, shader1->programId, dt, window);
}

void mouseCallback(GLFWwindow* window, double xpos, double ypos) {

    //there is no last position if it is the first time the mouse has moved
    if (firstMouse) {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    //how much has the mouse moved
    //float xoffset = xpos - lastX;
    float xoffset = lastX - xpos;
    //float yoffset = lastY - ypos; // invert y-axis
    float yoffset = ypos - lastY;

    lastX = xpos;
    lastY = ypos;

    float sensitivity = 0.01f; // Adjust sensitivity as needed
    xoffset *= sensitivity;
    yoffset *= sensitivity;

    horizontal += xoffset;    // Update horizontal angle
    verticle += yoffset;   // Update vertical angle

    // Limit elevation to avoid flipping
    if (verticle > 89.0f) verticle = 89.0f;
    if (verticle < -89.0f) verticle = -89.0f;
}

static void ShaderCompileChecker(GLuint shader)
{
    GLint result = GL_FALSE;
    int logLength;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &result);
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLength);
    std::vector<GLchar> vertShaderError((logLength > 1) ? logLength : 1);
    glGetShaderInfoLog(shader, logLength, NULL, &vertShaderError[0]);
    std::cout << &vertShaderError[0] << std::endl;

    //remove the comments on the code below to make program crash with error
    //if (result == GL_FALSE)
    //throw std::exception("Shader error! Check the console output to see where the error in the shader code is!");

}

glm::vec3 calculateCameraPosition() {

    float x = radius * cos(glm::radians(verticle)) * sin(glm::radians(horizontal));
    float y = radius * sin(glm::radians(verticle));
    float z = radius * cos(glm::radians(verticle)) * cos(glm::radians(horizontal));
    return glm::vec3(x, y, z);
}

void UpdateCamera(Shader shader) {
    glm::vec3 cameraPos = calculateCameraPosition();
    glm::vec3 target = glm::vec3(0.0f, 0.0f, 0.0f);
    glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f);

    //recalculate the view and projection matrices
    viewMat = glm::lookAt(cameraPos, target, up);
    projMat = glm::perspective(glm::radians(45.0f), (float)ScreenWidth / (float)ScreenHeight, 0.1f, 100.0f);

    shader.buildCam(glm::mat4(1.0f), viewMat, projMat);
}

//threads update
void updateArray(Particle* array, int startingNum, int endnum, Dipole* pole1, Dipole* pole2, GLuint shaderId, float dt)
{


    #ifdef TRACY_ENABLE
    ZoneScopedN("CPU thread");
    #endif
   for (int i = startingNum; i < endnum; i++)
   {
       array[i].Update(pole1, dt);
       array[i].Update(pole2, dt);
       //array[i].Render(shaderId);
       //std::cout << array[i] << std::endl;
   }

}


float random_floatFunc(float min, float max)
{
    //seed the engine/device
    std::random_device rd;

    //use the twister engine to generate a random sequence of numbers
    static thread_local std::mt19937 generator(rd());

    //the min and max of the random numbers
    std::uniform_real_distribution<float> distribution(min, max);

    //generate a new random sequence with the min and max distribution
    float randomFloat = distribution(generator);

    return randomFloat;

}

int main() 
{

    #pragma region Open GL Window Setup

    // Initialize
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW!" << std::endl;
        return -1;
    }

    // error callback for GLFW
    glfwSetErrorCallback(errorCallback);
    // Specify OpenGL version and core profile
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3); // Use OpenGL 3.x
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    // windowed mode window and its OpenGL context
    GLFWwindow* window = glfwCreateWindow(ScreenWidth, ScreenHeight, "OpenGL Window", nullptr, nullptr);
    if (!window) {
        std::cout << "Failed to create GLFW window!" << std::endl;
        glfwTerminate();
        return -1;
    }

    // Make the window's context current
    glfwMakeContextCurrent(window);
    glfwSetCursorPosCallback(window, mouseCallback);

    // initializing GLEW
    glewExperimental = GL_TRUE; // Ensure GLEW uses modern techniques
    if (glewInit() != GLEW_OK) {
        std::cerr << "Failed to initialize GLEW!" << std::endl;
        return -1;
    }

    // make viewport size same as the window
    glViewport(0, 0, ScreenWidth, ScreenHeight);

    glfwSwapInterval(0);

    #pragma endregion


    #pragma region shader and vertex setup
    //Shader shader1("vertShader.glsl", "fragShader.glsl");
    shader1 = new Shader("vertShader.glsl", "fragShader.glsl");

    //the vertices
    //GLfloat vertices[] = {
    //    -0.3f, 0.0f, 0.0f,
    //     0.3f, 0.0f, 0.0f
    //};


    //GLuint VAO, VBO;
    //glGenVertexArrays(1, &VAO);
    //glGenBuffers(1, &VBO);
    //
    //glBindVertexArray(VAO);
    //
    //// bind and buffer data for VBO
    //glBindBuffer(GL_ARRAY_BUFFER, VBO);
    //glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    //
    //glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(GLfloat), (void*)0);
    //glEnableVertexAttribArray(0);
    //
    //// Unbind
    //glBindVertexArray(0);

    #pragma endregion

    #pragma region Object Setup


    srand(time(0));
    //float num = ((float)std::rand() / RAND_MAX) * (1.0f - -1.0) + 1.0f;


    int particleAmount = 5000;
    Particle* particles = new Particle[particleAmount];
    Particle* deviceParticles;
    float x = 0;
    float y = 0;
    float z = 0;
    for (int i = 0; i < particleAmount; i++)
    {

        x = ((float)std::rand() / RAND_MAX) * (1.0f - -1.0f) + -1.0f;
        //x = random_floatFunc(-1.5, 1.5f);
        y = ((float)std::rand() / RAND_MAX) * (1.0f - -1.0f) + -1.0f;
        //y = random_floatFunc(-1.5, 1.5f);
        z = ((float)std::rand() / RAND_MAX) * (1.0f - -1.0f) + -1.0f;
        //z = random_floatFunc(-2.5, 2.5f);


        particles[i] = Particle(Vec3(x, y, z), 0.01f, 0.1f);

        /*
        if (y >= 0.5)
        {
            x += 0.1;
            y = 0;
        }
        particles[i] = Particle(Vec3(x - 0.2, y - 0.2, 0.0f), 0.5f);
        y += 0.1;
        */
    }

    Dipole* pole1 = new Dipole(Vec3(1.5f, 0.0f, 0.0f), 1.0f);
    pole1->colour = { 0.0f, 1.0f, 0.0f, 1.0f };
    Dipole* pole2 = new Dipole(Vec3(-1.5f, 0.0f, 0.0f), -1.0f);
    pole2->colour = { 0.0f, 0.0f, 1.0f, 1.0f };

    #pragma endregion


    glEnable(GL_PROGRAM_POINT_SIZE);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);

    //variables for frames per second
    double lastTime = 0.0f;
    double deltaLastT = 0.0f;
    double currentTime = 0.0f;

    int frames = 0;
    float deltaTime = 0.0f;


    //setup cuda particle updates
    CudaParticleSetup(particles, particleAmount, pole1, pole2, deviceParticles);

    //SetupOpenCL Kernel
    //OpenCLMainFunc(particles, particleAmount, pole1, pole2);


    // Main loop
    while (!glfwWindowShouldClose(window)) 
    {
        #pragma region Frame count and gl setup

        //measure frame speed & delta time
        currentTime = glfwGetTime();
        frames++;
        deltaTime = currentTime - deltaLastT;
        //deltaTime = 1.0f;

        // If a second has passed, how many frames has it been
        if (currentTime - lastTime >= 1.0f)
        {
            // Display the frame count here any way you want.
            std::cout << "FPS: " << std::to_string(frames) << std::endl;
        
            frames = 0;
            lastTime = currentTime;
        }
        deltaLastT = currentTime;


        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
         
        // background colour
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

        // activate the shader
        glUseProgram(shader1->programId);
        UpdateCamera(*shader1); // Update camera each frame



        //----- UPDATES ------

        #ifdef TRACY_ENABLE
                FrameMark;
        #endif


        #ifdef TRACY_ENABLE
                ZoneScopedN("Total update");
        #endif


        #pragma endregion
        
        //Update using Cuda
        CudaParticleUpdate(particles, particleAmount, shader1->programId, deltaTime, window);
        //CudaCall(particles, particleAmount, shader1->programId, deltaTime, window);
        
        //Update using OpenCL
        //OpenCLUpdateFunc(particles, particleAmount, deltaTime, shader1->programId);

        //using CPU threads
        //std::thread updateThread(updateArray, &particles[0], 0, particleAmount, pole1, pole2, shader1->programId, deltaTime);
        //updateThread.join();

        pole1->Render(shader1->programId);
        pole2->Render(shader1->programId);

        //Render particles on the CPU
        //for(int i = 0; i < particleAmount; i++)
        //{
        //    particles[i].Render(shader1->programId);
        //}
        //
        // 
        
        //// Write positions to a file
        //std::ofstream file("positions.csv", std::ios::out);
        //
        //// Check if the file is open
        //if (!file) {
        //    std::cerr << "Error opening file." << std::endl;
        //}
        //else
        //{
        //    for (int i = 0; i < particleAmount; i++)
        //    {
        //        file << particles[i].position.x << "," << particles[i].position.y << "," << particles[i].position.z << "\n";
        //    }
        //}
        //file.close();

        // Swap front and back buffers
        glfwSwapBuffers(window);
        glfwPollEvents();

    }

    //OpenCLCleanup();
    CudaParticleCleanUp(particles, deviceParticles);
    delete[] particles;
    delete pole1;
    delete pole2;


    //glDeleteVertexArrays(1, &VAO);
    //glDeleteBuffers(1, &VBO);
    glDeleteProgram(shader1->programId);

    // Clean up and exit
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}




//these functions will handle the update processes for OpenCL kernels
#pragma region OPENCL

#pragma region Variables
/*	Basically, this is saying 'How big might my kernel be'?
    We're allocating a lot of memory to it:
    1MB - just in case our kernel is complex.
*/
//#define MAX_KERNEL_SIZE (0x100000)
#define MAX_KERNEL_SIZE (0x100000)

cl_device_id deviceID;
cl_uint numPlatforms = 0, numDevices = 0;
cl_int device;
cl_platform_id* platforms;

cl_mem devPartBuffer;
cl_mem devPoleBuffer;

cl_program program;
cl_command_queue command_queue;
void readKernel(char* kernelString, size_t& kernelSize);
void setupDevice(cl_device_id& deviceID, cl_uint& numPlatforms, cl_uint& numDevices, cl_int& device, cl_platform_id*& platforms);

CLVec6* returned_part;
GLuint clVbo;
GLuint clVao;
cl_mem clVboResource;
#pragma endregion

void OpenCLMainFunc(Particle* partArray, int partSize, Dipole* pole1, Dipole* pole2)
{
    /* Declare a kernel string of max kernel size, and a variable
    to store the actual kernel size */

    char* kernelString = new char[MAX_KERNEL_SIZE];
    size_t kernelSize;
    cl_int err; // stores error codes for some of the functions

    readKernel(kernelString, kernelSize);

    //kernel errors
    if (kernelSize <= 0) {
        std::cerr << "Kernel file is empty or failed to load." << std::endl;
        return;
    }
    if (!kernelString)
    {
        std::cout << "Critical error. Kernel not read." << std::endl;
    }

    setupDevice(deviceID, numPlatforms, numDevices, device, platforms);

    if (numPlatforms == 0 || numDevices == 0)
    {
        std::cout << "Critical error - no devices/platforms detected.";
    }

    /* Like OpenGL, we create a context to a device */
    // Step 1: Define OpenCL-OpenGL context properties for interoperability on Windows
    cl_context_properties properties[] = {
        CL_GL_CONTEXT_KHR, (cl_context_properties)wglGetCurrentContext(),
        CL_WGL_HDC_KHR, (cl_context_properties)wglGetCurrentDC(),
        CL_CONTEXT_PLATFORM, (cl_context_properties)platforms[0], // assuming platform is defined elsewhere
        0
    };

    // Step 2: Create OpenCL context with properties for OpenGL interoperability
    cl_context context = clCreateContext(properties, 1, &deviceID, NULL, NULL, &err);
    if (!context || err != CL_SUCCESS) 
    {
        std::cerr << "Failed to create OpenCL context with error code: " << err << std::endl;
        return;
    }

    /* We then need to create a command queue. This binds the context to the deviceID
    we intend to deploy our OpenCL kernel to, and will bind the memory buffers we're
    about to declare. */
    command_queue = clCreateCommandQueue(context, deviceID, 0, &device);
    if (!command_queue || device != CL_SUCCESS) {
        std::cerr << "Failed to create command queue with error code: " << device << std::endl;
    }

    devPoleBuffer = clCreateBuffer(context, CL_MEM_READ_WRITE,
        2 * sizeof(OpenCLDipole), NULL, &device);
    if (devPoleBuffer == NULL) {
        std::cout << "Failed to create devPoleBuffer." << std::endl;
    }

    //Now the same way we did in CUDA, create a buffer for the vao and vbo that will be referenced in the updates;
    glGenVertexArrays(1, &clVao);

    glGenBuffers(1, &clVbo);
    glBindBuffer(GL_ARRAY_BUFFER, clVbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(CLVec6) * partSize, nullptr, GL_DYNAMIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    clVboResource = clCreateFromGLBuffer(context, CL_MEM_READ_WRITE, clVbo, &err);
    if (err != CL_SUCCESS) {
        std::cerr << "Error creating OpenCL buffer from OpenGL buffer: " << err << std::endl;
    }

    #pragma region Assigning device data to GPU with openCL

    /* This step is analogous to cudaMemcpyHostToDevice, taking the information from
    A and copying it to the buffers*/

    //The particles must be converted into a vec6 that openCL can understand.
    CLVec6* d_part = new CLVec6[partSize];
    for (int i = 0; i < partSize; ++i)
    {
        //d_part[i].position = partArray[i].position;
        d_part[i].px = partArray[i].position.x;
        d_part[i].py = partArray[i].position.y;
        d_part[i].pz = partArray[i].position.z;
        //d_part[i].velocity = partArray[i].velocity;
        d_part[i].vx = partArray[i].velocity.x;
        d_part[i].vy = partArray[i].velocity.y;
        d_part[i].vz = partArray[i].velocity.z;
    }


    cl_int errCode = clEnqueueAcquireGLObjects(command_queue, 1, &clVboResource, 0, NULL, NULL);
    if (errCode != CL_SUCCESS) {
        std::cerr << "Error acquiring OpenGL buffer in OpenCL: " << errCode << std::endl;
    }

    device = clEnqueueWriteBuffer(command_queue, clVboResource, CL_TRUE, 0,
        partSize * sizeof(CLVec6), d_part, 0, NULL, NULL);
    if (device != CL_SUCCESS) {
        std::cout << "Failed to write to clVboResource with error: " << device << std::endl;
    }


    // Set vertex attribute pointers
    glBindVertexArray(clVao);
    glBindBuffer(GL_ARRAY_BUFFER, clVbo);
    glEnableVertexAttribArray(0); // Assuming position is attribute 0
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(CLVec6), (void*)offsetof(CLVec6, px));



    // this will unlock the data for OpenGL so it can access and use it for rendering with the changes that OpenCL has made
    device = clEnqueueReleaseGLObjects(command_queue, 1, &clVboResource, 0, NULL, NULL);
    if (device != CL_SUCCESS) {
        std::cerr << "Error releasing OpenGL buffer in OpenCL: " << device << std::endl;
    }

    // Convert Dipoles to OpenCLDipole structs
    Dipole* poles = new Dipole[2];
    poles[0] = *pole1;
    poles[1] = *pole2;

    OpenCLDipole clPoles[2];
    for (int i = 0; i < 2; ++i) {
        clPoles[i] = poles[i].toOpenCLDipole();
    }

    // Write the converted OpenCLDipole structs to the OpenCL buffer
    device = clEnqueueWriteBuffer(command_queue, devPoleBuffer, CL_TRUE, 0,
        2 * sizeof(OpenCLDipole), clPoles, 0, NULL, NULL);

    if (device != CL_SUCCESS) {
        std::cout << "Failed to write to devPoleBuffer with error: " << device << std::endl;
    }

    delete[] d_part;
    delete[] poles;
    #pragma endregion

    #pragma region Building the program

    /* Like OpenGL shaders, our OpenCL kernel has to be turned into a
    'program' in order to be processed. This next command does this. Note
    that it relies on the size of the kernel - because it has to know how
    much of the string to read. */

    program = clCreateProgramWithSource(context, 1, 
        (const char**)&kernelString, (const size_t*)&kernelSize, &device);

    if (!program || device != CL_SUCCESS) {
        std::cerr << "Failed to create program with error code: " << device << std::endl;
    }

    if (program)
    {
        std::cout << "OpenCL program created." << std::endl;
    }
    else
    {
        std::cout << "Critical error. Program not created from kernel." << std::endl;
    }

    /* And then, as in OpenGL, the program has to be compiled or 'built'. */
    err = clBuildProgram(program, 1, &deviceID, nullptr, nullptr, nullptr);

    if (err != CL_SUCCESS) {
        size_t logSize;
        clGetProgramBuildInfo(program, deviceID, CL_PROGRAM_BUILD_LOG, 0, NULL, &logSize);
        char* buildLog = new char[logSize + 1];
        clGetProgramBuildInfo(program, deviceID, CL_PROGRAM_BUILD_LOG, logSize, buildLog, NULL);
        buildLog[logSize] = '\0';
        std::cout << "Build failed with error " << err << ": " << buildLog << std::endl;
        delete[] buildLog;
    }

    #pragma endregion


    //cleanup the data
    clReleaseContext(context);
}

void OpenCLUpdateFunc(Particle* parts, int partSize, float dt, GLuint shaderID) 
{

#ifdef TRACY_ENABLE
    ZoneScopedN("OpenCL update");
#endif

    #pragma region Find kernel and assign data

    // Set up the OpenCL kernel
    cl_int errCode = CL_SUCCESS;
    cl_int deviceCode;  // Declare the error code variable
    cl_kernel kernel = clCreateKernel(program, "KernelUpdate", &deviceCode);  // Create the kernel and get error code

    // Check if kernel creation failed
    if (deviceCode != CL_SUCCESS || kernel == NULL) {
        std::cout << "Error creating kernel 'KernelUpdate'. OpenCL Error Code: " << deviceCode << std::endl;
        if (deviceCode == CL_INVALID_PROGRAM) {
            std::cout << "Program is invalid. Ensure the program was built correctly." << std::endl;
        }
        else if (deviceCode == CL_INVALID_KERNEL_NAME) {
            std::cout << "Kernel name 'KernelUpdate' is incorrect. Ensure the kernel function name in the program matches." << std::endl;
        }

        // Get the size of the kernel names string
        size_t kernelNamesSize;
        errCode = clGetProgramInfo(program, CL_PROGRAM_KERNEL_NAMES, 0, NULL, &kernelNamesSize);
        if (errCode != CL_SUCCESS) {
            std::cout << "Error querying kernel names with error code: " << errCode << std::endl;
            return;
        }

        // Now what are the actual kernel names
        char* kernelNames = new char[kernelNamesSize];
        errCode = clGetProgramInfo(program, CL_PROGRAM_KERNEL_NAMES, kernelNamesSize, kernelNames, NULL);
        if (errCode != CL_SUCCESS) {
            std::cout << "Error getting kernel names with error code: " << errCode << std::endl;
            delete[] kernelNames;
            return;
        }

        std::cout << "Available kernels: " << kernelNames << std::endl;

        // Clean up
        delete[] kernelNames;
        return; // Stop further execution if kernel creation fails
    }

    // this will lock the OpenGL buffer and grant access to OpenCL in order to modify it
    errCode = clEnqueueAcquireGLObjects(command_queue, 1, &clVboResource, 0, NULL, NULL);
    if (errCode != CL_SUCCESS) {
        std::cerr << "Error acquiring OpenGL buffer in OpenCL: " << errCode << std::endl;
    }
        
    //Reserve all the space needed for the data for OpenCL
    cl_int setArgStatus;
    //setArgStatus = clSetKernelArg(kernel, 0, sizeof(cl_mem), (void*)&devPartBuffer);
    setArgStatus = clSetKernelArg(kernel, 0, sizeof(cl_mem), &clVboResource); //pass the vbo resource with the particle data instead
    if (setArgStatus != CL_SUCCESS) {
        std::cout << "Failed to set kernel argument 0 with error: " << setArgStatus << std::endl;
    }

    setArgStatus = clSetKernelArg(kernel, 1, sizeof(cl_mem), &devPoleBuffer);
    if (setArgStatus != CL_SUCCESS) {
        std::cout << "Failed to set kernel argument 1 with error: " << setArgStatus << std::endl;
    }

    setArgStatus = clSetKernelArg(kernel, 2, sizeof(float), &dt);
    if (setArgStatus != CL_SUCCESS) {
        std::cout << "Failed to set kernel argument 2 with error: " << setArgStatus << std::endl;
    }


    #pragma endregion

    #pragma region Running the kernel

    // Define work sizes
    //size_t threads = 128;        // Number of work items per group (64 is common)
    size_t gridSize = 2; // Global work size (2D)
    size_t threads = partSize/2; // Work group size (2D)

    threads = 64; 
    gridSize = ((partSize + threads - 1) / threads) * threads; // Align to next multiple of threads

    //threads = 512;
    //gridSize = ((partSize + threads - 1) / threads) * threads;

    std::cout << "Threads :" << threads << std::endl;
    std::cout << "Grids :" << gridSize << std::endl;

    // Enqueue the kernel for execution
    cl_int status = clEnqueueNDRangeKernel(command_queue, kernel, 1, NULL, &gridSize, &threads, 0, NULL, NULL);
    if (status != CL_SUCCESS) {
        std::cout << "Kernel execution failed with error: " << status << std::endl;
    }

    // Ensure completion
    clFinish(command_queue);
    #pragma endregion

    // this will unlock the data for OpenGL so it can access and use it for rendering with the changes that OpenCL has made
    errCode = clEnqueueReleaseGLObjects(command_queue, 1, &clVboResource, 0, NULL, NULL);
    if (errCode != CL_SUCCESS) {
        std::cerr << "Error releasing OpenGL buffer in OpenCL: " << errCode << std::endl;
        return;
    }

    //Free up the kernel
    clReleaseKernel(kernel);

    OpenCLRender(partSize, shaderID);
}

void readKernel(char* kernelString, size_t& kernelSize)
{
    FILE* kernelFile;

    kernelFile = fopen("OpenCLUpdate.cl", "r");
    if (!kernelFile) {
        std::cout << "Critical Error. Failed to load Kernel file." << std::endl;
        return;
    }

    kernelSize = fread(kernelString, 1, MAX_KERNEL_SIZE, kernelFile);
    fclose(kernelFile);
    
    std::cout << "Update Kernel successfully read." << std::endl;    

}

void OpenCLRender(int partAmount, GLuint shaderProgram)
{

    #ifdef TRACY_ENABLE
    ZoneScopedN("OpenCL Render");
    #endif

    glUseProgram(shaderProgram);

    // Set uniform for point size
    GLint pointSizeLoc = glGetUniformLocation(shaderProgram, "pointSize");
    glUniform1f(pointSizeLoc, 5.0f);


    // Set uniform for color
    GLint colorLoc = glGetUniformLocation(shaderProgram, "vertexColour");
    glUniform4f(colorLoc, 1, 1, 1, 1);

    glBindVertexArray(clVao);

    // Draw all particles in one call
    glDrawArrays(GL_POINTS, 0, partAmount);

    // Clean up
    glBindVertexArray(0);
    glDisableVertexAttribArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    GLenum err = glGetError();
    if (err != GL_NO_ERROR) {
        std::cerr << "OpenGL Error: " << err << std::endl;
    }
}

void OpenCLCleanup() 
{
    //Free the memory up that the buffers used on the GPU
    if (devPartBuffer != NULL || devPoleBuffer != NULL) 
    {
        clReleaseMemObject(devPartBuffer);
        clReleaseMemObject(devPoleBuffer);
    }
    
    // Release the program
    if (program != NULL) {
        clReleaseProgram(program);
    }
    
    // Release the command queue
    if (command_queue != NULL) {
        clReleaseCommandQueue(command_queue);
    }
}

//OpenCL Device setup
void setupDevice(cl_device_id& deviceID, cl_uint& numPlatforms, cl_uint& numDevices, cl_int& device, cl_platform_id*& platforms)
{
    //error checks
    cl_int ret = clGetPlatformIDs(0, NULL, &numPlatforms);
    if (numPlatforms == 0) {
        std::cout << "No OpenCL platforms detected." << std::endl;
        return;
    }


    platforms = (cl_platform_id*)malloc(numPlatforms * sizeof(cl_platform_id));
    if (platforms == NULL) {
        std::cout << "Failed to get platform IDs." << std::endl;
        return;
    }

    //platforms = (cl_platform_id*)malloc(numPlatforms * sizeof(cl_platform_id));
    ret = clGetPlatformIDs(numPlatforms, platforms, NULL);
    if (ret != CL_SUCCESS) {
        std::cout << "Failed to get platform IDs." << std::endl;
        free(platforms);  // Clean up allocated memory
        return;
    }


    ret = clGetDeviceIDs(platforms[0], CL_DEVICE_TYPE_GPU, 1, &deviceID, &numDevices);
    if (ret != CL_SUCCESS) {
        std::cout << "Failed to get device IDs." << std::endl;
        free(platforms);
        return;
    }

    // Check how many devices were found
    std::cout << numDevices << " device(s) found." << std::endl;

    // If you want to print more information about the device
    char deviceName[1024];
    ret = clGetDeviceInfo(deviceID, CL_DEVICE_NAME, sizeof(deviceName), deviceName, NULL);
    if (ret == CL_SUCCESS) {
        std::cout << "Device: " << deviceName << std::endl;
    }
    else {
        std::cout << "Failed to get device name." << std::endl;
    }

    //device = clGetDeviceIDs(platforms[0], CL_DEVICE_TYPE_ALL, 1, &deviceID, &numDevices);

    std::cout << numDevices << " devices discovered." << std::endl;

    free(platforms);
}

#pragma endregion