#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include "curves/BSpline.h"

BSpline curve;
int steps = 100;
int draggedPoint = -1;

void rebuild() {
    if ((int)curve.pts.size() > curve.degree) curve.resetKnots();
}

void mouse_button_callback(GLFWwindow* w, int button, int action, int) {
    if (button != GLFW_MOUSE_BUTTON_LEFT) return;
    double x, y;
    glfwGetCursorPos(w, &x, &y);
    if (action == GLFW_PRESS) {
        for (int i = 0; i < (int)curve.pts.size(); ++i) {
            double dx = curve.pts[i].x - x, dy = curve.pts[i].y - y;
            if (dx * dx + dy * dy < 100) { draggedPoint = i; return; }
        }
        curve.pts.push_back(Vec2(x, y));
        rebuild();
    } else {
        draggedPoint = -1;
    }
}

void cursor_callback(GLFWwindow*, double x, double y) {
    if (draggedPoint != -1) {
        curve.pts[draggedPoint].x = x;
        curve.pts[draggedPoint].y = y;
    }
}

void key_callback(GLFWwindow*, int key, int, int action, int) {
    if (action != GLFW_PRESS && action != GLFW_REPEAT) return;
    switch (key) {
        case GLFW_KEY_UP:    curve.degree++; rebuild(); break;
        case GLFW_KEY_DOWN:  if (curve.degree > 1) curve.degree--; rebuild(); break;
        case GLFW_KEY_K:     curve.clamped = !curve.clamped; rebuild(); break;
        case GLFW_KEY_C:     curve.pts.clear(); curve.knots.clear(); break;
        case GLFW_KEY_EQUAL: case GLFW_KEY_KP_ADD:      steps += 10; break;
        case GLFW_KEY_MINUS: case GLFW_KEY_KP_SUBTRACT: if (steps > 10) steps -= 10; break;
    }
    std::cout << "degre p=" << curve.degree
              << " | clamped=" << curve.clamped
              << " | pas=" << steps
              << " | points=" << curve.pts.size() << std::endl;
}

void render() {
    glClear(GL_COLOR_BUFFER_BIT);

    // polygone de contrôle
    glColor3f(0.4f, 0.4f, 0.4f);
    glBegin(GL_LINE_STRIP);
    for (auto& p : curve.pts) glVertex2d(p.x, p.y);
    glEnd();

    // points de contrôle
    glColor3f(1, 1, 1);
    glPointSize(8.0f);
    glBegin(GL_POINTS);
    for (auto& p : curve.pts) glVertex2d(p.x, p.y);
    glEnd();

    // courbe B-Spline
    if (curve.isValid()) {
        auto s = curve.sample(steps);
        glColor3f(0.2f, 0.5f, 1.0f);
        glLineWidth(2.0f);
        glBegin(GL_LINE_STRIP);
        for (auto& p : s) glVertex2d(p.x, p.y);
        glEnd();
        glLineWidth(1.0f);
    }
}

int main() {
    if (!glfwInit()) return -1;
    GLFWwindow* window = glfwCreateWindow(800, 600, "BSpline test", NULL, NULL);
    if (!window) { glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);
    glewInit();

    glfwSetMouseButtonCallback(window, mouse_button_callback);
    glfwSetCursorPosCallback(window, cursor_callback);
    glfwSetKeyCallback(window, key_callback);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, 800, 600, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);

    std::cout << "Clic: ajouter/deplacer | Haut/Bas: degre p | K: clamped on/off\n"
                 "+/-: pas | C: effacer\n";

    while (!glfwWindowShouldClose(window)) {
        render();
        glfwSwapBuffers(window);
        glfwPollEvents();
    }
    glfwTerminate();
    return 0;
}