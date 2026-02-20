#include <GL/glew.h>            //MUST be before other GL headers
#include <GLFW/glfw3.h>
#include <iostream>
#include <fstream>              //for file I/O
#include <sstream>              //for string stream operations
#include <cmath>
#include "visualizer.h"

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

void renderThread(GLFWwindow* window) {
    glfwMakeContextCurrent(window);
    glewInit();                 //initialize GLEW to load OpenGL function pointers
    
    //enable blending for transparency and set clear color to transparent black
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);  //transparent background
    
        // Simple visualizer: animated line strip (no audio input)
        const int POINTS = 256;
        std::vector<float> vertices(POINTS * 6, 0.0f); // pos(3) + color(3)
    
    GLuint VAO, VBO;                            //vertex array object and vertex buffer object
    glGenVertexArrays(1, &VAO);                 //generate vertex array object
    glGenBuffers(1, &VBO);                      //generate vertex buffer object
    
    glBindVertexArray(VAO);                                                              //bind vertex array object
    glBindBuffer(GL_ARRAY_BUFFER, VBO);                                                  //bind vertex buffer object
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_DYNAMIC_DRAW);           //upload vertex data to GPU
    
    // Position attribute
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);        //set vertex attribute pointer for position data
    glEnableVertexAttribArray(0);                                                        //enable vertex attribute array for position data
    // Color attribute
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));    //set vertex attribute pointer for color data
    glEnableVertexAttribArray(1);                                                                      //enable vertex attribute array for color data
    
    GLuint shader = createShaderProgram("shaders/vertex.glsl", "shaders/fragment.glsl"); //create shader program from vertex and fragment shader files
    
    float phase = 0.0f;                      //phase for animating the waveform
    float lastTime = glfwGetTime();          //track time for animation
    int frameCount = 0;
    float fpsTimer = 0.0f;
    
    while (!glfwWindowShouldClose(window) && running) {
        float currentTime = glfwGetTime();
        float deltaTime = currentTime - lastTime;
        lastTime = currentTime;
        
        // FPS counter
        frameCount++;
        fpsTimer += deltaTime;
        if (fpsTimer >= 1.0f) {
            std::cout << "FPS: " << frameCount << " | Frame time: " << (1000.0f / frameCount) << "ms" << std::endl;
            frameCount = 0;
            fpsTimer = 0.0f;
        }
        
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        
        glUseProgram(shader);
        
        // Create transformation matrices (no rotation)
        float model[16] = {1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};         //identity model matrix (no transformations)
        float view[16] = {1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};          //identity view matrix (no camera transformations)
        float projection[16] = {1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};    //identity projection matrix (no perspective, orthographic)
        
        glUniformMatrix4fv(glGetUniformLocation(shader, "model"), 1, GL_FALSE, model);              //set model transformation matrix in shader
        glUniformMatrix4fv(glGetUniformLocation(shader, "view"), 1, GL_FALSE, view);                //set view transformation matrix in shader
        glUniformMatrix4fv(glGetUniformLocation(shader, "projection"), 1, GL_FALSE, projection);    //set projection transformation matrix in shader
        
        // Build a simple waveform-like line using a sine wave
        for (int i = 0; i < POINTS; i++) {
            float x = (static_cast<float>(i) / (POINTS - 1)) * 2.0f - 1.0f;
            float y = 0.25f * sinf((x * 6.2831853f) + phase);
            int base = i * 6;
            vertices[base + 0] = x;
            vertices[base + 1] = y;
            vertices[base + 2] = 0.0f;
            // simple color gradient
            vertices[base + 3] = 0.2f + 0.8f * (static_cast<float>(i) / (POINTS - 1));
            vertices[base + 4] = 0.6f;
            vertices[base + 5] = 1.0f;
        }

        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferSubData(GL_ARRAY_BUFFER, 0, vertices.size() * sizeof(float), vertices.data());

        glBindVertexArray(VAO);                     //bind vertex array object for drawing
        glDrawArrays(GL_LINE_STRIP, 0, POINTS);     //draw line strip visualizer
        
        phase += deltaTime * 2.0f;              //increment phase for animation
        
        glfwSwapBuffers(window);
    }
    
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteProgram(shader);
}
