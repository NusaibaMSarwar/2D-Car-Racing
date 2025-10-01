#include <GL/glut.h>
#include <stdlib.h>
#include <stdio.h>
#include <iostream>
#include <string>
#include <vector>
#include <ctime>
#include <cmath>
#include <algorithm>

using namespace std;

// Game States
#define MENU_STATE 0
#define PLAYING_STATE 1
#define CAR_SELECT_STATE 2
#define GAME_OVER_STATE 3
#define LEVEL_COMPLETE_STATE 4
int gameState = MENU_STATE;

//Game Speed and Controls
const int frameRate = 60;
float baseCarSpeed = 1.5f;    // Base speed for level 1 (slower)
float carSpeed = 1.5f;        // Current level speed
float playerSpeed = 1.5f;     // Current player speed
const float MIN_SPEED = 0.5f; // Minimum speed
const float MAX_SPEED = 4.0f; // Maximum speed
const float SPEED_INCREMENT = 0.05f; // More responsive speed changes

int level = 0;
int lives = 3;
int coinsCollected = 0;
int racePoints = 0;  // Points for overtaking cars
int levelTarget = 50; // Points needed to complete level
bool crashEffect = false;
int crashTimer = 0;
float distanceTraveled = 0.0f;

// Animation variables for UI
float menuAnimationTime = 0.0f;
float uiAnimationTime = 0.0f;
float pulseEffect = 0.0f;

//Track Selection
int currentTrack = 0;
const int TRACK_COUNT = 3;

//Car Selection
int selectedCar = 0;
const int CAR_COUNT = 4;

//For move track
float roadDivTop = 0;
float roadDivMdl = 0;
float roadDivBtm = 0;

//For Car Left / RIGHT
int lrIndex = 0;

// Car spawn management
int carSpawnTimer = 0;
const int CAR_SPAWN_INTERVAL = 45; // Spawn every 45 frames (0.75 seconds at 60fps)

// Opponent cars
struct OpponentCar {
    float x, y;
    float speed;
    int carType;
    bool active;
    bool overtaken; // Track if this car has been overtaken
    int id; // Unique identifier
    int lane; // Track which lane the car is in
};
vector<OpponentCar> opponents; //store
int nextCarId = 0;

// Lane system for better car placement
const float LANE_POSITIONS[3] = {30.0f, 48.0f, 66.0f}; // Left, Center, Right lanes
const int LANE_COUNT = 3;

// Obstacles (keep for variety)
struct Obstacle {
    float x, y;
    int type; // 0=rock, 1=oil, 2=cone
    bool active;
};
vector<Obstacle> obstacles;

// Coins (optional collectibles)
struct Coin {
    float x, y;
    bool active;
};
vector<Coin> coins;

// Particles for effects
struct Particle {
    float x, y;
    float vx, vy;
    float life;
    float size;
    float r, g, b; // Color
};
vector<Particle> particles;

// For Display TEXT
const void* font1 = GLUT_BITMAP_TIMES_ROMAN_24;
const void* font2 = GLUT_BITMAP_HELVETICA_18;
const void* font3 = GLUT_BITMAP_8_BY_13;

// Car properties with enhanced stats
struct CarProperties {
    float r, g, b;
    float speedModifier;
    float acceleration;
    float handling;
    int unlockLevel;
    string name;
    string description;
};
CarProperties carProps[CAR_COUNT] = {
    {0.678, 1.000, 0.184, 1.0, 0.8, 0.7, 0, "Green Cruiser", "Reliable starter car"},
    {0.000, 0.749, 1.000, 1.2, 1.0, 0.9, 1, "Blue Racer", "Balanced performance"},
    {1.000, 0.843, 0.000, 1.4, 1.3, 0.6, 2, "Yellow Speedster", "High speed machine"},
    {1.000, 0.078, 0.576, 1.6, 1.1, 1.0, 3, "Pink Lightning", "Ultimate racing beast"}
};

// Track properties
struct TrackProperties {
    float roadR, roadG, roadB;
    float terrainR, terrainG, terrainB;
    string name;
};
TrackProperties trackProps[TRACK_COUNT] = {
    {0.412, 0.412, 0.412, 0.000, 0.350, 0.000, "Forest Highway"},
    {0.2, 0.2, 0.2, 0.6, 0.3, 0.1, "Desert Road"},
    {0.3, 0.3, 0.3, 0.1, 0.1, 0.3, "Night Expressway"}
};

char s[30];
void renderBitmapString(float x, float y, void *font, const char *string) {
    const char *c;
    glRasterPos2f(x, y);
    for (c = string; *c != '\0'; c++) {
        glutBitmapCharacter(font, *c);
    }
}

// Enhanced gradient background function
void drawGradientQuad(float x1, float y1, float x2, float y2,
                     float r1, float g1, float b1, float r2, float g2, float b2) {
    glBegin(GL_QUADS);
    glColor3f(r1, g1, b1);
    glVertex2f(x1, y1);
    glVertex2f(x2, y1);
    glColor3f(r2, g2, b2);
    glVertex2f(x2, y2);
    glVertex2f(x1, y2);
    glEnd();
}

// Realistic car drawing function
void drawCarDetailed(int carType, float x, float y, float scale = 1.0f, bool isPlayer = false, bool crashed = false) {
    glPushMatrix();
    glTranslatef(x, y, 0);
    glScalef(scale, scale, 1.0f);

    // Car body color
    if (crashed) {
        glColor3f(0.8, 0.2, 0.2);
    } else {
        glColor3f(carProps[carType].r, carProps[carType].g, carProps[carType].b);
    }

    // Draw realistic car shapes based on type
    switch(carType) {
        case 0: // Green Cruiser - SUV style
            // Main body
            glBegin(GL_POLYGON);
            glVertex2f(-1.5, -3);
            glVertex2f(5.5, -3);
            glVertex2f(5.5, 3);
            glVertex2f(4, 5);
            glVertex2f(0, 5);
            glVertex2f(-1.5, 3);
            glEnd();

            // Hood
            glColor3f(carProps[carType].r * 0.8, carProps[carType].g * 0.8, carProps[carType].b * 0.8);
            glBegin(GL_POLYGON);
            glVertex2f(-1, -3);
            glVertex2f(5, -3);
            glVertex2f(4.5, -1);
            glVertex2f(-0.5, -1);
            glEnd();
            break;

        case 1: // Blue Racer - Sports car
            // Main body - sleek and low
            glBegin(GL_POLYGON);
            glVertex2f(-1, -3.5);
            glVertex2f(5, -3.5);
            glVertex2f(5, 2);
            glVertex2f(3.5, 4.5);
            glVertex2f(0.5, 4.5);
            glVertex2f(-1, 2);
            glEnd();

            // Spoiler
            glColor3f(0.1, 0.1, 0.1);
            glBegin(GL_POLYGON);
            glVertex2f(0, 4.5);
            glVertex2f(4, 4.5);
            glVertex2f(4, 5.5);
            glVertex2f(0, 5.5);
            glEnd();
            break;

        case 2: // Yellow Speedster - Formula car
            // Main body - very low and wide
            glColor3f(carProps[carType].r, carProps[carType].g, carProps[carType].b);
            glBegin(GL_POLYGON);
            glVertex2f(-2, -4);
            glVertex2f(6, -4);
            glVertex2f(5.5, 1);
            glVertex2f(3, 3.5);
            glVertex2f(1, 3.5);
            glVertex2f(-1.5, 1);
            glEnd();

            // Front wing
            glColor3f(0.2, 0.2, 0.2);
            glBegin(GL_POLYGON);
            glVertex2f(-2.5, -4);
            glVertex2f(6.5, -4);
            glVertex2f(6, -3);
            glVertex2f(-2, -3);
            glEnd();
            break;

        case 3: // Pink Lightning - Supercar
            // Main body - aggressive angles
            glBegin(GL_POLYGON);
            glVertex2f(-1.2, -3.8);
            glVertex2f(5.2, -3.8);
            glVertex2f(5.2, 1.5);
            glVertex2f(4.2, 4.8);
            glVertex2f(-0.2, 4.8);
            glVertex2f(-1.2, 1.5);
            glEnd();

            // Side vents
            glColor3f(0.1, 0.1, 0.1);
            glBegin(GL_POLYGON);
            glVertex2f(3.5, 0);
            glVertex2f(4.5, 0);
            glVertex2f(4.2, 1.5);
            glVertex2f(3.8, 1.5);
            glEnd();
            break;
    }

    // Windshield - different for each car type
    if (crashed) {
        glColor3f(0.4, 0.4, 0.6);
    } else {
        glColor3f(0.6, 0.8, 1.0);
    }

    switch(carType) {
        case 0: // SUV windshield
            glBegin(GL_POLYGON);
            glVertex2f(-0.5, 1);
            glVertex2f(4.5, 1);
            glVertex2f(3.5, 3.5);
            glVertex2f(0.5, 3.5);
            glEnd();
            break;
        case 1: // Sports car windshield
            glBegin(GL_POLYGON);
            glVertex2f(-0.2, 0.5);
            glVertex2f(4.2, 0.5);
            glVertex2f(3.2, 3);
            glVertex2f(0.8, 3);
            glEnd();
            break;
        case 2: // Formula car cockpit
            glBegin(GL_POLYGON);
            glVertex2f(1, 1);
            glVertex2f(3, 1);
            glVertex2f(2.5, 2.5);
            glVertex2f(1.5, 2.5);
            glEnd();
            break;
        case 3: // Supercar windshield
            glBegin(GL_POLYGON);
            glVertex2f(-0.8, 0.8);
            glVertex2f(4.8, 0.8);
            glVertex2f(3.8, 3.8);
            glVertex2f(0.2, 3.8);
            glEnd();
            break;
    }

    // Wheels - realistic and proportional
    glColor3f(0.1, 0.1, 0.1);
    float wheelSize = (carType == 2) ? 0.8f : 0.6f; // Formula car has bigger wheels

    // Front wheels
    glBegin(GL_POLYGON);
    for(int i = 0; i < 12; i++) {
        float angle = i * 3.14159 * 2 / 12;
        glVertex2f(-2 + cos(angle) * wheelSize, -2.5 + sin(angle) * wheelSize);
    }
    glEnd();
    glBegin(GL_POLYGON);
    for(int i = 0; i < 12; i++) {
        float angle = i * 3.14159 * 2 / 12;
        glVertex2f(6 + cos(angle) * wheelSize, -2.5 + sin(angle) * wheelSize);
    }
    glEnd();

    // Rear wheels
    glBegin(GL_POLYGON);
    for(int i = 0; i < 12; i++) {
        float angle = i * 3.14159 * 2 / 12;
        glVertex2f(-2 + cos(angle) * wheelSize, 2.5 + sin(angle) * wheelSize);
    }
    glEnd();
    glBegin(GL_POLYGON);
    for(int i = 0; i < 12; i++) {
        float angle = i * 3.14159 * 2 / 12;
        glVertex2f(6 + cos(angle) * wheelSize, 2.5 + sin(angle) * wheelSize);
    }
    glEnd();

    // Wheel rims
    glColor3f(0.7, 0.7, 0.7);
    float rimSize = wheelSize * 0.5f;
    // Front rims
    glBegin(GL_POLYGON);
    for(int i = 0; i < 8; i++) {
        float angle = i * 3.14159 * 2 / 8;
        glVertex2f(-2 + cos(angle) * rimSize, -2.5 + sin(angle) * rimSize);
    }
    glEnd();
    glBegin(GL_POLYGON);
    for(int i = 0; i < 8; i++) {
        float angle = i * 3.14159 * 2 / 8;
        glVertex2f(6 + cos(angle) * rimSize, -2.5 + sin(angle) * rimSize);
    }
    glEnd();
    // Rear rims
    glBegin(GL_POLYGON);
    for(int i = 0; i < 8; i++) {
        float angle = i * 3.14159 * 2 / 8;
        glVertex2f(-2 + cos(angle) * rimSize, 2.5 + sin(angle) * rimSize);
    }
    glEnd();
    glBegin(GL_POLYGON);
    for(int i = 0; i < 8; i++) {
        float angle = i * 3.14159 * 2 / 8;
        glVertex2f(6 + cos(angle) * rimSize, 2.5 + sin(angle) * rimSize);
    }
    glEnd();

    // Car-specific details
    switch(carType) {
        case 0: // SUV details
            // Roof rack
            glColor3f(0.3, 0.3, 0.3);
            glBegin(GL_QUADS);
            glVertex2f(0, 4);
            glVertex2f(4, 4);
            glVertex2f(4, 4.5);
            glVertex2f(0, 4.5);
            glEnd();
            break;

        case 1: // Sports car racing stripes
            glColor3f(1.0, 1.0, 1.0);
            glBegin(GL_QUADS);
            glVertex2f(1.5, -3.5);
            glVertex2f(2.5, -3.5);
            glVertex2f(2.2, 4.5);
            glVertex2f(1.8, 4.5);
            glEnd();
            break;

        case 2: // Formula car details
            // Roll cage
            glColor3f(0.8, 0.8, 0.8);
            glBegin(GL_LINE_STRIP);
            glVertex2f(1, 2.5);
            glVertex2f(1.5, 3.5);
            glVertex2f(2.5, 3.5);
            glVertex2f(3, 2.5);
            glEnd();
            break;

        case 3: // Supercar details
            // Side air intakes
            glColor3f(0.1, 0.1, 0.1);
            glBegin(GL_POLYGON);
            glVertex2f(-1, 0);
            glVertex2f(0, 0);
            glVertex2f(0, 1.5);
            glVertex2f(-1, 1);
            glEnd();
            glBegin(GL_POLYGON);
            glVertex2f(4, 0);
            glVertex2f(5, 0);
            glVertex2f(5, 1);
            glVertex2f(4, 1.5);
            glEnd();
            break;
    }

    // Headlights
    glColor3f(1.0, 1.0, 0.9);
    glBegin(GL_POLYGON);
    for(int i = 0; i < 8; i++) {
        float angle = i * 3.14159 * 2 / 8;
        glVertex2f(-0.5 + cos(angle) * 0.3, -2.8 + sin(angle) * 0.3);
    }
    glEnd();
    glBegin(GL_POLYGON);
    for(int i = 0; i < 8; i++) {
        float angle = i * 3.14159 * 2 / 8;
        glVertex2f(4.5 + cos(angle) * 0.3, -2.8 + sin(angle) * 0.3);
    }
    glEnd();

    // Taillights
    glColor3f(1.0, 0.2, 0.2);
    glBegin(GL_POLYGON);
    for(int i = 0; i < 6; i++) {
        float angle = i * 3.14159 * 2 / 6;
        glVertex2f(-0.5 + cos(angle) * 0.2, 3.8 + sin(angle) * 0.2);
    }
    glEnd();
    glBegin(GL_POLYGON);
    for(int i = 0; i < 6; i++) {
        float angle = i * 3.14159 * 2 / 6;
        glVertex2f(4.5 + cos(angle) * 0.2, 3.8 + sin(angle) * 0.2);
    }
    glEnd();

    // Player car exhaust effects
    if (isPlayer && !crashed && playerSpeed > 1.0f) {
        int smokeCount = (int)(playerSpeed * 2);
        for (int i = 0; i < smokeCount; i++) {
            float size = 0.2 + (rand() % 8) * 0.03;
            float alpha = 0.2 + (rand() % 6) * 0.05;
            float offset = (rand() % 20 - 10) * 0.1;
            glColor4f(0.6, 0.6, 0.7, alpha);
            glBegin(GL_POLYGON);
            for(int j = 0; j < 6; j++) {
                float angle = j * 3.14159 * 2 / 6;
                glVertex2f(2 + offset + cos(angle)*size, -4.5 + sin(angle)*size);
            }
            glEnd();
        }
    }

    glPopMatrix();
}

// Update the regular drawCar function to use the new detailed version
void drawCar(int carType, float x, float y, bool isPlayer = false, bool crashed = false) {
    drawCarDetailed(carType, x, y, 1.0f, isPlayer, crashed);
}

// Animated star field for backgrounds
void drawStarField() {
    glColor3f(1.0, 1.0, 1.0);
    for (int i = 0; i < 50; i++) {
        float starX = (i * 17 + (int)(uiAnimationTime * 10)) % 100;
        float starY = (i * 23 + (int)(uiAnimationTime * 5)) % 100;
        float twinkle = 0.5 + 0.5 * sin(uiAnimationTime * 5 + i);

        glColor3f(twinkle, twinkle, twinkle);
        glPointSize(1 + (i % 3));
        glBegin(GL_POINTS);
        glVertex2f(starX, starY);
        glEnd();
    }
    glPointSize(1.0);
}

// Enhanced menu with animations and gradients
void drawStartMenu() {
    // Animated gradient background
    float r1 = 0.1 + 0.1 * sin(menuAnimationTime * 0.5);
    float g1 = 0.2 + 0.1 * sin(menuAnimationTime * 0.7);
    float b1 = 0.4 + 0.1 * sin(menuAnimationTime * 0.3);

    drawGradientQuad(0, 0, 100, 100, r1, g1, b1, r1*0.5, g1*0.5, b1*0.5);

    // Animated star field
    drawStarField();

    // Animated title with glow effect
    float titlePulse = 1.0 + 0.3 * sin(menuAnimationTime * 2);

    // Title shadow/glow
    // Main title
    glColor3f(titlePulse, titlePulse, 0.2);
    renderBitmapString(40, 82, (void *)font1, "2D CAR RACING");
    glColor3f(titlePulse, 1.0, 0.2);
    renderBitmapString(45, 78, (void *)font1, "CHAMPIONSHIP");

    // Fixed animated cars racing across screen
    for (int i = 0; i < CAR_COUNT; i++) {
        // Each car follows a smooth path across the screen
        float baseX = (menuAnimationTime * 15) + (i * 25); // Consistent movement speed
        float carX = fmod(baseX, 120) - 10; // Keep cars cycling across screen
        float carY = 65 - i * 1.5; // Staggered vertically

        // Add slight vertical wave motion for more dynamic feel
        float waveY = carY + 1 * sin(menuAnimationTime * 2 + i * 1.5);

        // Only draw if car is within visible area
        if (carX > -15 && carX < 115) {
            drawCarDetailed(i, carX, waveY, 0.8f);
        }
    }

    // Stylized menu panel with glass effect
    glColor4f(0.0, 0.1, 0.3, 0.8);
    glBegin(GL_POLYGON);
    glVertex2f(10, 15);
    glVertex2f(90, 15);
    glVertex2f(90, 55);
    glVertex2f(10, 55);
    glEnd();

    // Menu panel border
    glColor3f(0.2, 0.5, 1.0);
    glLineWidth(2.0);
    glBegin(GL_LINE_LOOP);
    glVertex2f(10, 15);
    glVertex2f(90, 15);
    glVertex2f(90, 55);
    glVertex2f(10, 55);
    glEnd();
    glLineWidth(1.0);

    // Menu title
    glColor3f(1.0, 1.0, 1.0);
    renderBitmapString(42, 50, (void *)font2, "MAIN MENU");

    // Animated menu options with pulse effect
    float optionPulse = 0.8 + 0.2 * sin(pulseEffect * 4);

    glColor3f(0.2, optionPulse, 0.2);
    renderBitmapString(18, 44, (void *)font2, "► SPACE - Start Your Engine!");

    glColor3f(optionPulse, 0.8, 1.0);
    renderBitmapString(18, 39, (void *)font2, "► C - Choose Your Ride");

    glColor3f(1.0, 0.6, optionPulse);
    renderBitmapString(18, 34, (void *)font2, "► ESC - Exit Game");

    // Game info panel
    glColor3f(1.0, 1.0, 0.8);
    renderBitmapString(19, 28, (void *)font2, "RACING RULES:");
    glColor3f(0.9, 0.9, 0.9);
    renderBitmapString(18, 24, (void *)font3, "• Overtake opponents: +10 points each");
    renderBitmapString(18, 21, (void *)font3, "• Collect golden coins: +5 bonus points");
    renderBitmapString(18, 18, (void *)font3, "• Avoid crashes - you have 3 lives per level");

    // Bottom decoration
    glColor3f(1.0, 0.5, 0.0);
    for (int i = 0; i < 20; i++) {
        float flameX = i * 5 + 2 * sin(menuAnimationTime * 3 + i);
        float flameHeight = 3 + 2 * sin(menuAnimationTime * 4 + i * 0.5);
        glBegin(GL_TRIANGLES);
        glVertex2f(flameX, 10);
        glVertex2f(flameX + 1, 10 + flameHeight);
        glVertex2f(flameX + 2, 10);
        glEnd();
    }
}
void drawStatBar(float x, float y, float width, float height, float value, float maxValue, float r, float g, float b, const char* label) {
    // Background bar
    glColor3f(0.3, 0.3, 0.3);
    glBegin(GL_QUADS);
    glVertex2f(x, y);
    glVertex2f(x + width, y);
    glVertex2f(x + width, y + height);
    glVertex2f(x, y + height);
    glEnd();

    // Filled portion
    float fillWidth = (value / maxValue) * width;
    glColor3f(r, g, b);
    glBegin(GL_QUADS);
    glVertex2f(x, y);
    glVertex2f(x + fillWidth, y);
    glVertex2f(x + fillWidth, y + height);
    glVertex2f(x, y + height);
    glEnd();

    // Border
    glColor3f(1.0, 1.0, 1.0);
    glBegin(GL_LINE_LOOP);
    glVertex2f(x, y);
    glVertex2f(x + width, y);
    glVertex2f(x + width, y + height);
    glVertex2f(x, y + height);
    glEnd();

    // Label
    glColor3f(1.0, 1.0, 1.0);
    renderBitmapString(x, y - 3, (void *)font3, label);
}
// Enhanced car selection with 3D-like effects
void drawCarSelection() {
    // Gradient background
    drawGradientQuad(0, 0, 100, 100, 0.1, 0.1, 0.2, 0.0, 0.05, 0.15);

    // Animated grid pattern
    glColor3f(0.2, 0.3, 0.5);
    glLineWidth(1.0);
    for (int i = 0; i < 10; i++) {
        float alpha = 0.3 + 0.2 * sin(uiAnimationTime * 2 + i);
        glColor3f(alpha, alpha, alpha * 1.5);
        glBegin(GL_LINES);
        glVertex2f(i * 10, 0);
        glVertex2f(i * 10, 100);
        glVertex2f(0, i * 10);
        glVertex2f(100, i * 10);
        glEnd();
    }

    glColor3f(1.0, 1.0, 1.0);
    renderBitmapString(40, 90, (void *)font1, "GARAGE SELECTION");

    // Car display with proper alignment
    float carStartX = 10;
    float carY = 60;
    float carSpacing = 18;

    for (int i = 0; i < CAR_COUNT; i++) {
        float carX = carStartX + i * carSpacing;
        bool isUnlocked = level >= carProps[i].unlockLevel;
        bool isSelected = (i == selectedCar);

        // Platform shadow
        glColor3f(0.1, 0.1, 0.1);
        glBegin(GL_POLYGON);
        glVertex2f(carX - 0.5, carY - 6);  // Adjusted shadow
        glVertex2f(carX + 14.5, carY - 6);
        glVertex2f(carX + 15, carY + 13);
        glVertex2f(carX + 0.5, carY + 13);
        glEnd();

        // Main platform
        if (isSelected) {
            float selectPulse = 1.0 + 0.3 * sin(pulseEffect * 6);
            glColor3f(selectPulse, 0.8, 0.0);
        }
        else if (isUnlocked) {
            glColor3f(0.3, 0.4, 0.6);
        }
        else {
            glColor3f(0.2, 0.2, 0.2);
        }

        glBegin(GL_POLYGON);
        glVertex2f(carX - 1, carY - 5);  // Reduced platform size
        glVertex2f(carX + 14, carY - 5);
        glVertex2f(carX + 14, carY + 12);
        glVertex2f(carX - 1, carY + 12);
        glEnd();

        // Platform highlight
        glColor3f(1.0, 1.0, 1.0);
        glBegin(GL_LINES);
        glVertex2f(carX - 1, carY + 12);  // Adjusted highlight
        glVertex2f(carX + 14, carY + 12);
        glVertex2f(carX - 1, carY + 12);
        glVertex2f(carX - 1, carY - 5);
        glEnd();
        if (isUnlocked) {
            float bounceY = isSelected ? 1.0 * sin(uiAnimationTime * 8) : 0;
            drawCarDetailed(i, carX + 6.5, carY + 3 + bounceY, 0.8f);  // Better centering

    // Car name centered below platform
            glColor3f(1.0, 1.0, 1.0);
    // Better text centering calculation
            int nameLength = carProps[i].name.length();
            float textOffset = nameLength * 0.6; // More accurate character width
            renderBitmapString(carX + 6.5 - textOffset, carY - 12, (void *)font3, carProps[i].name.c_str());
        }
        else {
    // Locked car silhouette centered on platform
            glColor3f(0.3, 0.3, 0.3);
            glBegin(GL_POLYGON);
            glVertex2f(carX + 4.5, carY);
            glVertex2f(carX + 4.5, carY + 7);
            glVertex2f(carX + 6.5, carY + 9);
            glVertex2f(carX + 8.5, carY + 7);
            glVertex2f(carX + 8.5, carY);
            glEnd();

    // Lock icon centered
            glColor3f(0.8, 0.2, 0.2);
            glBegin(GL_QUADS);
            glVertex2f(carX + 5.5, carY + 2);
            glVertex2f(carX + 7.5, carY + 2);
            glVertex2f(carX + 7.5, carY + 4);
            glVertex2f(carX + 5.5, carY + 4);
            glEnd();
            glBegin(GL_LINE_LOOP);
            glVertex2f(carX + 5.8, carY + 4);
            glVertex2f(carX + 5.8, carY + 5);
            glVertex2f(carX + 7.2, carY + 5);
            glVertex2f(carX + 7.2, carY + 4);
            glEnd();

    // Unlock level text centered
            char unlockText[30];
            sprintf(unlockText, "Level %d", carProps[i].unlockLevel + 1);
            glColor3f(1.0, 0.4, 0.4);
            int unlockTextLength = strlen(unlockText);
            float unlockTextOffset = unlockTextLength * 0.6;
            renderBitmapString(carX + 6.5 - unlockTextOffset, carY - 12, (void *)font3, unlockText);
        }
    }

    // Car details panel - better positioned
    if (level >= carProps[selectedCar].unlockLevel) {
        glColor4f(0.1, 0.1, 0.4, 0.9);
        glBegin(GL_POLYGON);
        glVertex2f(82, 15);
        glVertex2f(99, 15);
        glVertex2f(99, 78);
        glVertex2f(82, 78);
        glEnd();

        glColor3f(0.4, 0.6, 1.0);
        glLineWidth(2.0);
        glBegin(GL_LINE_LOOP);
        glVertex2f(82, 15);
        glVertex2f(99, 15);
        glVertex2f(99, 78);
        glVertex2f(82, 78);
        glEnd();
        glLineWidth(1.0);

        // Large car preview centered
        float rotationOffset = 2 * sin(uiAnimationTime * 3);
        glPushMatrix();
        glTranslatef(90.5, 65, 0);
        glRotatef(rotationOffset, 0, 0, 1);
        drawCarDetailed(selectedCar, 0, 0, 1.2f);
        glPopMatrix();

        // Car details properly spaced
        glColor3f(1.0, 1.0, 0.2);
        renderBitmapString(83, 52, (void *)font2, carProps[selectedCar].name.c_str());
        glColor3f(0.8, 0.8, 1.0);
        renderBitmapString(83, 48, (void *)font3, carProps[selectedCar].description.c_str());

        // Performance section
        glColor3f(1.0, 1.0, 1.0);
        renderBitmapString(83, 43, (void *)font3, "PERFORMANCE:");

        drawStatBar(83, 38, 14, 2, carProps[selectedCar].speedModifier, 1.8f, 1.0, 0.3, 0.3, "Top Speed");
        drawStatBar(83, 32, 14, 2, carProps[selectedCar].acceleration, 1.5f, 0.3, 1.0, 0.3, "Acceleration");
        drawStatBar(83, 25, 14, 2, carProps[selectedCar].handling, 1.2f, 0.3, 0.3, 1.0, "Handling");

        // Performance rating
        char ratingText[20];
        sprintf(ratingText, "%.1fx Speed", carProps[selectedCar].speedModifier);
        glColor3f(1.0, 0.6, 0.6);
        renderBitmapString(83, 20, (void *)font3, ratingText);
    }

    // Track selection panel - repositioned and resized
    glColor4f(0.1, 0.3, 0.1, 0.9);
    glBegin(GL_POLYGON);
    glVertex2f(8, 30);
    glVertex2f(72, 30);
    glVertex2f(72, 47);
    glVertex2f(8, 47);
    glEnd();

    glColor3f(0.2, 1.0, 0.2);
    glLineWidth(1.5);
    glBegin(GL_LINE_LOOP);
    glVertex2f(8, 30);
    glVertex2f(72, 30);
    glVertex2f(72, 47);
    glVertex2f(8, 47);
    glEnd();
    glLineWidth(1.0);

    // Track preview
    glColor3f(trackProps[currentTrack].roadR,
              trackProps[currentTrack].roadG,
              trackProps[currentTrack].roadB);
    glBegin(GL_POLYGON);
    glVertex2f(12, 33);
    glVertex2f(12, 44);
    glVertex2f(22, 44);
    glVertex2f(22, 33);
    glEnd();

    // Track lane markings
    glColor3f(1.0, 1.0, 0.0);
    for (int i = 0; i < 3; i++) {
        float markY = 35 + i * 3 + sin(uiAnimationTime * 5 + i) * 0.5;
        glBegin(GL_QUADS);
        glVertex2f(16, markY);
        glVertex2f(18, markY);
        glVertex2f(18, markY + 1);
        glVertex2f(16, markY + 1);
        glEnd();
    }

    glColor3f(1.0, 1.0, 1.0);
    renderBitmapString(26, 42, (void *)font2, ("Track: " + trackProps[currentTrack].name).c_str());
    glColor3f(0.7, 1.0, 0.7);
    renderBitmapString(26, 37, (void *)font3, "Press T to change track");

    // Instructions - better positioned
    float instructPulse = 0.7 + 0.3 * sin(pulseEffect * 3);
    glColor3f(instructPulse, instructPulse, 0.2);
    renderBitmapString(8, 25, (void *)font3, "◄ ► CHOOSE CAR | SPACE: START RACE  |  T: CHANGE TRACK");

    // Level info - properly spaced
    char levelText[80];
    sprintf(levelText, "Current Level: %d", level + 1);
    glColor3f(0.2, 1.0, 1.0);
    renderBitmapString(10, 20, (void *)font3, levelText);

    if (level < CAR_COUNT - 1) {
        sprintf(levelText, "Next car unlocks at Level %d", carProps[level + 1].unlockLevel + 1);
        glColor3f(1.0, 0.8, 0.2);
        renderBitmapString(10, 16, (void *)font3, levelText);
    } else {
        glColor3f(0.2, 1.0, 0.2);
        renderBitmapString(10, 16, (void *)font3, "All cars unlocked! You're a racing champion!");
    }

    // Pro tip
    float tipPulse = 0.5 + 0.5 * sin(uiAnimationTime * 4);
    glColor3f(tipPulse, 1.0, tipPulse);
    renderBitmapString(10, 11, (void *)font3, "PRO TIP: Faster cars are harder to control!");
}

// Dramatic game over screen
void drawGameOver() {
    // Dark gradient background
    drawGradientQuad(0, 0, 100, 100, 0.3, 0.0, 0.0, 0.1, 0.0, 0.0);

    // Animated fire/explosion effects
    for (int i = 0; i < 30; i++) {
        float fireX = (i * 7 + (int)(uiAnimationTime * 15)) % 100;
        float fireY = (i * 11 + (int)(uiAnimationTime * 8)) % 20;
        float fireSize = 1 + 2 * sin(uiAnimationTime * 6 + i);
        float fireAlpha = 0.3 + 0.4 * sin(uiAnimationTime * 4 + i * 0.7);

        glColor4f(1.0, 0.3 + 0.4 * sin(uiAnimationTime * 5 + i), 0.0, fireAlpha);
        glBegin(GL_TRIANGLES);
        glVertex2f(fireX, fireY);
        glVertex2f(fireX + fireSize, fireY + fireSize * 2);
        glVertex2f(fireX - fireSize, fireY + fireSize * 2);
        glEnd();
    }

    // Crashed car silhouette
    glColor3f(0.2, 0.2, 0.2);
    drawCarDetailed(selectedCar, 45, 25, 2.0f, false, true);

    // Smoke particles around crashed car
    for (int i = 0; i < 15; i++) {
        float smokeX = 45 + (rand() % 20 - 10);
        float smokeY = 30 + (rand() % 15);
        float smokeSize = 0.5 + (rand() % 10) * 0.1;
        glColor4f(0.4, 0.4, 0.4, 0.6);
        glBegin(GL_POLYGON);
        for(int j = 0; j < 8; j++) {
            float angle = j * 3.14159 * 2 / 8;
            glVertex2f(smokeX + cos(angle)*smokeSize, smokeY + sin(angle)*smokeSize);
        }
        glEnd();
    }

    // Game over title with dramatic effect
    float titleShake = 0.5 * sin(uiAnimationTime * 20);

    glColor3f(1.0, 0.8, 0.8);
    renderBitmapString(40, 76, (void *)font1, "GAME OVER");

    // Stats panel with glass effect
    glColor4f(0.0, 0.0, 0.2, 0.8);
    glBegin(GL_POLYGON);
    glVertex2f(20, 45);
    glVertex2f(80, 45);
    glVertex2f(80, 65);
    glVertex2f(20, 65);
    glEnd();

    // Panel border
    glColor3f(0.8, 0.2, 0.2);
    glLineWidth(2.0);
    glBegin(GL_LINE_LOOP);
    glVertex2f(20, 45);
    glVertex2f(80, 45);
    glVertex2f(80, 65);
    glVertex2f(20, 65);
    glEnd();
    glLineWidth(1.0);

    // Final statistics
    char buffer[60];
    glColor3f(1.0, 1.0, 1.0);
    renderBitmapString(35, 62, (void *)font2, "RACE RESULTS");

    sprintf(buffer, "Final Points: %d", racePoints);
    glColor3f(1.0, 1.0, 0.6);
    renderBitmapString(25, 58, (void *)font2, buffer);

    sprintf(buffer, "Level Reached: %d", level+1);
    glColor3f(0.6, 1.0, 0.6);
    renderBitmapString(25, 54, (void *)font2, buffer);

    sprintf(buffer, "Distance: %.0fm", distanceTraveled);
    glColor3f(0.6, 0.6, 1.0);
    renderBitmapString(25, 50, (void *)font2, buffer);

    sprintf(buffer, "Coins Collected: %d", coinsCollected);
    glColor3f(1.0, 0.8, 0.2);
    renderBitmapString(25, 46, (void *)font2, buffer);

    // Action buttons with pulse effect
    float buttonPulse = 0.7 + 0.3 * sin(pulseEffect * 5);
    glColor3f(0.2, buttonPulse, 0.2);
    renderBitmapString(25, 35, (void *)font2, "► SPACE - Try Again");
    glColor3f(buttonPulse, 0.6, 1.0);
    renderBitmapString(25, 30, (void *)font2, "► ESC - Return to Menu");

    // Motivational message
    glColor3f(1.0, 0.7, 0.7);
    if (level >= 2) {
        renderBitmapString(15, 15, (void *)font3, "Great job! You're becoming a skilled racer!");
    } else if (level >= 1) {
        renderBitmapString(20, 15, (void *)font3, "Good attempt! Practice makes perfect!");
    } else {
        renderBitmapString(25, 15, (void *)font3, "Don't give up! Every champion started here!");
    }
}

// Celebratory level complete screen
void drawLevelComplete() {
    // Celebratory gradient background
    float celebration1 = 0.2 + 0.3 * sin(uiAnimationTime * 2);
    float celebration2 = 0.3 + 0.2 * sin(uiAnimationTime * 3);
    drawGradientQuad(0, 0, 100, 100, 0.0, celebration1, celebration2, celebration1, 0.0, celebration2);

    // Confetti animation
    for (int i = 0; i < 40; i++) {
        float confettiX = (i * 13 + (int)(uiAnimationTime * 20)) % 100;
        float confettiY = (i * 17 + (int)(uiAnimationTime * 15)) % 100;
        float confettiSize = 0.3 + 0.3 * sin(uiAnimationTime * 8 + i);

        // Different colored confetti
        switch(i % 4) {
            case 0: glColor3f(1.0, 0.8, 0.0); break; // Gold
            case 1: glColor3f(1.0, 0.2, 0.8); break; // Pink
            case 2: glColor3f(0.2, 1.0, 0.2); break; // Green
            case 3: glColor3f(0.2, 0.8, 1.0); break; // Blue
        }

        glBegin(GL_POLYGON);
        glVertex2f(confettiX, confettiY);
        glVertex2f(confettiX + confettiSize, confettiY);
        glVertex2f(confettiX + confettiSize, confettiY + confettiSize);
        glVertex2f(confettiX, confettiY + confettiSize);
        glEnd();
    }

    // Trophy/celebration icon
    glColor3f(1.0, 0.8, 0.0);
    // Trophy cup
    glBegin(GL_POLYGON);
    glVertex2f(45, 65);
    glVertex2f(55, 65);
    glVertex2f(54, 72);
    glVertex2f(46, 72);
    glEnd();
    // Trophy base
    glBegin(GL_POLYGON);
    glVertex2f(43, 63);
    glVertex2f(57, 63);
    glVertex2f(56, 65);
    glVertex2f(44, 65);
    glEnd();
    // Trophy handles
    glBegin(GL_LINE_LOOP);
    glVertex2f(42, 67);
    glVertex2f(40, 69);
    glVertex2f(42, 71);
    glEnd();
    glBegin(GL_LINE_LOOP);
    glVertex2f(58, 67);
    glVertex2f(60, 69);
    glVertex2f(58, 71);
    glEnd();

    // Victory title with golden effect
    float titleGlow = 1.0 + 0.5 * sin(uiAnimationTime * 4);

    glColor3f(titleGlow, 0.8, 0.0);
    renderBitmapString(40, 80, (void *)font1, "LEVEL COMPLETE!");

    // Results panel
    glColor4f(0.0, 0.2, 0.0, 0.9);
    glBegin(GL_POLYGON);
    glVertex2f(15, 35);
    glVertex2f(85, 35);
    glVertex2f(85, 60);
    glVertex2f(15, 60);
    glEnd();

    glColor3f(0.2, 1.0, 0.2);
    glLineWidth(2.0);
    glBegin(GL_LINE_LOOP);
    glVertex2f(15, 35);
    glVertex2f(85, 35);
    glVertex2f(85, 60);
    glVertex2f(15, 60);
    glEnd();
    glLineWidth(1.0);
    // Car unlock notification
if (level < 3) { // Show unlock info for levels 0-2 (unlocking cars 1-3)
    glColor4f(0.2, 0.0, 0.2, 0.9);
    glBegin(GL_POLYGON);
    glVertex2f(15, 15);
    glVertex2f(85, 15);
    glVertex2f(85, 32);
    glVertex2f(15, 32);
    glEnd();

    glColor3f(1.0, 0.2, 1.0);
    glLineWidth(2.0);
    glBegin(GL_LINE_LOOP);
    glVertex2f(15, 15);
    glVertex2f(85, 15);
    glVertex2f(85, 32);
    glVertex2f(15, 32);
    glEnd();
    glLineWidth(1.0);

    glColor3f(1.0, 1.0, 0.2);
    renderBitmapString(30, 29, (void *)font2, "🚗 NEW CAR UNLOCKED! 🚗");

    char unlockText[60];
    sprintf(unlockText, "%s is now available!", carProps[level + 1].name.c_str());
    glColor3f(0.2, 1.0, 0.2);
    renderBitmapString(17, 25, (void *)font2, unlockText);

    glColor3f(1.0, 0.8, 0.2);
    renderBitmapString(20, 21, (void *)font3, "Visit the garage to test your new ride!");

    glColor3f(0.8, 0.8, 1.0);
    renderBitmapString(25, 17, (void *)font3, "Press SPACE to continue");
}

    // Achievement statistics
    char buffer[60];
    glColor3f(1.0, 1.0, 1.0);
    renderBitmapString(35, 57, (void *)font2, "RACE COMPLETE!");

    sprintf(buffer, "Points Earned: %d", racePoints);
    glColor3f(1.0, 1.0, 0.4);
    renderBitmapString(20, 53, (void *)font2, buffer);

    sprintf(buffer, "Distance: %.0fm", distanceTraveled);
    glColor3f(0.4, 1.0, 1.0);
    renderBitmapString(20, 49, (void *)font2, buffer);

    sprintf(buffer, "Coins Collected: %d", coinsCollected);
    glColor3f(1.0, 0.8, 0.2);
    renderBitmapString(20, 45, (void *)font2, buffer);

    if (level < 3) {  // Changed from level < 4 to level < 3
        sprintf(buffer, "Next Challenge: Level %d", level+2);
        glColor3f(0.4, 1.0, 0.4);
        renderBitmapString(20, 41, (void *)font2, buffer);
        sprintf(buffer, "Target: %d points", levelTarget + 50);
        glColor3f(0.8, 0.8, 1.0);
        renderBitmapString(20, 37, (void *)font2, buffer);
    }
    else {
        glColor3f(1.0, 0.2, 1.0);
        renderBitmapString(20, 41, (void *)font1, "🏆 CHAMPION! 🏆");
        glColor3f(1.0, 1.0, 0.2);
        renderBitmapString(20, 37, (void *)font2, "You've conquered all levels!");
}



    // Fireworks effect for completion
    for (int i = 0; i < 8; i++) {
        float fireworkX = 20 + i * 10;
        float fireworkY = 15 + 5 * sin(uiAnimationTime * 3 + i);
        float sparkle = 0.5 + 0.5 * sin(uiAnimationTime * 8 + i);

        glColor3f(sparkle, sparkle * 0.8, 1.0);
        glBegin(GL_LINES);
        glVertex2f(fireworkX, fireworkY);
        glVertex2f(fireworkX + 2, fireworkY + 3);
        glVertex2f(fireworkX, fireworkY);
        glVertex2f(fireworkX - 2, fireworkY + 3);
        glVertex2f(fireworkX, fireworkY);
        glVertex2f(fireworkX, fireworkY + 4);
        glEnd();
    }
}

void tree(int x, int y) {
    int newx = x;
    int newy = y;
    //Bottom
    glColor3f(0.871, 0.722, 0.529);
    glBegin(GL_TRIANGLES);
    glVertex2f(newx + 11, newy + 55);
    glVertex2f(newx + 12, newy + 55 - 10);
    glVertex2f(newx + 10, newy + 55 - 10);
    glEnd();
    //Top
    glColor3f(0.133, 0.545, 0.133);
    glBegin(GL_TRIANGLES);
    glVertex2f(newx + 11, newy + 55 + 3);
    glVertex2f(newx + 12 + 3, newy + 55 - 3);
    glVertex2f(newx + 10 - 3, newy + 55 - 3);
    glEnd();
}

void drawObstacle(int x, int y, int type) {
    switch(type) {
        case 0: // Rock
            glColor3f(0.4, 0.4, 0.4);
            glBegin(GL_POLYGON);
            glVertex2f(x, y);
            glVertex2f(x+1, y+0.5);
            glVertex2f(x+1.5, y+1.5);
            glVertex2f(x+1, y+2);
            glVertex2f(x, y+2.5);
            glVertex2f(x-0.5, y+2);
            glVertex2f(x-1, y+1);
            glEnd();
            break;

        case 1: // Oil spill
            glColor3f(0.1, 0.1, 0.1);
            glBegin(GL_POLYGON);
            for(int i = 0; i < 8; i++) {
                float angle = i * 3.14159 * 2 / 8;
                glVertex2f(x + cos(angle)*1.5, y + sin(angle)*1.2);
            }
            glEnd();
            break;

        case 2: // Traffic cone
            glColor3f(1.0, 0.5, 0.0);
            glBegin(GL_TRIANGLES);
            glVertex2f(x, y);
            glVertex2f(x+1, y+2);
            glVertex2f(x-1, y+2);
            glEnd();
            glBegin(GL_QUADS);
            glVertex2f(x-0.5, y+2);
            glVertex2f(x+0.5, y+2);
            glVertex2f(x+0.3, y+2.5);
            glVertex2f(x-0.3, y+2.5);
            glEnd();
            break;
    }
}

void drawCoin(float x, float y) {
    // Animated rotation
    float rotation = sin(uiAnimationTime * 6) * 0.3;

    glPushMatrix();
    glTranslatef(x, y, 0);
    glRotatef(rotation * 20, 0, 1, 0); // Simulate 3D rotation

    // Outer ring
    glColor3f(1.0, 0.84, 0.0);
    glBegin(GL_POLYGON);
    for(int i = 0; i < 16; i++) {
        float angle = i * 3.14159 * 2 / 16;
        glVertex2f(cos(angle)*1.0, sin(angle)*1.0);
    }
    glEnd();

    // Inner detail
    glColor3f(0.8, 0.6, 0.0);
    glBegin(GL_POLYGON);
    for(int i = 0; i < 12; i++) {
        float angle = i * 3.14159 * 2 / 12;
        glVertex2f(cos(angle)*0.6, sin(angle)*0.6);
    }
    glEnd();

    // Center shine
    glColor3f(1.0, 1.0, 0.8);
    glBegin(GL_POLYGON);
    for(int i = 0; i < 8; i++) {
        float angle = i * 3.14159 * 2 / 8;
        glVertex2f(cos(angle)*0.3, sin(angle)*0.3);
    }
    glEnd();

    glPopMatrix();
}

void generateCoins() {
    // Generate fewer coins since focus is on racing
    if (coins.size() < 3 && rand() % 120 == 0) {
        Coin c;
        c.x = LANE_POSITIONS[rand() % LANE_COUNT];
        c.y = 100 + rand() % 50;
        c.active = true;
        coins.push_back(c);
    }
}

void generateObstacles() {
    // Generate fewer obstacles
    if (obstacles.size() < 2 && rand() % 180 == 0) {
        Obstacle o;
        o.x = LANE_POSITIONS[rand() % LANE_COUNT];
        o.y = 100 + rand() % 50;
        o.type = rand() % 3;
        o.active = true;
        obstacles.push_back(o);
    }
}

bool isLaneOccupied(int lane, float yPosition, float checkRange = 15.0f) {
    for (const auto& opp : opponents) {
        if (opp.active && opp.lane == lane &&
            abs(opp.y - yPosition) < checkRange) {
            return true;
        }
    }
    return false;
}

void generateOpponents() {
    carSpawnTimer++;

    // Spawn cars more frequently and consistently
    if (carSpawnTimer >= CAR_SPAWN_INTERVAL) {
        carSpawnTimer = 0;

        // Try to spawn a car in an available lane
        vector<int> availableLanes;
        for (int i = 0; i < LANE_COUNT; i++) {
            if (!isLaneOccupied(i, 100, 20.0f)) {
                availableLanes.push_back(i);
            }
        }

        if (!availableLanes.empty()) {
            int selectedLane = availableLanes[rand() % availableLanes.size()];

            OpponentCar opp;
            opp.x = LANE_POSITIONS[selectedLane];
            opp.y = 100 + rand() % 20; // Start just above screen
            opp.speed = 1.0f + (rand() % 15) * 0.1f + (level * 0.15f); // Variable speeds
            opp.carType = rand() % CAR_COUNT;
            opp.active = true;
            opp.overtaken = false;
            opp.id = nextCarId++;
            opp.lane = selectedLane;
            opponents.push_back(opp);
        }
    }

    // Also spawn additional cars occasionally for more density at higher levels
    if (level > 1 && rand() % (100 - level * 15) == 0) {
        vector<int> availableLanes;
        for (int i = 0; i < LANE_COUNT; i++) {
            if (!isLaneOccupied(i, 100, 25.0f)) {
                availableLanes.push_back(i);
            }
        }

        if (!availableLanes.empty()) {
            int selectedLane = availableLanes[rand() % availableLanes.size()];

            OpponentCar opp;
            opp.x = LANE_POSITIONS[selectedLane];
            opp.y = 100 + rand() % 30;
            opp.speed = 0.8f + (rand() % 20) * 0.1f + (level * 0.2f);
            opp.carType = rand() % CAR_COUNT;
            opp.active = true;
            opp.overtaken = false;
            opp.id = nextCarId++;
            opp.lane = selectedLane;
            opponents.push_back(opp);
        }
    }
}

void updateParticles() {
    // Update particle positions and life
    for (size_t i = 0; i < particles.size(); i++) {
        particles[i].x += particles[i].vx;
        particles[i].y += particles[i].vy;
        particles[i].life -= 0.02f;
        particles[i].size *= 0.98f;
    }

    // Remove dead particles
    size_t i = 0;
    while (i < particles.size()) {
        if (particles[i].life <= 0.0f) {
            particles[i] = particles.back();
            particles.pop_back();
        } else {
            i++;
        }
    }
}

void addParticles(float x, float y, int count, bool isCrash = false, bool isSmoke = false) {
    for (int i = 0; i < count; i++) {
        Particle p;
        p.x = x;
        p.y = y;
        p.vx = (rand() % 200 - 100) * 0.01;
        p.vy = (rand() % 200 - 100) * 0.01;
        p.life = 0.5 + (rand() % 100) * 0.02;
        p.size = 0.2 + (rand() % 100) * 0.03;

        if (isCrash) {
            // Explosion particles
            p.r = 1.0f;
            p.g = 0.5f + (rand() % 50) * 0.01;
            p.b = 0.0f;
            p.vx *= 2.0;
            p.vy *= 2.0;
            p.life = 1.0;
        } else if (isSmoke) {
            // Smoke particles
            p.r = 0.7;
            p.g = 0.7;
            p.b = 0.7;
            p.vy = -fabs(p.vy) * 0.5;
            p.vx *= 0.5;
        } else {
            // Regular particles
            p.r = 0.8;
            p.g = 0.8;
            p.b = 0.8;
        }

        particles.push_back(p);
    }
}

void drawParticles() {
    for (const auto& p : particles) {
        float alpha = p.life > 0.3 ? 1.0 : p.life / 0.3;
        glColor4f(p.r, p.g, p.b, alpha);
        glBegin(GL_POLYGON);
        for(int i = 0; i < 8; i++) {
            float angle = i * 3.14159 * 2 / 8;
            glVertex2f(p.x + cos(angle)*p.size, p.y + sin(angle)*p.size);
        }
        glEnd();
    }
}

void drawTrack() {
    // Road
    glColor3f(trackProps[currentTrack].roadR,
              trackProps[currentTrack].roadG,
              trackProps[currentTrack].roadB);
    glBegin(GL_POLYGON);
    glVertex2f(20, 0);
    glVertex2f(20, 100);
    glVertex2f(80, 100);
    glVertex2f(80, 0);
    glEnd();

    // Road Left Border
    glColor3f(1.000, 1.000, 1.000);
    glBegin(GL_POLYGON);
    glVertex2f(20, 0);
    glVertex2f(20, 100);
    glVertex2f(23, 100);
    glVertex2f(23, 0);
    glEnd();

    // Road Right Border
    glColor3f(1.000, 1.000, 1.000);
    glBegin(GL_POLYGON);
    glVertex2f(77, 0);
    glVertex2f(77, 100);
    glVertex2f(80, 100);
    glVertex2f(80, 0);
    glEnd();

    // Road markings - move based on player speed
    glColor3f(1.000, 1.000, 0.000);
    //TOP
    glBegin(GL_POLYGON);
    glVertex2f(48, roadDivTop + 80);
    glVertex2f(48, roadDivTop + 100);
    glVertex2f(52, roadDivTop + 100);
    glVertex2f(52, roadDivTop + 80);
    glEnd();
    roadDivTop = roadDivTop - playerSpeed;
    if (roadDivTop < -100) roadDivTop = 20;

    //Middle
    glBegin(GL_POLYGON);
    glVertex2f(48, roadDivMdl + 40);
    glVertex2f(48, roadDivMdl + 60);
    glVertex2f(52, roadDivMdl + 60);
    glVertex2f(52, roadDivMdl + 40);
    glEnd();
    roadDivMdl = roadDivMdl - playerSpeed;
    if (roadDivMdl < -60) roadDivMdl = 60;

    //Bottom
    glBegin(GL_POLYGON);
    glVertex2f(48, roadDivBtm + 0);
    glVertex2f(48, roadDivBtm + 20);
    glVertex2f(52, roadDivBtm + 20);
    glVertex2f(52, roadDivBtm + 0);
    glEnd();
    roadDivBtm = roadDivBtm - playerSpeed;
    if (roadDivBtm < -20) roadDivBtm = 100;
}

void drawHUD() {
    // Extended Score Board with glass effect
    glColor4f(0.0, 0.0, 0.0, 0.8);
    glBegin(GL_POLYGON);
    glVertex2f(80, 100);
    glVertex2f(100, 100);
    glVertex2f(100, 73);
    glVertex2f(80, 73);
    glEnd();

    // HUD border
    glColor3f(0.2, 0.5, 1.0);
    glLineWidth(1.5);
    glBegin(GL_LINE_LOOP);
    glVertex2f(80, 100);
    glVertex2f(100, 100);
    glVertex2f(100, 73);
    glVertex2f(80, 73);
    glEnd();
    glLineWidth(1.0);

    // Print Game Info
    char buffer[50];

    // Race Points (main score)
    sprintf(buffer, "POINTS: %d/%d", racePoints, levelTarget);
    glColor3f(1.000, 1.000, 0.000);
    renderBitmapString(80.5, 98, (void *)font3, buffer);

    // Level
    sprintf(buffer, "LEVEL: %d", level+1);
    glColor3f(0.000, 1.000, 0.000);
    renderBitmapString(80.5, 96, (void *)font3, buffer);

    // Lives with heart symbols
    sprintf(buffer, "LIVES: %d", lives);
    glColor3f(1.0, 0.0, 0.0);
    renderBitmapString(80.5, 94, (void *)font3, buffer);

    // Coins (bonus)
    sprintf(buffer, "COINS: %d", coinsCollected);
    glColor3f(1.0, 0.84, 0.0);
    renderBitmapString(80.5, 92, (void *)font3, buffer);

    // Speed with better visualization
    float speedKmh = playerSpeed * 50; // Convert to km/h equivalent
    sprintf(buffer, "SPEED: %.0f km/h", speedKmh);
    glColor3f(0.000, 0.749, 1.000);
    renderBitmapString(80.5, 90, (void *)font3, buffer);

    // Enhanced speed bar indicator
    float speedRatio = (playerSpeed - MIN_SPEED) / (MAX_SPEED - MIN_SPEED);
    glColor3f(0.2, 0.2, 0.2);
    glBegin(GL_POLYGON);
    glVertex2f(80.5, 87.5);
    glVertex2f(99.5, 87.5);
    glVertex2f(99.5, 88.5);
    glVertex2f(80.5, 88.5);
    glEnd();

    // Speed fill with gradient
    if (speedRatio > 0.8f) glColor3f(1.0, 0.0, 0.0); // Red at high speed
    else if (speedRatio > 0.5f) glColor3f(1.0, 1.0, 0.0); // Yellow at medium speed
    else glColor3f(0.0, 1.0, 0.0); // Green at low speed

    glBegin(GL_POLYGON);
    glVertex2f(80.5, 87.5);
    glVertex2f(80.5 + speedRatio * 19, 87.5);
    glVertex2f(80.5 + speedRatio * 19, 88.5);
    glVertex2f(80.5, 88.5);
    glEnd();

    // Distance
    sprintf(buffer, "DIST: %.0fm", distanceTraveled);
    glColor3f(0.678, 1.000, 0.184);
    renderBitmapString(80.5, 85, (void *)font3, buffer);

    // Opponents ahead
    int opponentsAhead = 0;
    for (const auto& opp : opponents) {
        if (opp.active && opp.y > 5) opponentsAhead++;
    }
    sprintf(buffer, "AHEAD: %d", opponentsAhead);
    glColor3f(1.0, 0.5, 0.0);
    renderBitmapString(80.5, 83, (void *)font3, buffer);

    // Progress bar with glow effect
    float progress = (float)racePoints / levelTarget;
    glColor3f(0.2, 0.2, 0.2);
    glBegin(GL_POLYGON);
    glVertex2f(80.5, 79);
    glVertex2f(99.5, 79);
    glVertex2f(99.5, 81);
    glVertex2f(80.5, 81);
    glEnd();

    // Progress fill with color coding
    if (progress > 0.8f) glColor3f(0.0, 1.0, 0.0); // Green when close
    else if (progress > 0.5f) glColor3f(1.0, 1.0, 0.0); // Yellow at halfway
    else glColor3f(0.0, 0.8, 1.0); // Blue at start

    glBegin(GL_POLYGON);
    glVertex2f(80.5, 79);
    glVertex2f(80.5 + progress * 19, 79);
    glVertex2f(80.5 + progress * 19, 81);
    glVertex2f(80.5, 81);
    glEnd();

    // Instructions
    glColor3f(1.0, 1.0, 1.0);
    renderBitmapString(80.5, 76, (void *)font3, "UP/DOWN: Speed");
    renderBitmapString(80.5, 74, (void *)font3, "LEFT/RIGHT: Steer");
}



void drawGameScene() {
    // Sky
    glColor3f(0.5, 0.7, 1.0);
    glBegin(GL_POLYGON);
    glVertex2f(0, 50);
    glVertex2f(100, 50);
    glVertex2f(100, 100);
    glVertex2f(0, 100);
    glEnd();

    // Terrain
    glColor3f(trackProps[currentTrack].terrainR,
              trackProps[currentTrack].terrainG,
              trackProps[currentTrack].terrainB);
    glBegin(GL_POLYGON);
    glVertex2f(0, 0);
    glVertex2f(100, 0);
    glVertex2f(100, 50);
    glVertex2f(0, 50);
    glEnd();

    // Trees and scenery elements
    if (currentTrack == 0) { // Forest track
        tree(5, -15);
        tree(0, 0);
        tree(9, 5);
        tree(80, 0);
        tree(75, -15);
        tree(72, 5);
    } else if (currentTrack == 1) { // Desert track
        // Draw cactus
        glColor3f(0.0, 0.5, 0.0);
        glBegin(GL_POLYGON);
        glVertex2f(10, 10);
        glVertex2f(12, 10);
        glVertex2f(12, 25);
        glVertex2f(10, 25);
        glEnd();
        glBegin(GL_POLYGON);
        glVertex2f(8, 15);
        glVertex2f(14, 15);
        glVertex2f(14, 17);
        glVertex2f(8, 17);
        glEnd();
    } else { // Night track
        // Draw stars
        glColor3f(1.0, 1.0, 1.0);
        for (int i = 0; i < 20; i++) {
            glBegin(GL_POINTS);
            glVertex2f(rand() % 100, 60 + rand() % 40);
            glEnd();
        }
    }

    // Draw track
    drawTrack();

    // Draw coins
    for (auto& coin : coins) {
        if (coin.active) {
            drawCoin(coin.x, coin.y);
        }
    }

    // Draw obstacles
    for (auto& obs : obstacles) {
        if (obs.active) {
            drawObstacle(obs.x, obs.y, obs.type);
        }
    }

    // Draw particles
    drawParticles();

    // Draw opponent cars first (so they appear behind player if overlapping)
    for (auto& opp : opponents) {
        if (opp.active) {
            drawCar(opp.carType, opp.x, opp.y);
        }
    }

    // Draw player car with crash effect if needed
    drawCar(selectedCar, lrIndex + 28, 5, true, crashEffect);

    // Crash effect overlay
    if (crashEffect) {
        glColor4f(1.0, 0.0, 0.0, 0.3);
        glBegin(GL_POLYGON);
        glVertex2f(0, 0);
        glVertex2f(100, 0);
        glVertex2f(100, 100);
        glVertex2f(0, 100);
        glEnd();
    }

    // Draw HUD
    drawHUD();
}

void updateLevelSpeed() {
    // Progressive speed increases per level
    switch(level) {
        case 0: // Level 1 - Slowest
            carSpeed = baseCarSpeed * 0.8f;  // 1.2 base speed
            break;
        case 1: // Level 2 - Faster
            carSpeed = baseCarSpeed * 1.0f;  // 1.5 base speed
            break;
        case 2: // Level 3 - More Faster
            carSpeed = baseCarSpeed * 1.3f;  // 1.95 base speed
            break;
        case 3: // Level 4 - Fastest
            carSpeed = baseCarSpeed * 1.6f;  // 2.4 base speed
            break;
        default:
            carSpeed = baseCarSpeed * 2.0f;  // Level 5+ - Maximum
            break;
    }

    // Set initial player speed to match level
    playerSpeed = carSpeed;
}

void checkOvertaking() {
    float playerX = lrIndex + 28;
    float playerY = 5;

    for (auto& opp : opponents) {
        if (opp.active && !opp.overtaken) {
            // Calculate relative positions
            float carDistance = abs(playerX - opp.x);
            float verticalDistance = opp.y - playerY;

            // Check if opponent car is in overtaking zone
            // Car must be close horizontally and the opponent must be moving from ahead to behind
            if (carDistance < 20.0f &&
                verticalDistance > -8.0f && verticalDistance < 15.0f) {

                // Mark as overtaken if opponent is now behind or at same level
                if (verticalDistance <= 3.0f) {
                    opp.overtaken = true;
                    racePoints += 10;

                    // Add overtaking particles
                    addParticles(playerX, playerY, 15);

                    #ifdef _WIN32
                    // PlaySound("overtake.wav", NULL, SND_ASYNC|SND_FILENAME);
                    #endif
                }
            }
        }
    }
}
void resetOvertakenStatus() {
    float playerY = 5;

    for (auto& opp : opponents) {
        // Reset overtaken status if car gets far ahead of player again
        if (opp.overtaken && opp.y > playerY + 25.0f) {
            opp.overtaken = false;
        }
    }
}

void updateGameLogic() {
    // Update distance traveled based on player speed
    distanceTraveled += playerSpeed * 10; // Convert to meters

    // Update crash effect timer
    if (crashEffect) {
        crashTimer--;
        if (crashTimer <= 0) {
            crashEffect = false;
        }
    }

    // Check for level completion based on points
    if (racePoints >= levelTarget) {
        if (level < 4) {
            gameState = LEVEL_COMPLETE_STATE;
            #ifdef _WIN32
            // PlaySound("levelup.wav", NULL, SND_ASYNC|SND_FILENAME);
            #endif
        } else {
            // Game won!
            gameState = LEVEL_COMPLETE_STATE;
            #ifdef _WIN32
            // PlaySound("win.wav", NULL, SND_ASYNC|SND_FILENAME);
            #endif
        }
        return;
    }

    // Move and update coins
    for (auto& coin : coins) {
        coin.y -= playerSpeed;
        if (coin.y < 0) coin.active = false;
    }

    // Move and update obstacles
    for (auto& obs : obstacles) {
        obs.y -= playerSpeed;
        if (obs.y < 0) obs.active = false;
    }

    // Move and update opponents with proper spacing
    for (auto& opp : opponents) {
        // Move relative to player speed
        opp.y -= (playerSpeed - opp.speed);

        if (opp.y < -10) {
            opp.active = false;
            continue;
        }

        // Simple AI for lane changes (less frequent to maintain racing feel)
        if (rand() % 300 < 2) { // Less frequent lane changes
            vector<int> availableLanes;
            for (int i = 0; i < LANE_COUNT; i++) {
                if (i != opp.lane && !isLaneOccupied(i, opp.y, 12.0f)) {
                    availableLanes.push_back(i);
                }
            }

            if (!availableLanes.empty()) {
                int newLane = availableLanes[rand() % availableLanes.size()];
                opp.lane = newLane;
                opp.x = LANE_POSITIONS[newLane];
            }
        }

        // Keep opponents on track
        opp.x = max(25.0f, min(75.0f, opp.x));

        // Reset overtaken status if car goes behind player again
        if (opp.y > 15) opp.overtaken = false;
    }

    // Generate new game elements
    generateCoins();
    generateObstacles();
    generateOpponents();

    // Update particles
    updateParticles();

    // Check for overtaking
    checkOvertaking();

// Reset overtaken status for cars that got ahead again
    resetOvertakenStatus();

    // Check collisions
    float playerX = lrIndex + 28;
    float playerY = 5;

    // Coin collisions
    for (auto& coin : coins) {
        if (coin.active &&
            abs(playerX - coin.x) < 3.0f &&
            abs(playerY - coin.y) < 4.0f) {
            coin.active = false;
            coinsCollected++;
            racePoints += 5; // Bonus points for coins
            #ifdef _WIN32
            // PlaySound("coin.wav", NULL, SND_ASYNC|SND_FILENAME);
            #endif
            addParticles(coin.x, coin.y, 10);
        }
    }

    // Obstacle collisions
    for (auto& obs : obstacles) {
        if (obs.active &&
            abs(playerX - obs.x) < 3.0f &&
            abs(playerY - obs.y) < 4.0f) {
            obs.active = false;
            lives--;
            crashEffect = true;
            crashTimer = 30; // 30 frames of crash effect

            // Add crash particles
            addParticles(playerX, playerY, 25, true);

            if (lives <= 0) {
                gameState = GAME_OVER_STATE;
                #ifdef _WIN32
                // PlaySound("crash.wav", NULL, SND_ASYNC|SND_FILENAME);
                #endif
            } else {
                #ifdef _WIN32
                // PlaySound("bump.wav", NULL, SND_ASYNC|SND_FILENAME);
                #endif
            }
        }
    }

    // Opponent car collisions (crashes)
    for (auto& opp : opponents) {
        if (opp.active &&
            abs(playerX - opp.x) < 4.0f &&
            abs(playerY - opp.y) < 5.0f) {
            opp.active = false;
            lives--;
            crashEffect = true;
            crashTimer = 45; // Longer crash effect for car collision

            // Big explosion
            addParticles(playerX, playerY, 35, true);

            if (lives <= 0) {
                gameState = GAME_OVER_STATE;
                #ifdef _WIN32
                // PlaySound("crash.wav", NULL, SND_ASYNC|SND_FILENAME);
                #endif
            } else {
                #ifdef _WIN32
                // PlaySound("bump.wav", NULL, SND_ASYNC|SND_FILENAME);
                #endif
            }
            break; // Only one collision per frame
        }
    }

    // Clean up inactive elements
    coins.erase(remove_if(coins.begin(), coins.end(),
                [](const Coin& c) { return !c.active; }), coins.end());
    obstacles.erase(remove_if(obstacles.begin(), obstacles.end(),
                    [](const Obstacle& o) { return !o.active; }), obstacles.end());
    opponents.erase(remove_if(opponents.begin(), opponents.end(),
                    [](const OpponentCar& o) { return !o.active; }), opponents.end());
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT);

    // Update animation timers
    uiAnimationTime += 0.016f; // Roughly 60fps
    menuAnimationTime += 0.016f;
    pulseEffect += 0.016f;

    switch (gameState) {
        case MENU_STATE:
            drawStartMenu();
            break;

        case CAR_SELECT_STATE:
            drawCarSelection();
            break;

        case PLAYING_STATE:
            drawGameScene();
            updateGameLogic();
            break;

        case GAME_OVER_STATE:
            drawGameOver();
            break;

        case LEVEL_COMPLETE_STATE:
            drawLevelComplete();
            break;
    }

    glFlush();
    glutSwapBuffers();
}

void spe_key(int key, int x, int y) {
    switch (key) {
        case GLUT_KEY_LEFT:
            if (gameState == PLAYING_STATE) {
                if (lrIndex > 0) {
                    lrIndex -= 3;
                    addParticles(lrIndex + 28, 2, 5, false, true);
                }
            } else if (gameState == CAR_SELECT_STATE) {
                // Only allow selection of unlocked cars
                int newCar = selectedCar;
                do {
                    newCar = (newCar - 1 + CAR_COUNT) % CAR_COUNT;
                } while (level < carProps[newCar].unlockLevel && newCar != selectedCar);
                selectedCar = newCar;
            }
            break;

        case GLUT_KEY_RIGHT:
            if (gameState == PLAYING_STATE) {
                if (lrIndex < 44) {
                    lrIndex += 3;
                    addParticles(lrIndex + 28, 2, 5, false, true);
                }
            } else if (gameState == CAR_SELECT_STATE) {
                // Only allow selection of unlocked cars
                int newCar = selectedCar;
                do {
                    newCar = (newCar + 1) % CAR_COUNT;
                } while (level < carProps[newCar].unlockLevel && newCar != selectedCar);
                selectedCar = newCar;
            }
            break;

        case GLUT_KEY_UP:
            if (gameState == PLAYING_STATE) {
                float maxSpeedForLevel = MAX_SPEED * carProps[selectedCar].speedModifier;
                playerSpeed = min(maxSpeedForLevel, playerSpeed + SPEED_INCREMENT);
                addParticles(lrIndex + 28, 2, (int)(playerSpeed * 4), false, true);
            }
            break;

        case GLUT_KEY_DOWN:
            if (gameState == PLAYING_STATE) {
                playerSpeed = max(MIN_SPEED, playerSpeed - SPEED_INCREMENT);
                // Less particles when slowing down
                if (rand() % 3 == 0) {
                    addParticles(lrIndex + 28, 2, 2, false, true);
                }
            }
            break;
    }
}

void processKeys(unsigned char key, int x, int y) {
    switch (key) {
        case ' ':
            if (gameState == MENU_STATE) {
                gameState = CAR_SELECT_STATE;
            } else if (gameState == CAR_SELECT_STATE) {
                gameState = PLAYING_STATE;
                updateLevelSpeed(); // Set speed for current level
                #ifdef _WIN32
                // PlaySound("engine.wav", NULL, SND_ASYNC|SND_FILENAME|SND_LOOP);
                #endif
            } else if (gameState == GAME_OVER_STATE) {
                // Reset game
                gameState = PLAYING_STATE;
                level = 0;
                lives = 3;
                coinsCollected = 0;
                racePoints = 0;
                levelTarget = 50;
                crashEffect = false;
                crashTimer = 0;
                distanceTraveled = 0.0f;
                carSpawnTimer = 0;
                updateLevelSpeed(); // Set appropriate speed for level
                lrIndex = 0;

                // Clear all game objects
                opponents.clear();
                obstacles.clear();
                coins.clear();
                particles.clear();
                nextCarId = 0;

                #ifdef _WIN32
                // PlaySound("engine.wav", NULL, SND_ASYNC|SND_FILENAME|SND_LOOP);
                #endif
            } else if (gameState == LEVEL_COMPLETE_STATE) {
    // Move to next level
    level++;
    if (level >= 4) {
        // Game completed, return to menu but keep progress
        gameState = MENU_STATE;
        lives = 3;
        coinsCollected = 0;
        racePoints = 0;
        levelTarget = 50;
        return;
    }

    // Go to car selection to show newly unlocked car
    gameState = CAR_SELECT_STATE;
    lives = 3; // Restore lives for new level
    racePoints = 0; // Reset points for new level
    levelTarget = 50 + (level * 50); // Increase difficulty progressively
    crashEffect = false;
    crashTimer = 0;
    distanceTraveled = 0.0f;
    carSpawnTimer = 0;
    lrIndex = 0;

    // Clear game objects for new level
    opponents.clear();
    obstacles.clear();
    coins.clear();
    particles.clear();
    nextCarId = 0;
}
            break;

        case 'c':
        case 'C':
            if (gameState == MENU_STATE) {
                gameState = CAR_SELECT_STATE;
            }
            break;

        case 't':
        case 'T':
            if (gameState == CAR_SELECT_STATE) {
                currentTrack = (currentTrack + 1) % TRACK_COUNT;
            }
            break;

        case 27: // ESC key
            if (gameState == CAR_SELECT_STATE || gameState == GAME_OVER_STATE || gameState == LEVEL_COMPLETE_STATE) {
                gameState = MENU_STATE;
            } else {
                exit(0);
            }
            break;
    }
}

void gameTimer(int value) {
    glutPostRedisplay();
    glutTimerFunc(1000 / frameRate, gameTimer, 0);
}

void initGame() {
    srand(time(0));
    obstacles.clear();
    coins.clear();
    opponents.clear();
    particles.clear();
    crashEffect = false;
    crashTimer = 0;
    distanceTraveled = 0.0f;
    carSpawnTimer = 0;
    lrIndex = 0;
    roadDivTop = 0;
    roadDivMdl = 0;
    roadDivBtm = 0;
    nextCarId = 0;
    updateLevelSpeed(); // Initialize with correct level speed
}

int main(int argc, char *argv[]) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_RGB | GLUT_DOUBLE);
    glutInitWindowSize(500, 650);
    glutInitWindowPosition(200, 20);
    glutCreateWindow("Advanced 2D Car Racing Championship");

    glutDisplayFunc(display);
    glutSpecialFunc(spe_key);
    glutKeyboardFunc(processKeys);

    glOrtho(0, 100, 0, 100, -1, 1);
    glClearColor(0.184, 0.310, 0.310, 1);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    initGame();
    glutTimerFunc(1000 / frameRate, gameTimer, 0);
    glutMainLoop();

    return 0;
}
