#define GLFW_EXPOSE_NATIVE_X11
#include <GL/glew.h>            //MUST be before other GL headers
#include <GLFW/glfw3.h>
#include <GLFW/glfw3native.h>   //for accessing X11 display and window handles
#include <X11/Xlib.h>           //for X11 display and window management
#include <X11/Xatom.h>          //for X11 window properties
#include <thread>
#include <iostream>
#include "visualizer.h"

// Global variable definitions
std::atomic<bool> running(true);
const int BUFFER_SIZE = 2048;
std::vector<float> audioBuffer(BUFFER_SIZE, 0.0f);
std::mutex bufferMutex;
int writePos = 0;

int main() {
    glfwInit();
    glfwWindowHint(GLFW_DECORATED, GLFW_FALSE);
    glfwWindowHint(GLFW_TRANSPARENT_FRAMEBUFFER, GLFW_TRUE);
    
    GLFWmonitor* monitor = glfwGetPrimaryMonitor();
    const GLFWvidmode* mode = glfwGetVideoMode(monitor);
    
    GLFWwindow* window = glfwCreateWindow(600, 400, "Borderless", NULL, NULL);
    glfwSetWindowPos(window, (mode->width - 600) / 2, (mode->height - 400) / 2);

    Display* display = glfwGetX11Display();
    Window xwin = glfwGetX11Window(window);

    Atom wmType = XInternAtom(display, "_NET_WM_WINDOW_TYPE", False);
    Atom wmTypeDesktop = XInternAtom(display, "_NET_WM_WINDOW_TYPE_DESKTOP", False);
    XChangeProperty(display, xwin, wmType, XA_ATOM, 32, PropModeReplace, (unsigned char*)&wmTypeDesktop, 1);
    
    Atom wmState = XInternAtom(display, "_NET_WM_STATE", False);
    Atom wmStateBelow = XInternAtom(display, "_NET_WM_STATE_BELOW", False);
    Atom wmStateSticky = XInternAtom(display, "_NET_WM_STATE_STICKY", False);
    Atom wmStateSkipTaskbar = XInternAtom(display, "_NET_WM_STATE_SKIP_TASKBAR", False);
    Atom wmStateSkipPager = XInternAtom(display, "_NET_WM_STATE_SKIP_PAGER", False);
    
    Atom states[] = {wmStateBelow, wmStateSticky, wmStateSkipTaskbar, wmStateSkipPager};
    XChangeProperty(display, xwin, wmState, XA_ATOM, 32, PropModeReplace, (unsigned char*)states, 4);
    
    XLowerWindow(display, xwin);
    XFlush(display);

    std::thread audio(audioThread);
    std::thread render(renderThread, window);
    
    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
    }
    
    running = false;
    audio.join();
    render.join();
    
    glfwTerminate();
    return 0;
}

// g++ main.cpp audioThread.cpp renderThread.cpp -lglfw -lGL -lGLEW -lX11 -lpthread -lpulse-simple -lpulse -o main
