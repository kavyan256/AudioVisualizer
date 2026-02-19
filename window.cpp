#define GLFW_EXPOSE_NATIVE_X11
#include <GL/glew.h>            //MUST be before other GL headers
#include <GLFW/glfw3.h>
#include <GLFW/glfw3native.h>   //for accessing X11 display and window handles
#include <X11/Xlib.h>           //for X11 display and window management
#include <X11/Xatom.h>          //for X11 window properties
#include <thread>
#include <atomic>               //for atomic variables
#include <iostream>
#include <fstream>              //for file I/O
#include <sstream>              //for string stream operations
#include <cmath>            

std::atomic<bool> running(true);
std::atomic<float> audioData(0);

// Shader loading

//standard shader pipeline
//load shaders from files, compile into gpu instructions, link, and use in render loop

std::string loadShader(const char* path) { //read shader source code from file
    std::ifstream file(path);               //open file
    std::stringstream buffer;               //read file contents into stringstream
    buffer << file.rdbuf();                 //convert to string
    return buffer.str();                    //return shader source code as string
}

GLuint compileShader(const char* source, GLenum type) {     //compile shader source code into GPU instructions
    GLuint shader = glCreateShader(type);                   //create shader object
    glShaderSource(shader, 1, &source, NULL);               //set shader source code
    glCompileShader(shader);                                //compile shader
    
    int success;                                                        
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);     //check for compilation errors
    if (!success) {
        char log[512];
        glGetShaderInfoLog(shader, 512, NULL, log);         //if compilation failed, print error log
        std::cerr << "Shader compilation failed: " << log << std::endl;
    }
    return shader;
}

GLuint createShaderProgram(const char* vertPath, const char* fragPath) {        //create shader program by loading, compiling, and linking vertex and fragment shaders
    std::string vertCode = loadShader(vertPath);                                //load vertex shader source code
    std::string fragCode = loadShader(fragPath);                                //load fragment shader source code

    //vertex vs fragment shader
    //vertex shaders process each vertex, applying transformations and passing data to fragment shader(geometry)
    //fragment shaders process each pixel, determining final color(appearance)
    
    GLuint vertShader = compileShader(vertCode.c_str(), GL_VERTEX_SHADER);      //compile vertex shader
    GLuint fragShader = compileShader(fragCode.c_str(), GL_FRAGMENT_SHADER);    //compile fragment shader
    
    GLuint program = glCreateProgram();                           //create shader program object
    glAttachShader(program, vertShader);                          //attach vertex shader to program
    glAttachShader(program, fragShader);                          //attach fragment shader to program
    glLinkProgram(program);                                       //link shaders into final program               
    
    int success;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success) {
        char log[512];
        glGetProgramInfoLog(program, 512, NULL, log);
        std::cerr << "Program linking failed: " << log << std::endl;
    }
    
    glDeleteShader(vertShader);
    glDeleteShader(fragShader);
    return program;
}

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
    glewInit();                 //initialize GLEW to load OpenGL function pointers
    
    // Triangle vertices with colors
    float vertices[] = {
         0.0f,  0.5f, 0.0f,  1.0f, 0.0f, 0.0f,  // top, red
        -0.5f, -0.5f, 0.0f,  0.0f, 1.0f, 0.0f,  // bottom left, green
         0.5f, -0.5f, 0.0f,  0.0f, 0.0f, 1.0f   // bottom right, blue
    };
    
    GLuint VAO, VBO;                            //vertex array object and vertex buffer object
    glGenVertexArrays(1, &VAO);                 //generate vertex array object
    glGenBuffers(1, &VBO);                      //generate vertex buffer object
    
    glBindVertexArray(VAO);                                                              //bind vertex array object
    glBindBuffer(GL_ARRAY_BUFFER, VBO);                                                  //bind vertex buffer object
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);           //upload vertex data to GPU
    
    // Position attribute
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);        //set vertex attribute pointer for position data
    glEnableVertexAttribArray(0);                                                        //enable vertex attribute array for position data
    // Color attribute
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));    //set vertex attribute pointer for color data
    glEnableVertexAttribArray(1);                                                                      //enable vertex attribute array for color data
    
    GLuint shader = createShaderProgram("shaders/vertex.glsl", "shaders/fragment.glsl"); //create shader program from vertex and fragment shader files
    
    float angle = 0;
    float lastTime = glfwGetTime();          //track time for animation
    
    while (!glfwWindowShouldClose(window) && running) {
        float currentTime = glfwGetTime();
        float deltaTime = currentTime - lastTime;
        lastTime = currentTime;
        
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        
        glUseProgram(shader);
        
        // Create transformation matrices
        float model[16] = {
            cosf(angle), -sinf(angle), 0, 0,
            sinf(angle),  cosf(angle), 0, 0,
            0, 0, 1, 0,
            0, 0, 0, 1
        };
        float view[16] = {1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
        float projection[16] = {1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
        
        glUniformMatrix4fv(glGetUniformLocation(shader, "model"), 1, GL_FALSE, model);              //set model transformation matrix in shader
        glUniformMatrix4fv(glGetUniformLocation(shader, "view"), 1, GL_FALSE, view);                //set view transformation matrix in shader
        glUniformMatrix4fv(glGetUniformLocation(shader, "projection"), 1, GL_FALSE, projection);    //set projection transformation matrix in shader
        
        glBindVertexArray(VAO);                     //bind vertex array object for drawing
        glDrawArrays(GL_TRIANGLES, 0, 3);           //draw triangle using vertex data
        
        angle += deltaTime * 2.0f;              //increment rotation angle based on time for smooth animation
        
        glfwSwapBuffers(window);
    }
    
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteProgram(shader);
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
