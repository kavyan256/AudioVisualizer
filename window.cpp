#include <GLFW/glfw3.h>

int main() {
    glfwInit();
    glfwWindowHint(GLFW_DECORATED, GLFW_FALSE);
    
    GLFWmonitor* monitor = glfwGetPrimaryMonitor();
    const GLFWvidmode* mode = glfwGetVideoMode(monitor);
    
    GLFWwindow* window = glfwCreateWindow(mode->width, mode->height, "Borderless", NULL, NULL);
    glfwSetWindowPos(window, 0, 0);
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
