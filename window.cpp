#define GLFW_EXPOSE_NATIVE_X11
#include <GLFW/glfw3.h>
#include <GLFW/glfw3native.h>
#include <X11/Xlib.h>
#include <X11/Xatom.h>

int main() {
    glfwInit();
    glfwWindowHint(GLFW_DECORATED, GLFW_FALSE);
    
    GLFWmonitor* monitor = glfwGetPrimaryMonitor();
    const GLFWvidmode* mode = glfwGetVideoMode(monitor);
    
    GLFWwindow* window = glfwCreateWindow(mode->width, mode->height, "Borderless", NULL, NULL);
    glfwSetWindowPos(window, 0, 0);

    //X11 Display and Window
    Display* display = glfwGetX11Display(); //connection to the X server
    Window xwin = glfwGetX11Window(window); // Get the X11 window ID

    //what is an atom?
    //In X11, an atom is a unique identifier for a string. 
    //Atoms are used to represent properties, types, and other data in the X Window System. 
    //They allow applications to communicate and share information about windows and their attributes.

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

    glfwMakeContextCurrent(window);
    
    float angle = 0;
    while (!glfwWindowShouldClose(window)) {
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
        glfwPollEvents();
    }
    
    glfwTerminate();
    return 0;
}
