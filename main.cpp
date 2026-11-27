// A Day in the City
// Keys: SPACE = pause/resume, R = restart, ESC = quit
#ifdef __APPLE__
  #include <GLUT/glut.h>
#else
  #include <GL/glut.h>
#endif
#include <cmath>
#include <cstdlib>

const int W = 1000, H = 600;
const float DUR = 150.0f, PI = 3.14159265f, GROUND = 145;

float T = 0, L = 1;
bool paused = false;
int lastMs = 0;

float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
float mixf(float a, float b, float t)   { return a + (b - a) * t; }

// Darken colors smoothly at evening and night
void sc(float r, float g, float b, float a = 1) {
    float k = 0.28f + 0.72f * L;
    glColor4f(r * k, g * k, b * k, a);
}

void rect(float x, float y, float w, float h) {
    glBegin(GL_QUADS);
    glVertex2f(x, y); glVertex2f(x + w, y); glVertex2f(x + w, y + h); glVertex2f(x, y + h);
    glEnd();
}

void circle(float x, float y, float r, int n = 24) {
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(x, y);
    for (int i = 0; i <= n; i++) {
        float a = 2 * PI * i / n;
        glVertex2f(x + r * cosf(a), y + r * sinf(a));
    }
    glEnd();
}

void text(const char* s, float cx, float y, float a) {
    int w = 0;
    for (const char* p = s; *p; p++) w += glutBitmapWidth(GLUT_BITMAP_TIMES_ROMAN_24, *p);
    glColor4f(1, 1, 1, a);
    glRasterPos2f(cx - w / 2.0f, y);
    for (const char* p = s; *p; p++) glutBitmapCharacter(GLUT_BITMAP_TIMES_ROMAN_24, *p);
}

// 0 = red, 1 = yellow, 2 = green (every 14s)
int lightState() {
    float p = fmodf(T, 14.0f);
    return p < 6 ? 2 : (p < 8 ? 1 : 0);
}

// lane 0 = bottom (moves right), lane 1 = top (moves left)
struct Car { float x, spd; int lane; float r, g, b; };
Car cars[4] = {
    { -120, 80, 0, 0.9f, 0.2f, 0.2f },
    {  320, 75, 0, 0.2f, 0.5f, 0.9f },
    {  950, 80, 1, 0.9f, 0.8f, 0.1f },
    {  420, 75, 1, 0.2f, 0.7f, 0.3f }
};

void resetCars() {
    cars[0].x = -120; cars[1].x = 320; cars[2].x = 950; cars[3].x = 420;
}

void updateCars(float dt) {
    int st = lightState();
    for (int i = 0; i < 4; i++) {
        Car& c = cars[i];
        float dir = c.lane == 0 ? 1.0f : -1.0f;
        float step = c.spd * dt * dir;
        bool stop = false;

        // Stop before crosswalk at x = 500 when red or yellow
        if (st < 2) {
            if (c.lane == 0 && c.x + 45 <= 450 && c.x + 45 + step > 450) stop = true;
            if (c.lane == 1 && c.x - 45 >= 550 && c.x - 45 + step < 550) stop = true;
        }

        // Keep safe distance behind another car in the same lane
        for (int j = 0; j < 4; j++) {
            if (j == i || cars[j].lane != c.lane) continue;
            float distAhead = (cars[j].x - c.x) * dir;
            if (distAhead > 0 && distAhead < 115.0f) stop = true;
        }

        if (!stop) c.x += step;

        // Wrap around screen edges
        if (c.lane == 0 && c.x > W + 100) c.x = -100;
        if (c.lane == 1 && c.x < -100)    c.x = W + 100;
    }
}

void drawSkyAndSunMoon() {
    // Evening glow peaks around L = 0.35 (when sun sets into dusk)
    float evening = clampf(1.0f - fabsf(L - 0.35f) * 3.0f, 0, 1);

    float topR = mixf(mixf(0.02f, 0.30f, L), 0.38f, evening);
    float topG = mixf(mixf(0.03f, 0.60f, L), 0.16f, evening);
    float topB = mixf(mixf(0.12f, 0.95f, L), 0.36f, evening);

    float botR = mixf(mixf(0.05f, 0.70f, L), 0.98f, evening);
    float botG = mixf(mixf(0.08f, 0.85f, L), 0.42f, evening);
    float botB = mixf(mixf(0.20f, 1.00f, L), 0.22f, evening);

    glBegin(GL_QUADS);
    glColor3f(clampf(botR, 0, 1), clampf(botG, 0, 1), clampf(botB, 0, 1));
    glVertex2f(0, GROUND); glVertex2f(W, GROUND);
    glColor3f(clampf(topR, 0, 1), clampf(topG, 0, 1), clampf(topB, 0, 1));
    glVertex2f(W, H); glVertex2f(0, H);
    glEnd();

    float a = 2 * PI * T / DUR;
    glColor4f(1.0f, mixf(0.55f, 0.90f, L), mixf(0.20f, 0.40f, L), 1);
    circle(500 - 450 * cosf(a), 190 + 300 * sinf(a), 32);

    glColor4f(0.95f, 0.95f, 0.85f, 1);
    circle(500 + 450 * cosf(a), 190 - 300 * sinf(a), 24);

    float cx = fmodf(120 + T * 15, W + 200) - 100;
    glColor4f(mixf(0.55f, 1.0f, L), mixf(0.35f, 0.95f, L), mixf(0.35f, 0.95f, L), 0.85f);
    circle(cx, 500, 22); circle(cx + 24, 506, 26); circle(cx + 48, 500, 22);
}

// Simple V-shaped stick birds flapping across the sky
void drawBirds() {
    float bx[4] = { 0, 38, 72, 110 };
    float by[4] = { 0, 14, -8, 10 };
    glLineWidth(2.0f);
    sc(0.15f, 0.12f, 0.18f);

    for (int i = 0; i < 4; i++) {
        float x = fmodf(180 + bx[i] + T * 55, W + 200) - 100;
        float y = 450 + by[i] + 8 * sinf(T * 2 + i);
        float flap = sinf(T * 8 + i * 1.4f) * 9.0f;

        glBegin(GL_LINE_STRIP);
        glVertex2f(x - 10, y + flap);
        glVertex2f(x,      y);
        glVertex2f(x + 10, y + flap);
        glEnd();
    }
    glLineWidth(1.0f);
}

void drawCityAndRoad() {
    int bx[5] = { 20, 210, 410, 620, 810 };
    int bh[5] = { 220, 300, 260, 330, 240 };
    for (int i = 0; i < 5; i++) {
        sc(0.45f, 0.5f, 0.65f);
        rect(bx[i], GROUND, 160, bh[i]);
        for (int r = 1; r < bh[i] / 35; r++) {
            for (int c = 0; c < 5; c++) {
                if (L < 0.45f && (i + r + c) % 2 == 0) glColor3f(1, 0.9f, 0.4f);
                else sc(0.6f, 0.8f, 0.95f);
                rect(bx[i] + 15 + c * 28, GROUND + 15 + r * 35, 14, 18);
            }
        }
    }

    sc(0.6f, 0.6f, 0.6f); rect(0, 115, W, 30); // sidewalk
    sc(0.22f, 0.22f, 0.25f); rect(0, 0, W, 115); // road
    sc(1, 0.85f, 0.2f);
    for (int x = 0; x < W; x += 60) rect(x, 56, 30, 4); // center divider between lanes

    // Traffic light at x = 500
    int st = lightState();
    sc(0.2f, 0.2f, 0.2f); rect(497, 122, 6, 70); rect(489, 192, 22, 48);
    float lc[3][3] = { {1, 0.1f, 0.1f}, {1, 0.85f, 0.1f}, {0.1f, 1, 0.2f} };
    for (int i = 0; i < 3; i++) {
        float k = (i == 0 && st == 0) || (i == 1 && st == 1) || (i == 2 && st == 2) ? 1.0f : 0.2f;
        glColor3f(lc[i][0] * k, lc[i][1] * k, lc[i][2] * k);
        circle(500, 228 - i * 14, 5);
    }
}

void drawWalker() {
    float px = fmodf(T * 35, W + 80) - 40;
    float leg = sinf(T * 7) * 20;
    glPushMatrix(); glTranslatef(px, 120, 0);
    sc(0.2f, 0.2f, 0.5f); rect(-4, 0, 8, 20 + leg * 0.2f); rect(2, 0, 8, 20 - leg * 0.2f);
    sc(0.9f, 0.3f, 0.2f); rect(-6, 20, 18, 22);
    sc(0.95f, 0.75f, 0.6f); circle(3, 50, 8);
    glPopMatrix();
}

void drawCars() {
    for (int i = 0; i < 4; i++) {
        Car& c = cars[i];
        float y = c.lane == 0 ? 12 : 68;
        glPushMatrix(); glTranslatef(c.x, y, 0);
        if (c.lane == 1) glScalef(-1, 1, 1);
        sc(c.r, c.g, c.b); rect(-45, 5, 90, 18); rect(-25, 23, 50, 12);
        glColor3f(0.1f, 0.1f, 0.1f); circle(-25, 0, 9); circle(25, 0, 9);
        glPopMatrix();
    }
}

void display() {
    L = clampf(0.5f + 1.5f * sinf(2 * PI * T / DUR), 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);

    drawSkyAndSunMoon();
    drawBirds();
    drawCityAndRoad();
    drawWalker();
    drawCars();

    if (T < 7) {
        float a = T < 1 ? T : (T > 5 ? (7 - T) / 2.0f : 1.0f);
        glColor4f(0, 0, 0, 0.45f * a); rect(250, 270, 500, 90);
       text("A Day in the City", W / 2.0f, 320, a);

    }
    if (T > DUR - 8) {
        float a = clampf((T - (DUR - 8)) / 2.0f, 0, 1);
        text("The End", W / 2.0f, 300, a);
    }

    glutSwapBuffers();
}

void timer(int) {
    int now = glutGet(GLUT_ELAPSED_TIME);
    float dt = clampf((now - lastMs) / 1000.0f, 0, 0.1f);
    lastMs = now;
    if (!paused) { T = clampf(T + dt, 0, DUR); updateCars(dt); }
    glutPostRedisplay();
    glutTimerFunc(16, timer, 0);
}

void keyboard(unsigned char k, int, int) {
    if (k == 27) exit(0);
    if (k == ' ') paused = !paused;
    if (k == 'r' || k == 'R') { T = 0; resetCars(); }
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(W, H);
    glutCreateWindow("A Day in the City");

    glMatrixMode(GL_PROJECTION); glLoadIdentity(); gluOrtho2D(0, W, 0, H);
    glMatrixMode(GL_MODELVIEW);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glutDisplayFunc(display);
    glutKeyboardFunc(keyboard);
    lastMs = glutGet(GLUT_ELAPSED_TIME);
    glutTimerFunc(16, timer, 0);
    glutMainLoop();
    return 0;
}
