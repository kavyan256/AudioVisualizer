#define GLFW_EXPOSE_NATIVE_X11
#include <GLFW/glfw3.h>
#include <GLFW/glfw3native.h>
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <thread>
#include <atomic>
#include <iostream>

std::atomic<bool> running(true);
std::atomic<float> audioData(0);

void audioThread() {
    while (running) {
        // Simulate audio processing
        audioData = audioData + 0.1f;
        if (audioData > 100) audioData = 0;
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}

void renderThread(GLFWwindow* window) {
    glfwMakeContextCurrent(window);
    float angle = 0;
    
    while (!glfwWindowShouldClose(window) && running) {
        glClear(GL_COLOR_BUFFER_BIT);
        
        glLoadIdentity();
        glRotatef(angle, 0, 0, 1);
        
        glBegin(GL_TRIANGLES);
        glColor3f(1, 0, 0); glVertex2f(0, 0.5);
        glColor3f(0, 1, 0); glVertex2f(-0.5, -0.5);
        glColor3f(0, 0, 1); glVertex2f(0.5, -0.5);
        glEnd();
        
        angle += 1;
        
        glfwSwapBuffers(window);
    }
}

int main() {
    glfwInit();
    glfwWindowHint(GLFW_DECORATED, GLFW_FALSE);
    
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
