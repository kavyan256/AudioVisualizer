#ifndef VISUALIZER_H
#define VISUALIZER_H

#include <GLFW/glfw3.h>
#include <atomic>
#include <vector>
#include <mutex>

// Global variables
extern std::atomic<bool> running;
extern const int BUFFER_SIZE;
extern std::vector<float> audioBuffer;
extern std::mutex bufferMutex;
extern int writePos;

// Function declarations
void audioThread();
void renderThread(GLFWwindow* window);

#endif // VISUALIZER_H
