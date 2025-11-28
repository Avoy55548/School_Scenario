#include <windows.h>
#include <GL/gl.h>
#include <GL/glut.h>
#include <cmath>
#include <mmsystem.h>
#pragma comment(lib, "winmm.lib")
#include <vector>
#include <random>

float cloudOffset = 0.0f;
float crowOffset = 0.0f;
float cloudSpeed = 0.000007f;
float crowSpeed = 0.00005f;

bool isMuted = false;
bool isNight = false;
bool isRaining = false;
float rainOffset = 0.0f;
float rainSpeed = 0.01f;

// Sunset animation variables
bool isSunset = false;
float sunsetProgress = 0.0f;
float sunsetSpeed = 0.002f;
float sunsetDuration = 0.0f;

// Day-night cycle variables
bool isDayNightCycle = false;
float cycleProgress = 0.0f; // 0.0 = sunrise, 0.25 = noon, 0.5 = sunset, 0.75 = midnight, 1.0 = sunrise again
float cycleSpeed = 0.0001f;
float cycleDuration = 0.0f;

const int NUM_RAIN_DROPS = 100;
float rainDrops[NUM_RAIN_DROPS][2]; // [x, y] positions for each raindrop

void initRain() {
    for (int i = 0; i < NUM_RAIN_DROPS; i++) {
        rainDrops[i][0] = (float)rand() / RAND_MAX * 2.0f - 1.0f;
        rainDrops[i][1] = (float)rand() / RAND_MAX;
    }
}

void drawRain() {
    if (!isRaining) return;

    glColor3f(0.7f, 0.7f, 0.9f); // Light blue color for rain
    glLineWidth(1.0f);

    glBegin(GL_LINES);
    for (int i = 0; i < NUM_RAIN_DROPS; i++) {
        float x = rainDrops[i][0];
        float y = rainDrops[i][1] - rainOffset;

        // If raindrop goes below screen, reset it to top
        if (y < -1.0f) {
            y = 1.0f;
            rainDrops[i][1] = 1.0f;
        }

        glVertex2f(x, y);
        glVertex2f(x - 0.01f, y - 0.05f); // Draw diagonal rain drop
    }
    glEnd();
}

void drawCircle(float cx, float cy, float r, int num_segments) {
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx, cy);
    for (int i = 0; i <= num_segments; i++) {
        float angle = i * 2.0f * 3.14159f / num_segments;
        glVertex2f(cx + cos(angle) * r, cy + sin(angle) * r);
    }
    glEnd();
}

void drawCloud(float cx, float cy, float scale) {
    glColor3f(1.0f, 1.0f, 1.0f); // White
    drawCircle(cx, cy, 0.07f * scale, 30);
    drawCircle(cx + 0.06f * scale, cy + 0.02f * scale, 0.05f * scale, 30);
    drawCircle(cx - 0.06f * scale, cy + 0.01f * scale, 0.05f * scale, 30);
    drawCircle(cx, cy + 0.04f * scale, 0.04f * scale, 30);
}

void keyboardNormal(unsigned char key, int x, int y) {
    if (key == 'n' || key == 'N') {
        isNight = !isNight;
        isSunset = false; // Reset sunset when manually toggling night
        isDayNightCycle = false; // Reset cycle when manually toggling
        sunsetProgress = 0.0f;
        cycleProgress = 0.0f;
        glutPostRedisplay();
    }
    else if (key == 'r' || key == 'R') {
        isRaining = !isRaining;
        if (isRaining) {
            initRain(); // Reinitialize rain positions when starting
            if (!isMuted) {
                PlaySound(NULL, 0, 0); // Stop crow sound
                PlaySound(TEXT("distant-thunder-320067.wav"), NULL, SND_FILENAME | SND_ASYNC | SND_LOOP);
            }
        } else {
            PlaySound(NULL, 0, 0); // Stop thunder sound
            if (!isMuted) {
                PlaySound(TEXT("crow-94164.wav"), NULL, SND_FILENAME | SND_ASYNC | SND_LOOP); // Resume crow sound
            }
        }
        glutPostRedisplay();
    }
    else if (key == 's' || key == 'S') {
        if (!isSunset && !isNight && !isDayNightCycle) {
            isSunset = true;
            sunsetProgress = 0.0f;
            sunsetDuration = 0.0f;
        }
    }
    else if (key == 'c' || key == 'C') {
        if (!isDayNightCycle) {
            isDayNightCycle = true;
            isSunset = false;
            isNight = false;
            cycleProgress = 0.0f;
            cycleDuration = 0.0f;
        }
    }
}

void drawbackground() {
    if (isDayNightCycle) {
        // Complete day-night cycle animation
        float t = cycleProgress; // 0.0 = sunrise, 0.25 = noon, 0.5 = sunset, 0.75 = midnight, 1.0 = sunrise again

        // Determine current phase
        bool isDayPhase = (t >= 0.0f && t < 0.5f);
        bool isNightPhase = (t >= 0.5f && t < 1.0f);

        // Sky gradient colors based on time
        float skyTopR, skyTopG, skyTopB;
        float skyBottomR, skyBottomG, skyBottomB;

        if (t < 0.25f) {
            // Sunrise phase (0.0 to 0.25)
            float phase = t / 0.25f;
            skyTopR = 0.2f + (0.8f * phase); // Dark to bright orange
            skyTopG = 0.1f + (0.4f * phase); // Dark to orange
            skyTopB = 0.1f + (0.1f * phase); // Dark to orange
            skyBottomR = 0.1f + (0.9f * phase); // Dark to bright orange
            skyBottomG = 0.05f + (0.3f * phase); // Dark to orange
            skyBottomB = 0.05f + (0.2f * phase); // Dark to orange
        } else if (t < 0.5f) {
            // Day phase (0.25 to 0.5)
            float phase = (t - 0.25f) / 0.25f;
            skyTopR = 1.0f - (0.1f * phase); // Bright orange to orange
            skyTopG = 0.5f - (0.1f * phase); // Orange to orange
            skyTopB = 0.2f - (0.05f * phase); // Orange to orange
            skyBottomR = 0.95f - (0.1f * phase); // Bright orange to orange
            skyBottomG = 0.32f - (0.1f * phase); // Orange to orange
            skyBottomB = 0.25f - (0.05f * phase); // Orange to orange
        } else if (t < 0.75f) {
            // Sunset phase (0.5 to 0.75)
            float phase = (t - 0.5f) / 0.25f;
            skyTopR = 0.9f - (0.8f * phase); // Orange to deep blue
            skyTopG = 0.4f - (0.27f * phase); // Orange to deep blue
            skyTopB = 0.15f + (0.1f * phase); // Orange to deep blue
            skyBottomR = 0.85f - (0.6f * phase); // Orange to blue-gray
            skyBottomG = 0.22f - (0.06f * phase); // Orange to blue-gray
            skyBottomB = 0.2f + (0.18f * phase); // Orange to blue-gray
        } else {
            // Night phase (0.75 to 1.0)
            float phase = (t - 0.75f) / 0.25f;
            skyTopR = 0.1f + (0.1f * phase); // Deep blue to dark blue
            skyTopG = 0.13f + (0.1f * phase); // Deep blue to dark blue
            skyTopB = 0.25f + (0.1f * phase); // Deep blue to dark blue
            skyBottomR = 0.25f + (0.1f * phase); // Blue-gray to dark blue
            skyBottomG = 0.28f + (0.1f * phase); // Blue-gray to dark blue
            skyBottomB = 0.38f + (0.1f * phase); // Blue-gray to dark blue
        }

        // Draw sky gradient
        glBegin(GL_QUADS);
        glColor3f(skyTopR, skyTopG, skyTopB);
        glVertex2f(-1.0f, 0.0f);
        glVertex2f(1.0f, 0.0f);
        glColor3f(skyBottomR, skyBottomG, skyBottomB);
        glVertex2f(1.0f, 1.0f);
        glVertex2f(-1.0f, 1.0f);
        glEnd();

        // Sun and Moon positioning
        if (isDayPhase) {

            float sunX = -1.0f + (t * 4.0f); //  left to right
            float sunY = 0.0f + (t * 2.0f); //  bottom to top then down

            if (t < 0.25f) {

                sunY = 0.0f + (t * 4.0f); // 0.0 to 1.0
            } else {

                sunY = 1.0f - ((t - 0.25f) * 4.0f); // 1.0 to 0.0
            }

            // Sun intensity based on height
            float sunIntensity = 1.0f;
            if (t < 0.25f) {
                sunIntensity = t * 4.0f; // Fade in during sunrise
            } else if (t > 0.4f) {
                sunIntensity = 1.0f - ((t - 0.4f) * 10.0f); // Fade out during sunset
                if (sunIntensity < 0.0f) sunIntensity = 0.0f;
            }

            if (sunIntensity > 0.0f) {
                glColor3f(1.0f * sunIntensity, 0.78f * sunIntensity, 0.22f * sunIntensity);
                drawCircle(sunX, sunY, 0.11f, 40);
            }
        } else {
            // Night phase: moon movement
            float moonX = -1.0f + ((t - 0.5f) * 4.0f); // Move from left to right
            float moonY = 0.0f + ((t - 0.5f) * 2.0f); // Move from bottom to top then down

            if (t < 0.75f) {
                // Moonrise: moon rises from horizon
                moonY = 0.0f + ((t - 0.5f) * 4.0f); // 0.0 to 1.0
            } else {
                // Night: moon moves across sky and starts setting
                moonY = 1.0f - ((t - 0.75f) * 4.0f); // 1.0 to 0.0
            }

            // Moon intensity based on height
            float moonIntensity = 1.0f;
            if (t < 0.75f) {
                moonIntensity = (t - 0.5f) * 4.0f; // Fade in during moonrise
            } else if (t > 0.9f) {
                moonIntensity = 1.0f - ((t - 0.9f) * 10.0f); // Fade out during moonset
                if (moonIntensity < 0.0f) moonIntensity = 0.0f;
            }

            if (moonIntensity > 0.0f) {
                glColor3f(1.0f * moonIntensity, 1.0f * moonIntensity, 0.85f * moonIntensity);
                drawCircle(moonX, moonY, 0.09f, 40);
            }
        }

        // Grass color transition
        float grassR, grassG, grassB;
        if (isDayPhase) {
            // Day grass: bright green
            grassR = 0.5f;
            grassG = 0.7f;
            grassB = 0.3f;
        } else {
            // Night grass: dark blue-green
            grassR = 0.20f;
            grassG = 0.31f;
            grassB = 0.35f;
        }

        glColor3f(grassR, grassG, grassB);
        glBegin(GL_QUADS);
        glVertex2f(-1.0f, -1.0f);
        glVertex2f(1.0f, -1.0f);
        glVertex2f(0.9963642858506f, 0.1145934361398f);
        glVertex2f(-1.0f, 0.1249845876731f);
        glEnd();

    } else if (isSunset) {

        float t = sunsetProgress; // 0.0 = day, 1.0 = night

        // Sky gradient colors for sunset
        float skyTopR = 1.0f * (1.0f - t) + 0.10f * t; // Orange to deep blue
        float skyTopG = 0.55f * (1.0f - t) + 0.13f * t; // Orange to deep blue
        float skyTopB = 0.18f * (1.0f - t) + 0.25f * t; // Orange to deep blue

        float skyBottomR = 0.95f * (1.0f - t) + 0.25f * t; // Red-orange to blue-gray
        float skyBottomG = 0.32f * (1.0f - t) + 0.28f * t; // Red-orange to blue-gray
        float skyBottomB = 0.28f * (1.0f - t) + 0.38f * t; // Red-orange to blue-gray

        // Draw sky gradient
        glBegin(GL_QUADS);
        glColor3f(skyTopR, skyTopG, skyTopB); // Top color
        glVertex2f(-1.0f, 0.0f);
        glVertex2f(1.0f, 0.0f);
        glColor3f(skyBottomR, skyBottomG, skyBottomB); // Bottom color - fixed RGB order
        glVertex2f(1.0f, 1.0f);
        glVertex2f(-1.0f, 1.0f);
        glEnd();

        // Animated sun/moon position
        float sunY = 0.46f * (1.0f - t) + 0.7f * t; // Sun moves down, moon appears
        float sunX = -0.85f * (1.0f - t) + (-0.7f) * t; // Sun moves slightly left

        if (t < 0.5f) {
            // Sun phase (0.0 to 0.5)
            float sunIntensity = 1.0f - t * 2.0f; // Sun fades as it sets
            glColor3f(1.0f * sunIntensity, 0.78f * sunIntensity, 0.22f * sunIntensity);
            drawCircle(sunX, sunY, 0.11f, 40);
        } else {
            // Moon phase (0.5 to 1.0)
            float moonIntensity = (t - 0.5f) * 2.0f; // Moon appears gradually
            glColor3f(1.0f * moonIntensity, 1.0f * moonIntensity, 0.85f * moonIntensity);
            drawCircle(sunX, sunY, 0.09f, 40);
        }

        // Grass color transition
        float grassR = 0.5f * (1.0f - t) + 0.20f * t; // Bright green to dark blue-green
        float grassG = 0.7f * (1.0f - t) + 0.31f * t; // Bright green to dark blue-green
        float grassB = 0.3f * (1.0f - t) + 0.35f * t; // Bright green to dark blue-green

        glColor3f(grassR, grassG, grassB);
        glBegin(GL_QUADS);
        glVertex2f(-1.0f, -1.0f);
        glVertex2f(1.0f, -1.0f);
        glVertex2f(0.9963642858506f, 0.1145934361398f);
        glVertex2f(-1.0f, 0.1249845876731f);
        glEnd();

    } else if (isNight) {
        // Moonlit night gradient: deep blue at top, lighter blue-gray at horizon
        glBegin(GL_QUADS);
        glColor3f(0.10f, 0.13f, 0.25f); // Deep blue (top)
        glVertex2f(-1.0f, 0.0f);
        glVertex2f(1.0f, 0.0f);
        glColor3f(0.25f, 0.28f, 0.38f); // Moonlit blue-gray (bottom)
        glVertex2f(1.0f, 1.0f);
        glVertex2f(-1.0f, 1.0f);
        glEnd();

        // Moon
        glColor3f(1.0f, 1.0f, 0.85f);
        drawCircle(-0.7f, 0.7f, 0.09f, 40);

        // Night grass (even darker, bluish green)
        glColor3f(0.20f, 0.31f, 0.35f);

        glBegin(GL_QUADS);
        glVertex2f(-1.0f, -1.0f);
        glVertex2f(1.0f, -1.0f);
        glVertex2f(0.9963642858506f, 0.1145934361398f);
        glVertex2f(-1.0f, 0.1249845876731f);
        glEnd();
    } else {
        // Day sky
        glBegin(GL_QUADS);
        glColor3f(1.0f, 0.55f, 0.18f);
        glVertex2f(-1.0f, 0.0f);
        glVertex2f(1.0f, 0.0f);
        glColor3f(0.95f, 0.32f, 0.28f);
        glVertex2f(1.0f, 1.0f);
        glVertex2f(-1.0f, 1.0f);
        glEnd();

        // Sun
        glColor3f(1.0f, 0.78f, 0.22f);
        drawCircle(-0.85f, 0.46f, 0.11f, 40);

        // Day grass (bright green)
        glColor3f(0.5f, 0.7f, 0.3f);
        glBegin(GL_QUADS);
        glVertex2f(-1.0f, -1.0f);
        glVertex2f(1.0f, -1.0f);
        glVertex2f(0.9963642858506f, 0.1145934361398f);
        glVertex2f(-1.0f, 0.1249845876731f);
        glEnd();
    }

    glColor3f(1.0f, 0.85f, 0.7f);
    // Animate clouds with different speeds using glTranslatef
    glPushMatrix();
    glTranslatef(cloudOffset, 0.0f, 0.0f);
    drawCloud(-0.7f, 0.8f, 1.0f);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(cloudOffset * 0.7f, 0.0f, 0.0f);
    drawCloud(-0.2f, 0.9f, 0.7f);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(cloudOffset * 1.2f, 0.0f, 0.0f);
    drawCloud(0.4f, 0.85f, 1.2f);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(cloudOffset * 1.5f, 0.0f, 0.0f);
    drawCloud(0.8f, 0.75f, 0.8f);
    glPopMatrix();

    glColor3f(0.5f, 0.7f, 0.3f);
    glBegin(GL_QUADS);
    glVertex2f(-1.0f, -1.0f);
    glVertex2f(1.0f, -1.0f);
    glVertex2f(0.9963642858506, 0.1145934361398);
    glVertex2f(-1, 0.1249845876731);
    glEnd();

    glColor3f(0.18f, 0.4f, 0.09f);
    glBegin(GL_LINES);
    glVertex2f(-0.8f, -0.8f); glVertex2f(-0.79f, -0.77f);
    glVertex2f(-0.81f, -0.81f); glVertex2f(-0.80f, -0.78f);
    glVertex2f(-0.79f, -0.81f); glVertex2f(-0.78f, -0.78f);
    glVertex2f(-0.6f, -0.7f); glVertex2f(-0.59f, -0.67f);
    glVertex2f(-0.61f, -0.71f); glVertex2f(-0.60f, -0.68f);
    glVertex2f(-0.3f, -0.85f); glVertex2f(-0.29f, -0.82f);
    glVertex2f(-0.31f, -0.86f); glVertex2f(-0.30f, -0.83f);
    glVertex2f(0.0f, -0.9f); glVertex2f(0.01f, -0.87f);
    glVertex2f(-0.01f, -0.91f); glVertex2f(0.0f, -0.88f);
    glVertex2f(0.3f, -0.8f); glVertex2f(0.31f, -0.77f);
    glVertex2f(0.29f, -0.81f); glVertex2f(0.30f, -0.78f);
    glVertex2f(0.6f, -0.7f); glVertex2f(0.61f, -0.67f);
    glVertex2f(0.59f, -0.71f); glVertex2f(0.60f, -0.68f);
    glVertex2f(0.8f, -0.85f); glVertex2f(0.81f, -0.82f);
    glVertex2f(0.79f, -0.86f); glVertex2f(0.80f, -0.83f);
    glEnd();

    glColor3f(0.18f, 0.4f, 0.09f);
    glBegin(GL_LINES);
    glVertex2f(-0.92f, -0.85f); glVertex2f(-0.91f, -0.82f);
    glVertex2f(-0.915f, -0.85f); glVertex2f(-0.905f, -0.825f);
    glVertex2f(-0.925f, -0.85f); glVertex2f(-0.92f, -0.82f);
    glVertex2f(-0.7f, -0.88f); glVertex2f(-0.7f, -0.85f);
    glVertex2f(-0.69f, -0.88f); glVertex2f(-0.685f, -0.855f);
    glVertex2f(-0.71f, -0.88f); glVertex2f(-0.715f, -0.855f);
    glVertex2f(-0.55f, -0.93f); glVertex2f(-0.54f, -0.90f);
    glVertex2f(-0.545f, -0.93f); glVertex2f(-0.535f, -0.905f);
    glVertex2f(-0.555f, -0.93f); glVertex2f(-0.56f, -0.905f);
    glVertex2f(-0.35f, -0.95f); glVertex2f(-0.34f, -0.92f);
    glVertex2f(-0.345f, -0.95f); glVertex2f(-0.335f, -0.925f);
    glVertex2f(-0.355f, -0.95f); glVertex2f(-0.36f, -0.925f);
    glVertex2f(0.12f, -0.93f); glVertex2f(0.13f, -0.90f);
    glVertex2f(0.125f, -0.93f); glVertex2f(0.135f, -0.905f);
    glVertex2f(0.115f, -0.93f); glVertex2f(0.11f, -0.905f);
    glVertex2f(0.38f, -0.89f); glVertex2f(0.39f, -0.86f);
    glVertex2f(0.385f, -0.89f); glVertex2f(0.395f, -0.865f);
    glVertex2f(0.375f, -0.89f); glVertex2f(0.37f, -0.865f);
    glVertex2f(0.7f, -0.93f); glVertex2f(0.71f, -0.90f);
    glVertex2f(0.705f, -0.93f); glVertex2f(0.715f, -0.905f);
    glVertex2f(0.695f, -0.93f); glVertex2f(0.69f, -0.905f);
    glVertex2f(0.9f, -0.85f); glVertex2f(0.91f, -0.82f);
    glVertex2f(0.905f, -0.85f); glVertex2f(0.915f, -0.825f);
    glVertex2f(0.895f, -0.85f); glVertex2f(0.89f, -0.825f);
    glVertex2f(-0.95f, -0.95f); glVertex2f(-0.94f, -0.92f);
    glVertex2f(-0.96f, -0.95f); glVertex2f(-0.955f, -0.925f);
    glVertex2f(-0.945f, -0.95f); glVertex2f(-0.94f, -0.925f);
    glVertex2f(-0.75f, -0.92f); glVertex2f(-0.74f, -0.89f);
    glVertex2f(-0.76f, -0.92f); glVertex2f(-0.755f, -0.89f);
    glVertex2f(-0.74f, -0.92f); glVertex2f(-0.735f, -0.89f);
    glVertex2f(-0.5f, -0.97f); glVertex2f(-0.49f, -0.94f);
    glVertex2f(-0.51f, -0.97f); glVertex2f(-0.505f, -0.94f);
    glVertex2f(-0.495f, -0.97f); glVertex2f(-0.49f, -0.94f);
    glVertex2f(-0.15f, -0.93f); glVertex2f(-0.14f, -0.90f);
    glVertex2f(-0.16f, -0.93f); glVertex2f(-0.155f, -0.90f);
    glVertex2f(-0.145f, -0.93f); glVertex2f(-0.14f, -0.90f);
    glVertex2f(0.05f, -0.97f); glVertex2f(0.06f, -0.94f);
    glVertex2f(0.04f, -0.97f); glVertex2f(0.045f, -0.94f);
    glVertex2f(0.055f, -0.97f); glVertex2f(0.06f, -0.94f);
    glVertex2f(0.25f, -0.95f); glVertex2f(0.26f, -0.92f);
    glVertex2f(0.24f, -0.95f); glVertex2f(0.245f, -0.92f);
    glVertex2f(0.255f, -0.95f); glVertex2f(0.26f, -0.92f);
    glVertex2f(0.55f, -0.93f); glVertex2f(0.56f, -0.90f);
    glVertex2f(0.54f, -0.93f); glVertex2f(0.545f, -0.90f);
    glVertex2f(0.555f, -0.93f); glVertex2f(0.56f, -0.90f);
    glVertex2f(0.75f, -0.97f); glVertex2f(0.76f, -0.94f);
    glVertex2f(0.74f, -0.97f); glVertex2f(0.745f, -0.94f);
    glVertex2f(0.755f, -0.97f); glVertex2f(0.76f, -0.94f);
    glVertex2f(0.95f, -0.95f); glVertex2f(0.96f, -0.92f);
    glVertex2f(0.94f, -0.95f); glVertex2f(0.945f, -0.92f);
    glVertex2f(0.955f, -0.95f); glVertex2f(0.96f, -0.92f);
    glVertex2f(-0.2f, -0.8f); glVertex2f(-0.2f, -0.77f);
    glVertex2f(0.0f, -0.8f); glVertex2f(0.0f, -0.77f);
    glVertex2f(0.2f, -0.8f); glVertex2f(0.2f, -0.77f);
    glVertex2f(0.6f, -0.8f); glVertex2f(0.6f, -0.77f);
    glVertex2f(-0.4f, -0.9f); glVertex2f(-0.4f, -0.87f);
    glVertex2f(0.4f, -0.9f); glVertex2f(0.4f, -0.87f);
    glVertex2f(-0.6f, -0.85f); glVertex2f(-0.6f, -0.82f);
    glVertex2f(0.8f, -0.9f); glVertex2f(0.8f, -0.87f);
    glEnd();

    glColor3f(0.8f, 0.7f, 0.5f);
    glBegin(GL_POLYGON);
    glVertex2f(0.4105508788433f, -0.0536857893498f);
    glVertex2f(0.6029724472855f, -0.1173413176625f);
    glVertex2f(0.0004316348018f, -0.2661709819647f);
    glVertex2f(-0.0767026529846f, -0.1382409436849f);
    glEnd();
}

void drawBuilding() {
    glColor3f(0.8f, 0.4f, 0.3f);
    glBegin(GL_POLYGON);
    glVertex2f(-0.0990978533154f, 0.3888811862593f);
    glVertex2f(1, 1);
    glVertex2f(1.0006747942253f, -0.2489063662721f);
    glVertex2f(0.2511953474746f, -0.0009689311466f);
    glVertex2f(-0.1f, 0.1f);
    glEnd();

    glColor3f(0.7f, 0.2f, 0.1f);
    glBegin(GL_POLYGON);
    glVertex2f(-0.1223439557234f, 0.3646109331432f);
    glVertex2f(0.5129271103529f, 0.9437961369905f);
    glVertex2f(0.6f, 1.00);
    glVertex2f(1.00, 1.00);
    glEnd();

    glColor3f(0.2f, 0.6f, 0.9f);
    glBegin(GL_QUADS);
    glVertex2f(0.2232565832799f, 0.3207866936047f);
    glVertex2f(0.3752590611802f, 0.3477777878113f);
    glVertex2f(0.372417893369f, 0.1673636317988f);
    glVertex2f(0.2218359993743f, 0.1744665513269f);
    glEnd();

    glColor3f(0.2f, 0.6f, 0.9f);
    glBegin(GL_QUADS);
    glVertex2f(0.0005571995422f, 0.2873364858893f);
    glVertex2f(0.1131402544804f, 0.3098530968769f);
    glVertex2f(0.1131402544804f, 0.1830490244729f);
    glVertex2f(-0.0029980548242f, 0.1854191940505f);
    glEnd();

    // Windows - right side (manual, no loop)
    glBegin(GL_QUADS);
    glVertex2f(0.7199358738242f, 0.4174925783761f);
    glVertex2f(0.9094775354589f, 0.4490828553152f);
    glVertex2f(0.8891695002837f, 0.1422058793353f);
    glVertex2f(0.7018842870019f, 0.1534881210992f);
    glEnd();



    glColor3f(0.4f, 0.2f, 0.1f);
    glBegin(GL_QUADS);
    glVertex2f(0.449162071489f, 0.3576966970271f);
    glVertex2f(0.6341908364181f, 0.4073385607885f);
    glVertex2f(0.6029724472855f, -0.1173413176625f);
    glVertex2f(0.4105508788433f, -0.0536857893498f);
    glEnd();

    glColor3f(0.9f, 0.8f, 0.2f);
    drawCircle(0.56f, 0.15f, 0.008f, 10);
}

void drawTree(float x, float y) {
    glColor3f(0.5f, 0.3f, 0.1f);
    glBegin(GL_QUADS);
    glVertex2f(x - 0.015f, y);
    glVertex2f(x + 0.015f, y);
    glVertex2f(x + 0.015f, y + 0.08f);
    glVertex2f(x - 0.015f, y + 0.08f);
    glEnd();

    glColor3f(0.1f, 0.6f, 0.1f);
    float baseY = y + 0.08f;
    float height = 0.08f;
    float width = 0.09f;

    // First triangle
    glBegin(GL_TRIANGLES);
    glVertex2f(x, baseY + height * 1);
    glVertex2f(x - width / 2, baseY);
    glVertex2f(x + width / 2, baseY);
    glEnd();

    // Second triangle
    glBegin(GL_TRIANGLES);
    glVertex2f(x, baseY + height * 2);
    glVertex2f(x - width / 2 + 0.01f, baseY + height * 0.5f);
    glVertex2f(x + width / 2 - 0.01f, baseY + height * 0.5f);
    glEnd();

    // Third triangle
    glBegin(GL_TRIANGLES);
    glVertex2f(x, baseY + height * 3);
    glVertex2f(x - width / 2 + 0.02f, baseY + height * 1.0f);
    glVertex2f(x + width / 2 - 0.02f, baseY + height * 1.0f);
    glEnd();
}

void drawChildren() {
    float y = -0.35f;
    float headRadius = 0.035f;

    // --- Child 1 ---
    // Draw head
    glColor3f(1.0f, 0.8f, 0.6f);
    drawCircle(-0.85f, y, headRadius, 30);
    // Draw body
    glColor3f(0.2f, 0.3f, 0.8f);
    glBegin(GL_QUADS);
    glVertex2f(-0.875f, -0.395f);
    glVertex2f(-0.825f, -0.395f);
    glVertex2f(-0.825f, -0.485f);
    glVertex2f(-0.875f, -0.485f);
    glEnd();
    // Draw arms
    glLineWidth(4.0f);
    glColor3f(1.0f, 0.8f, 0.6f);
    glBegin(GL_LINES);
    glVertex2f(-0.9f, -0.41f);
    glVertex2f(-0.8f, -0.41f);
    glEnd();
    glLineWidth(1.0f);
    // Draw legs
    glLineWidth(4.0f);
    glColor3f(0.1f, 0.1f, 0.1f);
    glBegin(GL_LINES);
    glVertex2f(-0.865f, -0.485f);
    glVertex2f(-0.875f, -0.555f);
    glVertex2f(-0.835f, -0.485f);
    glVertex2f(-0.825f, -0.555f);
    glEnd();
    glLineWidth(1.0f);
    // Draw feet
    glColor3f(0.2f, 0.2f, 0.2f);
    drawCircle(-0.875f, -0.555f, 0.008f, 10);
    drawCircle(-0.825f, -0.555f, 0.008f, 10);
    // Draw eyes
    glColor3f(0.0f, 0.0f, 0.0f);
    drawCircle(-0.862f, -0.338f, 0.005f, 10);
    drawCircle(-0.838f, -0.338f, 0.005f, 10);
    // Draw smile
    glBegin(GL_LINE_STRIP);
    glVertex2f(-0.862f, -0.355f);
    glVertex2f(-0.85f, -0.36f);
    glVertex2f(-0.838f, -0.355f);
    glEnd();

    // --- Child 2 ---
    // Draw head
    glColor3f(1.0f, 0.8f, 0.6f);
    drawCircle(-0.75f, y, headRadius, 30);
    // Draw body
    glColor3f(0.2f, 0.3f, 0.8f);
    glBegin(GL_QUADS);
    glVertex2f(-0.775f, -0.395f);
    glVertex2f(-0.725f, -0.395f);
    glVertex2f(-0.725f, -0.485f);
    glVertex2f(-0.775f, -0.485f);
    glEnd();
    // Draw arms
    glLineWidth(4.0f);
    glColor3f(1.0f, 0.8f, 0.6f);
    glBegin(GL_LINES);
    glVertex2f(-0.8f, -0.41f);
    glVertex2f(-0.7f, -0.41f);
    glEnd();
    glLineWidth(1.0f);
    // Draw legs
    glLineWidth(4.0f);
    glColor3f(0.1f, 0.1f, 0.1f);
    glBegin(GL_LINES);
    glVertex2f(-0.765f, -0.485f);
    glVertex2f(-0.775f, -0.555f);
    glVertex2f(-0.735f, -0.485f);
    glVertex2f(-0.725f, -0.555f);
    glEnd();
    glLineWidth(1.0f);
    // Draw feet
    glColor3f(0.2f, 0.2f, 0.2f);
    drawCircle(-0.775f, -0.555f, 0.008f, 10);
    drawCircle(-0.725f, -0.555f, 0.008f, 10);
    // Draw eyes
    glColor3f(0.0f, 0.0f, 0.0f);
    drawCircle(-0.762f, -0.338f, 0.005f, 10);
    drawCircle(-0.738f, -0.338f, 0.005f, 10);
    // Draw smile
    glBegin(GL_LINE_STRIP);
    glVertex2f(-0.762f, -0.355f);
    glVertex2f(-0.75f, -0.36f);
    glVertex2f(-0.738f, -0.355f);
    glEnd();

    // --- Child 3 ---
    // Draw head
    glColor3f(1.0f, 0.8f, 0.6f);
    drawCircle(-0.65f, y, headRadius, 30);
    // Draw body
    glColor3f(0.2f, 0.3f, 0.8f);
    glBegin(GL_QUADS);
    glVertex2f(-0.675f, -0.395f);
    glVertex2f(-0.625f, -0.395f);
    glVertex2f(-0.625f, -0.485f);
    glVertex2f(-0.675f, -0.485f);
    glEnd();
    // Draw arms
    glLineWidth(4.0f);
    glColor3f(1.0f, 0.8f, 0.6f);
    glBegin(GL_LINES);
    glVertex2f(-0.7f, -0.41f);
    glVertex2f(-0.6f, -0.41f);
    glEnd();
    glLineWidth(1.0f);
    // Draw legs
    glLineWidth(4.0f);
    glColor3f(0.1f, 0.1f, 0.1f);
    glBegin(GL_LINES);
    glVertex2f(-0.665f, -0.485f);
    glVertex2f(-0.675f, -0.555f);
    glVertex2f(-0.635f, -0.485f);
    glVertex2f(-0.625f, -0.555f);
    glEnd();
    glLineWidth(1.0f);
    // Draw feet
    glColor3f(0.2f, 0.2f, 0.2f);
    drawCircle(-0.675f, -0.555f, 0.008f, 10);
    drawCircle(-0.625f, -0.555f, 0.008f, 10);
    // Draw eyes
    glColor3f(0.0f, 0.0f, 0.0f);
    drawCircle(-0.662f, -0.338f, 0.005f, 10);
    drawCircle(-0.638f, -0.338f, 0.005f, 10);
    // Draw smile
    glBegin(GL_LINE_STRIP);
    glVertex2f(-0.662f, -0.355f);
    glVertex2f(-0.65f, -0.36f);
    glVertex2f(-0.638f, -0.355f);
    glEnd();

    // --- Child 4 ---
    // Draw head
    glColor3f(1.0f, 0.8f, 0.6f);
    drawCircle(-0.55f, y, headRadius, 30);
    // Draw body
    glColor3f(0.2f, 0.3f, 0.8f);
    glBegin(GL_QUADS);
    glVertex2f(-0.575f, -0.395f);
    glVertex2f(-0.525f, -0.395f);
    glVertex2f(-0.525f, -0.485f);
    glVertex2f(-0.575f, -0.485f);
    glEnd();
    // Draw arms
    glLineWidth(4.0f);
    glColor3f(1.0f, 0.8f, 0.6f);
    glBegin(GL_LINES);
    glVertex2f(-0.6f, -0.41f);
    glVertex2f(-0.5f, -0.41f);
    glEnd();
    glLineWidth(1.0f);
    // Draw legs
    glLineWidth(4.0f);
    glColor3f(0.1f, 0.1f, 0.1f);
    glBegin(GL_LINES);
    glVertex2f(-0.565f, -0.485f);
    glVertex2f(-0.575f, -0.555f);
    glVertex2f(-0.535f, -0.485f);
    glVertex2f(-0.525f, -0.555f);
    glEnd();
    glLineWidth(1.0f);
    // Draw feet
    glColor3f(0.2f, 0.2f, 0.2f);
    drawCircle(-0.575f, -0.555f, 0.008f, 10);
    drawCircle(-0.525f, -0.555f, 0.008f, 10);
    // Draw eyes
    glColor3f(0.0f, 0.0f, 0.0f);
    drawCircle(-0.562f, -0.338f, 0.005f, 10);
    drawCircle(-0.538f, -0.338f, 0.005f, 10);
    // Draw smile
    glBegin(GL_LINE_STRIP);
    glVertex2f(-0.562f, -0.355f);
    glVertex2f(-0.55f, -0.36f);
    glVertex2f(-0.538f, -0.355f);
    glEnd();

    // --- Child 5 ---
    // Draw head
    glColor3f(1.0f, 0.8f, 0.6f);
    drawCircle(-0.45f, y, headRadius, 30);
    // Draw body
    glColor3f(0.2f, 0.3f, 0.8f);
    glBegin(GL_QUADS);
    glVertex2f(-0.475f, -0.395f);
    glVertex2f(-0.425f, -0.395f);
    glVertex2f(-0.425f, -0.485f);
    glVertex2f(-0.475f, -0.485f);
    glEnd();
    // Draw arms
    glLineWidth(4.0f);
    glColor3f(1.0f, 0.8f, 0.6f);
    glBegin(GL_LINES);
    glVertex2f(-0.5f, -0.41f);
    glVertex2f(-0.4f, -0.41f);
    glEnd();
    glLineWidth(1.0f);
    // Draw legs
    glLineWidth(4.0f);
    glColor3f(0.1f, 0.1f, 0.1f);
    glBegin(GL_LINES);
    glVertex2f(-0.465f, -0.485f);
    glVertex2f(-0.475f, -0.555f);
    glVertex2f(-0.435f, -0.485f);
    glVertex2f(-0.425f, -0.555f);
    glEnd();
    glLineWidth(1.0f);
    // Draw feet
    glColor3f(0.2f, 0.2f, 0.2f);
    drawCircle(-0.475f, -0.555f, 0.008f, 10);
    drawCircle(-0.425f, -0.555f, 0.008f, 10);
    // Draw eyes
    glColor3f(0.0f, 0.0f, 0.0f);
    drawCircle(-0.462f, -0.338f, 0.005f, 10);
    drawCircle(-0.438f, -0.338f, 0.005f, 10);
    // Draw smile
    glBegin(GL_LINE_STRIP);
    glVertex2f(-0.462f, -0.355f);
    glVertex2f(-0.45f, -0.36f);
    glVertex2f(-0.438f, -0.355f);
    glEnd();

    // --- Child 6 ---
    // Draw head
    glColor3f(1.0f, 0.8f, 0.6f);
    drawCircle(-0.35f, y, headRadius, 30);
    // Draw body
    glColor3f(0.2f, 0.3f, 0.8f);
    glBegin(GL_QUADS);
    glVertex2f(-0.375f, -0.395f);
    glVertex2f(-0.325f, -0.395f);
    glVertex2f(-0.325f, -0.485f);
    glVertex2f(-0.375f, -0.485f);
    glEnd();
    // Draw arms
    glLineWidth(4.0f);
    glColor3f(1.0f, 0.8f, 0.6f);
    glBegin(GL_LINES);
    glVertex2f(-0.4f, -0.41f);
    glVertex2f(-0.3f, -0.41f);
    glEnd();
    glLineWidth(1.0f);
    // Draw legs
    glLineWidth(4.0f);
    glColor3f(0.1f, 0.1f, 0.1f);
    glBegin(GL_LINES);
    glVertex2f(-0.365f, -0.485f);
    glVertex2f(-0.375f, -0.555f);
    glVertex2f(-0.335f, -0.485f);
    glVertex2f(-0.325f, -0.555f);
    glEnd();
    glLineWidth(1.0f);
    // Draw feet
    glColor3f(0.2f, 0.2f, 0.2f);
    drawCircle(-0.375f, -0.555f, 0.008f, 10);
    drawCircle(-0.325f, -0.555f, 0.008f, 10);
    // Draw eyes
    glColor3f(0.0f, 0.0f, 0.0f);
    drawCircle(-0.362f, -0.338f, 0.005f, 10);
    drawCircle(-0.338f, -0.338f, 0.005f, 10);
    // Draw smile
    glBegin(GL_LINE_STRIP);
    glVertex2f(-0.362f, -0.355f);
    glVertex2f(-0.35f, -0.36f);
    glVertex2f(-0.338f, -0.355f);
    glEnd();

    // --- Child 7 ---
    // Draw head
    glColor3f(1.0f, 0.8f, 0.6f);
    drawCircle(-0.25f, y, headRadius, 30);
    // Draw body
    glColor3f(0.2f, 0.3f, 0.8f);
    glBegin(GL_QUADS);
    glVertex2f(-0.275f, -0.395f);
    glVertex2f(-0.225f, -0.395f);
    glVertex2f(-0.225f, -0.485f);
    glVertex2f(-0.275f, -0.485f);
    glEnd();
    // Draw arms
    glLineWidth(4.0f);
    glColor3f(1.0f, 0.8f, 0.6f);
    glBegin(GL_LINES);
    glVertex2f(-0.3f, -0.41f);
    glVertex2f(-0.2f, -0.41f);
    glEnd();
    glLineWidth(1.0f);
    // Draw legs
    glLineWidth(4.0f);
    glColor3f(0.1f, 0.1f, 0.1f);
    glBegin(GL_LINES);
    glVertex2f(-0.265f, -0.485f);
    glVertex2f(-0.275f, -0.555f);
    glVertex2f(-0.235f, -0.485f);
    glVertex2f(-0.225f, -0.555f);
    glEnd();
    glLineWidth(1.0f);
    // Draw feet
    glColor3f(0.2f, 0.2f, 0.2f);
    drawCircle(-0.275f, -0.555f, 0.008f, 10);
    drawCircle(-0.225f, -0.555f, 0.008f, 10);
    // Draw eyes
    glColor3f(0.0f, 0.0f, 0.0f);
    drawCircle(-0.262f, -0.338f, 0.005f, 10);
    drawCircle(-0.238f, -0.338f, 0.005f, 10);
    // Draw smile
    glBegin(GL_LINE_STRIP);
    glVertex2f(-0.262f, -0.355f);
    glVertex2f(-0.25f, -0.36f);
    glVertex2f(-0.238f, -0.355f);
    glEnd();

    // --- Child 8 ---
    // Draw head
    glColor3f(1.0f, 0.8f, 0.6f);
    drawCircle(-0.15f, y, headRadius, 30);
    // Draw body
    glColor3f(0.2f, 0.3f, 0.8f);
    glBegin(GL_QUADS);
    glVertex2f(-0.175f, -0.395f);
    glVertex2f(-0.125f, -0.395f);
    glVertex2f(-0.125f, -0.485f);
    glVertex2f(-0.175f, -0.485f);
    glEnd();
    // Draw arms
    glLineWidth(4.0f);
    glColor3f(1.0f, 0.8f, 0.6f);
    glBegin(GL_LINES);
    glVertex2f(-0.2f, -0.41f);
    glVertex2f(-0.1f, -0.41f);
    glEnd();
    glLineWidth(1.0f);
    // Draw legs
    glLineWidth(4.0f);
    glColor3f(0.1f, 0.1f, 0.1f);
    glBegin(GL_LINES);
    glVertex2f(-0.165f, -0.485f);
    glVertex2f(-0.175f, -0.555f);
    glVertex2f(-0.135f, -0.485f);
    glVertex2f(-0.125f, -0.555f);
    glEnd();
    glLineWidth(1.0f);
    // Draw feet
    glColor3f(0.2f, 0.2f, 0.2f);
    drawCircle(-0.175f, -0.555f, 0.008f, 10);
    drawCircle(-0.125f, -0.555f, 0.008f, 10);
    // Draw eyes
    glColor3f(0.0f, 0.0f, 0.0f);
    drawCircle(-0.162f, -0.338f, 0.005f, 10);
    drawCircle(-0.138f, -0.338f, 0.005f, 10);
    // Draw smile
    glBegin(GL_LINE_STRIP);
    glVertex2f(-0.162f, -0.355f);
    glVertex2f(-0.15f, -0.36f);
    glVertex2f(-0.138f, -0.355f);
    glEnd();

    // --- Child 9 ---
    // Draw head
    glColor3f(1.0f, 0.8f, 0.6f);
    drawCircle(-0.05f, y, headRadius, 30);
    // Draw body
    glColor3f(0.2f, 0.3f, 0.8f);
    glBegin(GL_QUADS);
    glVertex2f(-0.075f, -0.395f);
    glVertex2f(-0.025f, -0.395f);
    glVertex2f(-0.025f, -0.485f);
    glVertex2f(-0.075f, -0.485f);
    glEnd();
    // Draw arms
    glLineWidth(4.0f);
    glColor3f(1.0f, 0.8f, 0.6f);
    glBegin(GL_LINES);
    glVertex2f(-0.1f, -0.41f);
    glVertex2f(0.0f, -0.41f);
    glEnd();
    glLineWidth(1.0f);
    // Draw legs
    glLineWidth(4.0f);
    glColor3f(0.1f, 0.1f, 0.1f);
    glBegin(GL_LINES);
    glVertex2f(-0.065f, -0.485f);
    glVertex2f(-0.075f, -0.555f);
    glVertex2f(-0.035f, -0.485f);
    glVertex2f(-0.025f, -0.555f);
    glEnd();
    glLineWidth(1.0f);
    // Draw feet
    glColor3f(0.2f, 0.2f, 0.2f);
    drawCircle(-0.075f, -0.555f, 0.008f, 10);
    drawCircle(-0.025f, -0.555f, 0.008f, 10);
    // Draw eyes
    glColor3f(0.0f, 0.0f, 0.0f);
    drawCircle(-0.062f, -0.338f, 0.005f, 10);
    drawCircle(-0.038f, -0.338f, 0.005f, 10);
    // Draw smile
    glBegin(GL_LINE_STRIP);
    glVertex2f(-0.062f, -0.355f);
    glVertex2f(-0.05f, -0.36f);
    glVertex2f(-0.038f, -0.355f);
    glEnd();

    // --- Child 10 ---
    // Draw head
    glColor3f(1.0f, 0.8f, 0.6f);
    drawCircle(0.05f, y, headRadius, 30);
    // Draw body
    glColor3f(0.2f, 0.3f, 0.8f);
    glBegin(GL_QUADS);
    glVertex2f(0.025f, -0.395f);
    glVertex2f(0.075f, -0.395f);
    glVertex2f(0.075f, -0.485f);
    glVertex2f(0.025f, -0.485f);
    glEnd();
    // Draw arms
    glLineWidth(4.0f);
    glColor3f(1.0f, 0.8f, 0.6f);
    glBegin(GL_LINES);
    glVertex2f(0.0f, -0.41f);
    glVertex2f(0.1f, -0.41f);
    glEnd();
    glLineWidth(1.0f);
    // Draw legs
    glLineWidth(4.0f);
    glColor3f(0.1f, 0.1f, 0.1f);
    glBegin(GL_LINES);
    glVertex2f(0.035f, -0.485f);
    glVertex2f(0.025f, -0.555f);
    glVertex2f(0.065f, -0.485f);
    glVertex2f(0.075f, -0.555f);
    glEnd();
    glLineWidth(1.0f);
    // Draw feet
    glColor3f(0.2f, 0.2f, 0.2f);
    drawCircle(0.025f, -0.555f, 0.008f, 10);
    drawCircle(0.075f, -0.555f, 0.008f, 10);
    // Draw eyes
    glColor3f(0.0f, 0.0f, 0.0f);
    drawCircle(0.038f, -0.338f, 0.005f, 10);
    drawCircle(0.062f, -0.338f, 0.005f, 10);
    // Draw smile
    glBegin(GL_LINE_STRIP);
    glVertex2f(0.038f, -0.355f);
    glVertex2f(0.05f, -0.36f);
    glVertex2f(0.062f, -0.355f);
    glEnd();

    // --- Child 11 ---
    // Draw head
    glColor3f(1.0f, 0.8f, 0.6f);
    drawCircle(0.15f, y, headRadius, 30);
    // Draw body
    glColor3f(0.2f, 0.3f, 0.8f);
    glBegin(GL_QUADS);
    glVertex2f(0.125f, -0.395f);
    glVertex2f(0.175f, -0.395f);
    glVertex2f(0.175f, -0.485f);
    glVertex2f(0.125f, -0.485f);
    glEnd();
    // Draw arms
    glLineWidth(4.0f);
    glColor3f(1.0f, 0.8f, 0.6f);
    glBegin(GL_LINES);
    glVertex2f(0.1f, -0.41f);
    glVertex2f(0.2f, -0.41f);
    glEnd();
    glLineWidth(1.0f);
    // Draw legs
    glLineWidth(4.0f);
    glColor3f(0.1f, 0.1f, 0.1f);
    glBegin(GL_LINES);
    glVertex2f(0.135f, -0.485f);
    glVertex2f(0.125f, -0.555f);
    glVertex2f(0.165f, -0.485f);
    glVertex2f(0.175f, -0.555f);
    glEnd();
    glLineWidth(1.0f);
    // Draw feet
    glColor3f(0.2f, 0.2f, 0.2f);
    drawCircle(0.125f, -0.555f, 0.008f, 10);
    drawCircle(0.175f, -0.555f, 0.008f, 10);
    // Draw eyes
    glColor3f(0.0f, 0.0f, 0.0f);
    drawCircle(0.138f, -0.338f, 0.005f, 10);
    drawCircle(0.162f, -0.338f, 0.005f, 10);
    // Draw smile
    glBegin(GL_LINE_STRIP);
    glVertex2f(0.138f, -0.355f);
    glVertex2f(0.15f, -0.36f);
    glVertex2f(0.162f, -0.355f);
    glEnd();

    // --- Child 12 ---
    // Draw head
    glColor3f(1.0f, 0.8f, 0.6f);
    drawCircle(0.25f, y, headRadius, 30);
    // Draw body
    glColor3f(0.2f, 0.3f, 0.8f);
    glBegin(GL_QUADS);
    glVertex2f(0.225f, -0.395f);
    glVertex2f(0.275f, -0.395f);
    glVertex2f(0.275f, -0.485f);
    glVertex2f(0.225f, -0.485f);
    glEnd();
    // Draw arms
    glLineWidth(4.0f);
    glColor3f(1.0f, 0.8f, 0.6f);
    glBegin(GL_LINES);
    glVertex2f(0.2f, -0.41f);
    glVertex2f(0.3f, -0.41f);
    glEnd();
    glLineWidth(1.0f);
    // Draw legs
    glLineWidth(4.0f);
    glColor3f(0.1f, 0.1f, 0.1f);
    glBegin(GL_LINES);
    glVertex2f(0.235f, -0.485f);
    glVertex2f(0.225f, -0.555f);
    glVertex2f(0.265f, -0.485f);
    glVertex2f(0.275f, -0.555f);
    glEnd();
    glLineWidth(1.0f);
    // Draw feet
    glColor3f(0.2f, 0.2f, 0.2f);
    drawCircle(0.225f, -0.555f, 0.008f, 10);
    drawCircle(0.275f, -0.555f, 0.008f, 10);
    // Draw eyes
    glColor3f(0.0f, 0.0f, 0.0f);
    drawCircle(0.238f, -0.338f, 0.005f, 10);
    drawCircle(0.262f, -0.338f, 0.005f, 10);
    // Draw smile
    glBegin(GL_LINE_STRIP);
    glVertex2f(0.238f, -0.355f);
    glVertex2f(0.25f, -0.36f);
    glVertex2f(0.262f, -0.355f);
    glEnd();

    // --- Child 13 ---
    // Draw head
    glColor3f(1.0f, 0.8f, 0.6f);
    drawCircle(0.35f, y, headRadius, 30);
    // Draw body
    glColor3f(0.2f, 0.3f, 0.8f);
    glBegin(GL_QUADS);
    glVertex2f(0.325f, -0.395f);
    glVertex2f(0.375f, -0.395f);
    glVertex2f(0.375f, -0.485f);
    glVertex2f(0.325f, -0.485f);
    glEnd();
    // Draw arms
    glLineWidth(4.0f);
    glColor3f(1.0f, 0.8f, 0.6f);
    glBegin(GL_LINES);
    glVertex2f(0.3f, -0.41f);
    glVertex2f(0.4f, -0.41f);
    glEnd();
    glLineWidth(1.0f);
    // Draw legs
    glLineWidth(4.0f);
    glColor3f(0.1f, 0.1f, 0.1f);
    glBegin(GL_LINES);
    glVertex2f(0.335f, -0.485f);
    glVertex2f(0.325f, -0.555f);
    glVertex2f(0.365f, -0.485f);
    glVertex2f(0.375f, -0.555f);
    glEnd();
    glLineWidth(1.0f);
    // Draw feet
    glColor3f(0.2f, 0.2f, 0.2f);
    drawCircle(0.325f, -0.555f, 0.008f, 10);
    drawCircle(0.375f, -0.555f, 0.008f, 10);
    // Draw eyes
    glColor3f(0.0f, 0.0f, 0.0f);
    drawCircle(0.338f, -0.338f, 0.005f, 10);
    drawCircle(0.362f, -0.338f, 0.005f, 10);
    // Draw smile
    glBegin(GL_LINE_STRIP);
    glVertex2f(0.338f, -0.355f);
    glVertex2f(0.35f, -0.36f);
    glVertex2f(0.362f, -0.355f);
    glEnd();

    // --- Child 14 ---
    // Draw head
    glColor3f(1.0f, 0.8f, 0.6f);
    drawCircle(0.45f, y, headRadius, 30);
    // Draw body
    glColor3f(0.2f, 0.3f, 0.8f);
    glBegin(GL_QUADS);
    glVertex2f(0.425f, -0.395f);
    glVertex2f(0.475f, -0.395f);
    glVertex2f(0.475f, -0.485f);
    glVertex2f(0.425f, -0.485f);
    glEnd();
    // Draw arms
    glLineWidth(4.0f);
    glColor3f(1.0f, 0.8f, 0.6f);
    glBegin(GL_LINES);
    glVertex2f(0.4f, -0.41f);
    glVertex2f(0.5f, -0.41f);
    glEnd();
    glLineWidth(1.0f);
    // Draw legs
    glLineWidth(4.0f);
    glColor3f(0.1f, 0.1f, 0.1f);
    glBegin(GL_LINES);
    glVertex2f(0.435f, -0.485f);
    glVertex2f(0.425f, -0.555f);
    glVertex2f(0.465f, -0.485f);
    glVertex2f(0.475f, -0.555f);
    glEnd();
    glLineWidth(1.0f);
    // Draw feet
    glColor3f(0.2f, 0.2f, 0.2f);
    drawCircle(0.425f, -0.555f, 0.008f, 10);
    drawCircle(0.475f, -0.555f, 0.008f, 10);
    glColor3f(0.0f, 0.0f, 0.0f);
    drawCircle(0.438f, -0.338f, 0.005f, 10);
    drawCircle(0.462f, -0.338f, 0.005f, 10);
    glBegin(GL_LINE_STRIP);
    glVertex2f(0.438f, -0.355f);
    glVertex2f(0.45f, -0.36f);
    glVertex2f(0.462f, -0.355f);
    glEnd();

    // Draw head
    glColor3f(1.0f, 0.8f, 0.6f);
    drawCircle(0.55f, y, headRadius, 30);
    // Draw body
    glColor3f(0.2f, 0.3f, 0.8f);
    glBegin(GL_QUADS);
    glVertex2f(0.525f, -0.395f);
    glVertex2f(0.575f, -0.395f);
    glVertex2f(0.575f, -0.485f);
    glVertex2f(0.525f, -0.485f);
    glEnd();
    // Draw arms
    glLineWidth(4.0f);
    glColor3f(1.0f, 0.8f, 0.6f);
    glBegin(GL_LINES);
    glVertex2f(0.5f, -0.41f);
    glVertex2f(0.6f, -0.41f);
    glEnd();
    glLineWidth(1.0f);
    // Draw legs
    glLineWidth(4.0f);
    glColor3f(0.1f, 0.1f, 0.1f);
    glBegin(GL_LINES);
    glVertex2f(0.535f, -0.485f);
    glVertex2f(0.525f, -0.555f);
    glVertex2f(0.565f, -0.485f);
    glVertex2f(0.575f, -0.555f);
    glEnd();
    glLineWidth(1.0f);
    // Draw feet
    glColor3f(0.2f, 0.2f, 0.2f);
    drawCircle(0.525f, -0.555f, 0.008f, 10);
    drawCircle(0.575f, -0.555f, 0.008f, 10);
    glColor3f(0.0f, 0.0f, 0.0f);
    drawCircle(0.538f, -0.338f, 0.005f, 10);
    drawCircle(0.562f, -0.338f, 0.005f, 10);
    glBegin(GL_LINE_STRIP);
    glVertex2f(0.538f, -0.355f);
    glVertex2f(0.55f, -0.36f);
    glVertex2f(0.562f, -0.355f);
    glEnd();

    // --- Child 16 ---
    // Draw head
    glColor3f(1.0f, 0.8f, 0.6f);
    drawCircle(0.65f, y, headRadius, 30);
    // Draw body
    glColor3f(0.2f, 0.3f, 0.8f);
    glBegin(GL_QUADS);
    glVertex2f(0.625f, -0.395f);
    glVertex2f(0.675f, -0.395f);
    glVertex2f(0.675f, -0.485f);
    glVertex2f(0.625f, -0.485f);
    glEnd();
    // Draw arms
    glLineWidth(4.0f);
    glColor3f(1.0f, 0.8f, 0.6f);
    glBegin(GL_LINES);
    glVertex2f(0.6f, -0.41f);
    glVertex2f(0.7f, -0.41f);
    glEnd();
    glLineWidth(1.0f);
    // Draw legs
    glLineWidth(4.0f);
    glColor3f(0.1f, 0.1f, 0.1f);
    glBegin(GL_LINES);
    glVertex2f(0.635f, -0.485f);
    glVertex2f(0.625f, -0.555f);
    glVertex2f(0.665f, -0.485f);
    glVertex2f(0.675f, -0.555f);
    glEnd();
    glLineWidth(1.0f);
    // Draw feet
    glColor3f(0.2f, 0.2f, 0.2f);
    drawCircle(0.625f, -0.555f, 0.008f, 10);
    drawCircle(0.675f, -0.555f, 0.008f, 10);
    glColor3f(0.0f, 0.0f, 0.0f);
    drawCircle(0.638f, -0.338f, 0.005f, 10);
    drawCircle(0.662f, -0.338f, 0.005f, 10);
    glBegin(GL_LINE_STRIP);
    glVertex2f(0.638f, -0.355f);
    glVertex2f(0.65f, -0.36f);
    glVertex2f(0.662f, -0.355f);
    glEnd();

    // --- Child 17 ---
    // Draw head
    glColor3f(1.0f, 0.8f, 0.6f);
    drawCircle(0.75f, y, headRadius, 30);
    // Draw body
    glColor3f(0.2f, 0.3f, 0.8f);
    glBegin(GL_QUADS);
    glVertex2f(0.725f, -0.395f);
    glVertex2f(0.775f, -0.395f);
    glVertex2f(0.775f, -0.485f);
    glVertex2f(0.725f, -0.485f);
    glEnd();
    // Draw arms
    glLineWidth(4.0f);
    glColor3f(1.0f, 0.8f, 0.6f);
    glBegin(GL_LINES);
    glVertex2f(0.7f, -0.41f);
    glVertex2f(0.8f, -0.41f);
    glEnd();
    glLineWidth(1.0f);
    // Draw legs
    glLineWidth(4.0f);
    glColor3f(0.1f, 0.1f, 0.1f);
    glBegin(GL_LINES);
    glVertex2f(0.735f, -0.485f);
    glVertex2f(0.725f, -0.555f);
    glVertex2f(0.765f, -0.485f);
    glVertex2f(0.775f, -0.555f);
    glEnd();
    glLineWidth(1.0f);
    // Draw feet
    glColor3f(0.2f, 0.2f, 0.2f);
    drawCircle(0.725f, -0.555f, 0.008f, 10);
    drawCircle(0.775f, -0.555f, 0.008f, 10);
    glColor3f(0.0f, 0.0f, 0.0f);
    drawCircle(0.738f, -0.338f, 0.005f, 10);
    drawCircle(0.762f, -0.338f, 0.005f, 10);
    glBegin(GL_LINE_STRIP);
    glVertex2f(0.738f, -0.355f);
    glVertex2f(0.75f, -0.36f);
    glVertex2f(0.762f, -0.355f);
    glEnd();

    // --- Child 18 ---
    // Draw head
    glColor3f(1.0f, 0.8f, 0.6f);
    drawCircle(0.85f, y, headRadius, 30);
    // Draw body
    glColor3f(0.2f, 0.3f, 0.8f);
    glBegin(GL_QUADS);
    glVertex2f(0.825f, -0.395f);
    glVertex2f(0.875f, -0.395f);
    glVertex2f(0.875f, -0.485f);
    glVertex2f(0.825f, -0.485f);
    glEnd();
    // Draw arms
    glLineWidth(4.0f);
    glColor3f(1.0f, 0.8f, 0.6f);
    glBegin(GL_LINES);
    glVertex2f(0.8f, -0.41f);
    glVertex2f(0.9f, -0.41f);
    glEnd();
    glLineWidth(1.0f);
    // Draw legs
    glLineWidth(4.0f);
    glColor3f(0.1f, 0.1f, 0.1f);
    glBegin(GL_LINES);
    glVertex2f(0.835f, -0.485f);
    glVertex2f(0.825f, -0.555f);
    glVertex2f(0.865f, -0.485f);
    glVertex2f(0.875f, -0.555f);
    glEnd();
    glLineWidth(1.0f);
    // Draw feet
    glColor3f(0.2f, 0.2f, 0.2f);
    drawCircle(0.825f, -0.555f, 0.008f, 10);
    drawCircle(0.875f, -0.555f, 0.008f, 10);
    glColor3f(0.0f, 0.0f, 0.0f);
    drawCircle(0.838f, -0.338f, 0.005f, 10);
    drawCircle(0.862f, -0.338f, 0.005f, 10);
    glBegin(GL_LINE_STRIP);
    glVertex2f(0.838f, -0.355f);
    glVertex2f(0.85f, -0.36f);
    glVertex2f(0.862f, -0.355f);
    glEnd();

    // --- Child 19 ---
    // Draw head
    glColor3f(1.0f, 0.8f, 0.6f);
    drawCircle(0.95f, y, headRadius, 30);
    // Draw body
    glColor3f(0.2f, 0.3f, 0.8f);
    glBegin(GL_QUADS);
    glVertex2f(0.925f, -0.395f);
    glVertex2f(0.975f, -0.395f);
    glVertex2f(0.975f, -0.485f);
    glVertex2f(0.925f, -0.485f);
    glEnd();
    // Draw arms
    glLineWidth(4.0f);
    glColor3f(1.0f, 0.8f, 0.6f);
    glBegin(GL_LINES);
    glVertex2f(0.9f, -0.41f);
    glVertex2f(1.0f, -0.41f);
    glEnd();
    glLineWidth(1.0f);
    // Draw legs
    glLineWidth(4.0f);
    glColor3f(0.1f, 0.1f, 0.1f);
    glBegin(GL_LINES);
    glVertex2f(0.935f, -0.485f);
    glVertex2f(0.925f, -0.555f);
    glVertex2f(0.965f, -0.485f);
    glVertex2f(0.975f, -0.555f);
    glEnd();
    glLineWidth(1.0f);
    // Draw feet
    glColor3f(0.2f, 0.2f, 0.2f);
    drawCircle(0.925f, -0.555f, 0.008f, 10);
    drawCircle(0.975f, -0.555f, 0.008f, 10);
    glColor3f(0.0f, 0.0f, 0.0f);
    drawCircle(0.938f, -0.338f, 0.005f, 10);
    drawCircle(0.962f, -0.338f, 0.005f, 10);
    glBegin(GL_LINE_STRIP);
    glVertex2f(0.938f, -0.355f);
    glVertex2f(0.95f, -0.36f);
    glVertex2f(0.962f, -0.355f);
    glEnd();
}

void drawCrow() {
    glColor3f(0.1f, 0.1f, 0.1f);
    glLineWidth(2.0f);
    float s = 0.5f; // scale for smaller crows

    // Crow 1
    glPushMatrix();
    glTranslatef(crowOffset, 0.0f, 0.0f);
    glBegin(GL_LINES);
    glVertex2f(-0.7f, 0.8f);
    glVertex2f(-0.72f, 0.83f);
    glVertex2f(-0.7f, 0.8f);
    glVertex2f(-0.68f, 0.83f);
    glEnd();
    glPopMatrix();

    // Crow 2
    glPushMatrix();
    glTranslatef(crowOffset * 1.2f, 0.0f, 0.0f);
    glBegin(GL_LINES);
    glVertex2f(-0.5f, 0.9f);
    glVertex2f(-0.52f, 0.93f);
    glVertex2f(-0.5f, 0.9f);
    glVertex2f(-0.48f, 0.93f);
    glEnd();
    glPopMatrix();


    // Crow 3

    glPushMatrix();
    glTranslatef(crowOffset * 1.5f, 0.0f, 0.0f);
    glBegin(GL_LINES);
    glVertex2f(0.0f, 0.95f);
    glVertex2f(-0.02f, 0.98f);
    glVertex2f(0.0f, 0.95f);
    glVertex2f(0.02f, 0.98f);
    glEnd();
    glPopMatrix();

    // Crow 4
    glPushMatrix();
    glTranslatef(crowOffset * 1.8f, 0.0f, 0.0f);
    glBegin(GL_LINES);
    glVertex2f(0.5f, 0.85f);
    glVertex2f(0.48f, 0.88f);
    glVertex2f(0.5f, 0.85f);
    glVertex2f(0.52f, 0.88f);
    glEnd();
    glPopMatrix();

    glLineWidth(1.0f);
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT);
    drawbackground();
    drawBuilding();

    drawTree(-0.85f, 0.0f);
    drawTree(-0.95f, 0.0f);
    drawTree(-0.65f, 0.0f);
    drawTree(-0.65f, 0.0f);
    drawTree(-0.75f, 0.0f);
    drawTree(-0.55f, 0.0f);
    drawTree(0.65f, -0.2f);
    drawTree(0.56f, -0.2f);
    drawTree(0.35f, -0.05f);
    drawTree(0.26f, -0.07f);
    drawCrow();

    drawChildren();
    drawRain();
    glFlush();
}

void init() {
    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(-1.0, 1.0, -1.0, 1.0);

    PlaySound(TEXT("crow-94164.wav"), NULL, SND_FILENAME | SND_ASYNC | SND_LOOP);
    initRain();
}

void keyboard(int key, int x, int y) {
    if (key == GLUT_KEY_UP) {
        cloudSpeed *= 1.5f;
        crowSpeed *= 1.5f;
        if (cloudSpeed > 0.01f) cloudSpeed = 0.01f;
        if (crowSpeed > 0.02f) crowSpeed = 0.02f;
    } else if (key == GLUT_KEY_DOWN) {
        cloudSpeed *= 0.5f;
        crowSpeed *= 0.5f;
        if (cloudSpeed < 0.000001f) cloudSpeed = 0.000001f;
        if (crowSpeed < 0.000001f) crowSpeed = 0.000001f;
    } else if (key == GLUT_KEY_RIGHT) {
        rainSpeed *= 1.5f;
        if (rainSpeed > 0.05f) rainSpeed = 0.05f; // Maximum rain speed
    } else if (key == GLUT_KEY_LEFT) {
        rainSpeed *= 0.5f;
        if (rainSpeed < 0.001f) rainSpeed = 0.001f; // Minimum rain speed
    }
}

void toggleSound() {
    if (!isMuted) {
        PlaySound(NULL, 0, 0); // Stop all sounds
        isMuted = true;
    } else {
        if (isRaining) {
            PlaySound(TEXT("distant-thunder-320067.wav"), NULL, SND_FILENAME | SND_ASYNC | SND_LOOP);
        } else if (isSunset || isNight) {
            // During sunset or night, play a more ambient sound (or keep crow for now)
            PlaySound(TEXT("crow-94164.wav"), NULL, SND_FILENAME | SND_ASYNC | SND_LOOP);
        } else {
            PlaySound(TEXT("crow-94164.wav"), NULL, SND_FILENAME | SND_ASYNC | SND_LOOP);
        }
        isMuted = false;
    }
}

void mouse(int button, int state, int x, int y) {
    static int lastClickTime = 0;
    int currentTime = glutGet(GLUT_ELAPSED_TIME);
    if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN) {
        if (currentTime - lastClickTime < 400) { // 400 ms for double click
            toggleSound();
        }
        lastClickTime = currentTime;
    }
}

void idle() {
    cloudOffset += cloudSpeed;
    if (cloudOffset > 2.0f) cloudOffset = -2.0f;

    crowOffset += crowSpeed;
    if (crowOffset > 2.0f) crowOffset = -2.0f;

    rainOffset += rainSpeed;
    if (rainOffset > 1.0f) rainOffset = -1.0f;

    // Day-night cycle animation
    if (isDayNightCycle) {
        cycleDuration += cycleSpeed;
        cycleProgress = cycleDuration;

        if (cycleProgress >= 1.0f) {
            // Cycle complete, restart
            cycleProgress = 0.0f;
            cycleDuration = 0.0f;
        }
    }

    // Sunset animation
    if (isSunset) {
        sunsetDuration += sunsetSpeed;
        sunsetProgress = sunsetDuration;

        if (sunsetProgress >= 1.0f) {
            // Sunset animation complete, transition to night
            isSunset = false;
            isNight = true;
            sunsetProgress = 0.0f;
            sunsetDuration = 0.0f;
        }
    }

    glutPostRedisplay();
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_SINGLE | GLUT_RGB);
    glutInitWindowSize(1920, 1080);
    glutInitWindowPosition(0,0);
    glutCreateWindow("School");
    init();
    glutDisplayFunc(display);
    glutIdleFunc(idle);
    glutSpecialFunc(keyboard);
    glutKeyboardFunc(keyboardNormal); // Register normal key handler
    glutMouseFunc(mouse);
    glutMainLoop();
    return 0;
}

