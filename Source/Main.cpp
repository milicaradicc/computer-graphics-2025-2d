#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <cmath>
#include <vector>
#include <string>
#include <map>
#include <random>

#include "../Header/Util.h"
GLFWcursor* cursor;

bool hasStopped = false;
bool inspectorOn = false;
int inspectorEnteredStation = -1;
int peopleOnBus = 0;
int peopleTicketed = 0;
int screenWidth = 800;
int screenHeight = 800;
unsigned busTexture;
unsigned doorOpenedTexture;
unsigned doorClosedTexture;
unsigned inspectorTexture;
unsigned backgroundTexture;
unsigned digitTextures[10];
std::map<char, unsigned> letterTextures;
int const MAX_PEOPLE = 50;
int const MIN_PEOPLE = 0;
double stationArrivalTime = 0.0;
const double STATION_WAIT_TIME = 10.0;

struct Point {
    float x, y;
};

Point stations[10] = {
    {-0.7f, -0.5f},    
    {-0.5f, -0.3f},    
    {-0.3f, 0.1f},     
    {-0.1f, -0.2f},    
    {0.1f, 0.3f},     
    {0.3f, -0.1f},     
    {0.5f, 0.5f},      
    {0.6f, 0.2f},      
    {0.5f, -0.4f},    
    {0.2f, -0.5f}
};

int const NUM_SLICES = 30;
int currentStation = 0;
float t = 0.0f;
float speed = 0.002f;
float stationRadius = 0.04f;
float numberSize = 0.02f;

int ticket_people(int n) {
    if (n <= 0) return 0;
    static std::random_device rd;
    static std::mt19937 gen(rd());
    std::uniform_int_distribution<> distrib(0, n);
    return distrib(gen);
}

// Catmull-Rom spline za autobus
Point catmullRom(Point p0, Point p1, Point p2, Point p3, float t) {
    float t2 = t * t;
    float t3 = t2 * t;
    Point result;
    result.x = 0.5f * ((2.0f * p1.x) +
        (-p0.x + p2.x) * t +
        (2.0f * p0.x - 5.0f * p1.x + 4.0f * p2.x - p3.x) * t2 +
        (-p0.x + 3.0f * p1.x - 3.0f * p2.x + p3.x) * t3);
    result.y = 0.5f * ((2.0f * p1.y) +
        (-p0.y + p2.y) * t +
        (2.0f * p0.y - 5.0f * p1.y + 4.0f * p2.y - p3.y) * t2 +
        (-p0.y + 3.0f * p1.y - 3.0f * p2.y + p3.y) * t3);
    return result;
}

Point getBusPosition() {
    int i0 = (currentStation - 1 + 10) % 10;
    int i1 = currentStation;
    int i2 = (currentStation + 1) % 10;
    int i3 = (currentStation + 2) % 10;
    return catmullRom(stations[i0], stations[i1], stations[i2], stations[i3], t);
}

void updateBus() {
    double currentTime = glfwGetTime();

    if (t >= 1.0f && !hasStopped) {
        hasStopped = true;
        stationArrivalTime = currentTime;
        t = 1.0f; // zadrzi autobus na kraju segmenta

        // da li kontrolor treba da izadje
        if (inspectorOn && inspectorEnteredStation != -1) {
            // kontrolor izlazi na sledecoj stanici nakon ulaska
            int nextStation = (inspectorEnteredStation + 1) % 10;
            if (currentStation == nextStation) {
                inspectorOn = false;
                peopleOnBus--;
                int ticketed = ticket_people(peopleOnBus);
                peopleTicketed += ticketed;
                inspectorEnteredStation = -1;
            }
        }

        return;
    }

    // ako je na stanici, da li je proslo 10 sekundi
    if (hasStopped) {
        if (currentTime - stationArrivalTime >= STATION_WAIT_TIME) {
            // vreme je isteklo, nastavi dalje
            hasStopped = false;
            t = 0.0f;
            currentStation = (currentStation + 1) % 10;
        }
        return; 
    }

    // kretanje izmedju stanica
    t += speed;
}

void drawBus(unsigned int rectShader, unsigned int VAOrect) {
    Point busPos = getBusPosition();
    glUseProgram(rectShader);
    glUniform1f(glGetUniformLocation(rectShader, "uX"), busPos.x);
    glUniform1f(glGetUniformLocation(rectShader, "uY"), busPos.y);
    glUniform1f(glGetUniformLocation(rectShader, "uS"), 0.05f);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, busTexture);
    glUniform1i(glGetUniformLocation(rectShader, "uTex"), 0);
    glBindVertexArray(VAOrect);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
}

void drawInspector(unsigned int rectShader, unsigned int VAOrect) {
    if (!inspectorOn) return;
    glUseProgram(rectShader);
    glUniform1f(glGetUniformLocation(rectShader, "uX"), -0.85f);
    glUniform1f(glGetUniformLocation(rectShader, "uY"), 0.82f);
    glUniform1f(glGetUniformLocation(rectShader, "uS"), 0.18f);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, inspectorTexture);
    glUniform1i(glGetUniformLocation(rectShader, "uTex"), 0);
    glBindVertexArray(VAOrect);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
}

void drawDoor(unsigned int rectShader, unsigned int VAOrect) {
    glUseProgram(rectShader);
    glUniform1f(glGetUniformLocation(rectShader, "uX"), 0.85f);
    glUniform1f(glGetUniformLocation(rectShader, "uY"), -0.82f);
    glUniform1f(glGetUniformLocation(rectShader, "uS"), 0.18f);
    glActiveTexture(GL_TEXTURE0);
    if (hasStopped)
        glBindTexture(GL_TEXTURE_2D, doorOpenedTexture);
    else
        glBindTexture(GL_TEXTURE_2D, doorClosedTexture);
    glUniform1i(glGetUniformLocation(rectShader, "uTex"), 0);
    glBindVertexArray(VAOrect);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
}

void drawPath(unsigned int colorShader, Point* s, int count)
{
    glUseProgram(colorShader);
    glUniform3f(glGetUniformLocation(colorShader, "uColor"), 1.0f, 0.0f, 0.0f);
    glUniform1i(glGetUniformLocation(colorShader, "useOffset"), 0);

    std::vector<float> v;
    int segs = 50;  

    for (int i = 0; i < count; i++)
    {
        int i0 = (i - 1 + count) % count;  
        int i1 = i;                        
        int i2 = (i + 1) % count;          
        int i3 = (i + 2) % count;          

        for (int sgm = 0; sgm <= segs; sgm++)
        {
            float t = (float)sgm / segs;
            Point p = catmullRom(s[i0], s[i1], s[i2], s[i3], t);
            v.push_back(p.x);
            v.push_back(p.y);
        }
    }

    unsigned VAO, VBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, v.size() * sizeof(float), v.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glLineWidth(3.0f);
    glDrawArrays(GL_LINE_STRIP, 0, v.size() / 2);

    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
}


void drawStation(unsigned int colorShader, unsigned int rectShader,
    unsigned int VAOcirc, unsigned int VAOrect,
    Point station, int number) {

    glUseProgram(colorShader);
    glUniform1i(glGetUniformLocation(colorShader, "useOffset"), 1);
    glUniform2f(glGetUniformLocation(colorShader, "uPos"), station.x, station.y);
    glUniform3f(glGetUniformLocation(colorShader, "uColor"), 1.0f, 0.0f, 0.0f);
    glBindVertexArray(VAOcirc);
    glDrawArrays(GL_TRIANGLE_FAN, 0, NUM_SLICES + 2);

    glUseProgram(rectShader);
    glUniform1f(glGetUniformLocation(rectShader, "uX"), station.x);
    glUniform1f(glGetUniformLocation(rectShader, "uY"), station.y);
    glUniform1f(glGetUniformLocation(rectShader, "uS"), numberSize);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, digitTextures[number]);
    glUniform1i(glGetUniformLocation(rectShader, "uTex"), 0);
    glBindVertexArray(VAOrect);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
}

void drawText(const std::string& text, float startX, float startY, float scale,
    unsigned int rectShader, unsigned int VAOrect) {

    float x = startX;
    for (char c : text) {
        if (letterTextures.find(c) == letterTextures.end()) continue;

        glUseProgram(rectShader);
        glUniform1f(glGetUniformLocation(rectShader, "uX"), x);
        glUniform1f(glGetUniformLocation(rectShader, "uY"), startY);
        glUniform1f(glGetUniformLocation(rectShader, "uS"), scale);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, letterTextures[c]);
        glUniform1i(glGetUniformLocation(rectShader, "uTex"), 0);

        glBindVertexArray(VAOrect);
        glDrawArrays(GL_TRIANGLE_FAN, 0, 4);

        x += scale * 1.2f;
    }
}

void drawBackground(unsigned int rectShader, unsigned int VAOrect) {
    glUseProgram(rectShader);
    glUniform1f(glGetUniformLocation(rectShader, "uX"), 0.0f);
    glUniform1f(glGetUniformLocation(rectShader, "uY"), 0.0f);
    glUniform1f(glGetUniformLocation(rectShader, "uS"), 1.0f);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, backgroundTexture);
    glUniform1i(glGetUniformLocation(rectShader, "uTex"), 0);
    glBindVertexArray(VAOrect);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
}

void preprocessTexture(unsigned& texture, const char* filepath) {
    texture = loadImageToTexture(filepath);
    glBindTexture(GL_TEXTURE_2D, texture);
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glBindTexture(GL_TEXTURE_2D, 0);
}

void squish_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if (key == GLFW_KEY_K && action == GLFW_PRESS) {
        if (hasStopped && !inspectorOn) {
            inspectorOn = true;
            peopleOnBus++;
            inspectorEnteredStation = currentStation; // zapamti stanicu ulaska
        }
    }
}

void mouse_callback(GLFWwindow* window, int button, int action, int mods) {
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
        if (peopleOnBus < MAX_PEOPLE && hasStopped)
            peopleOnBus++;
    }
    if (button == GLFW_MOUSE_BUTTON_RIGHT && action == GLFW_PRESS && hasStopped) {
        if (peopleOnBus > MIN_PEOPLE)
            peopleOnBus--;
    }
}

int main() {
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWmonitor* monitor = glfwGetPrimaryMonitor();
    const GLFWvidmode* mode = glfwGetVideoMode(monitor);
    screenWidth = mode->width;
    screenHeight = mode->height;

    GLFWwindow* window = glfwCreateWindow(screenWidth, screenHeight, "Autobuska Simulacija", monitor, NULL);
    if (!window) return -1;
    glfwMakeContextCurrent(window);

    cursor = loadImageToCursor("res/cursor.png");
    glfwSetCursor(window, cursor);

    glfwSetKeyCallback(window, squish_callback);
    glfwSetMouseButtonCallback(window, mouse_callback);

    if (glewInit() != GLEW_OK) return -1;

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glClearColor(0.2f, 0.8f, 0.6f, 1.0f);

    // učitaj teksture
    preprocessTexture(busTexture, "res/bus.png");
    preprocessTexture(inspectorTexture, "res/inspector.png");
    preprocessTexture(backgroundTexture, "res/background.png");
    preprocessTexture(doorClosedTexture, "res/closed.png");
    preprocessTexture(doorOpenedTexture, "res/opened.png");

    // cifre 0–9
    for (int i = 0; i < 10; i++) {
        std::string filepath = "res/" + std::to_string(i) + ".png";
        preprocessTexture(digitTextures[i], filepath.c_str());
        letterTextures['0' + i] = digitTextures[i];
    }

    // slova A–Z
    for (char c = 'A'; c <= 'Z'; c++) {
        std::string filepath = "res/";
        filepath += c;
        filepath += ".png";
        unsigned tex;
        preprocessTexture(tex, filepath.c_str());
        letterTextures[c] = tex;
    }

    {
        unsigned texSlash;
        preprocessTexture(texSlash, "res/slash.png");
        letterTextures['/'] = texSlash;
    }
    {
        unsigned texColon;
        preprocessTexture(texColon, "res/colon.png");
        letterTextures[':'] = texColon;
    }

    unsigned int rectShader = createShader("rect.vert", "rect.frag");
    unsigned int colorShader = createShader("color.vert", "color.frag");

    glUseProgram(rectShader);
    glUniform1i(glGetUniformLocation(rectShader, "uTex"), 0);

    float verticesRect[] = {
         -1.0f, 1.0f, 0.0f, 1.0f,
         -1.0f, -1.0f, 0.0f, 0.0f,
          1.0f, -1.0f, 1.0f, 0.0f,
          1.0f,  1.0f, 1.0f, 1.0f,
    };

    unsigned int VAOrect, VBOrect;
    glGenVertexArrays(1, &VAOrect);
    glGenBuffers(1, &VBOrect);
    glBindVertexArray(VAOrect);
    glBindBuffer(GL_ARRAY_BUFFER, VBOrect);
    glBufferData(GL_ARRAY_BUFFER, sizeof(verticesRect), verticesRect, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    float circleVertices[(NUM_SLICES + 2) * 2];
    circleVertices[0] = 0.0f;
    circleVertices[1] = 0.0f;
    for (int i = 0; i <= NUM_SLICES; i++) {
        float angle = 2.0f * 3.14159f * i / NUM_SLICES;
        circleVertices[(i + 1) * 2] = stationRadius * cos(angle);
        circleVertices[(i + 1) * 2 + 1] = stationRadius * sin(angle);
    }

    unsigned int VAOcirc, VBOcirc;
    glGenVertexArrays(1, &VAOcirc);
    glGenBuffers(1, &VBOcirc);
    glBindVertexArray(VAOcirc);
    glBindBuffer(GL_ARRAY_BUFFER, VBOcirc);
    glBufferData(GL_ARRAY_BUFFER, sizeof(circleVertices), circleVertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    while (!glfwWindowShouldClose(window)) {
        double initFrameTime = glfwGetTime();
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            break;

        glClear(GL_COLOR_BUFFER_BIT);

        drawBackground(rectShader, VAOrect);
        drawPath(colorShader, stations, 10);

        for (int i = 0; i < 10; ++i)
            drawStation(colorShader, rectShader, VAOcirc, VAOrect, stations[i], i);

        drawBus(rectShader, VAOrect);
        drawInspector(rectShader, VAOrect);
        drawDoor(rectShader, VAOrect);

        drawText("MILICA", -0.95f, -0.80f, 0.05f, rectShader, VAOrect);
        drawText("RADIC", -0.95f, -0.87f, 0.05f, rectShader, VAOrect);
        drawText("SV26/2022", -0.95f, -0.94f, 0.05f, rectShader, VAOrect);

        drawText("PEOPLE:" + std::to_string(peopleOnBus), 0.30f, 0.90f, 0.05f, rectShader, VAOrect);
        drawText("TICKETED:" + std::to_string(peopleTicketed), 0.30f, 0.82f, 0.05f, rectShader, VAOrect);
        updateBus();

        glfwSwapBuffers(window);
        glfwPollEvents();

        while (glfwGetTime() - initFrameTime < 1 / 75.0) {}
    }

    glfwTerminate();
    return 0;
}