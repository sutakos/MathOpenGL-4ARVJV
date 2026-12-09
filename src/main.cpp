#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include "curves/BSpline.h"

// ---------- ETAT ----------
std::vector<BSpline> curves(1);   // Q2 : nombre quelconque de courbes
int  active = 0;                  // courbe active
int  sel = -1;                    // point sélectionné (courbe active)
int  draggedPoint = -1;
int  steps = 100;
bool showCompare = false;         // Q1c : superpose le nodal uniforme

BSpline& cur() { return curves[active]; }

const float COLORS[6][3] = {
    {0.2f, 0.5f, 1.0f}, {0.3f, 0.9f, 0.4f}, {0.9f, 0.4f, 0.9f},
    {1.0f, 0.8f, 0.2f}, {0.2f, 0.9f, 0.9f}, {1.0f, 0.5f, 0.4f}
};

// ---------- OUTILS ----------
void rebuild() {
    BSpline& c = cur();
    bool wasCustom = c.customKnots;
    c.ensureKnots();
    if (wasCustom && !c.customKnots)
        std::cout << "Nodal perso invalide (nombre de points/degre change) -> retour a l'uniforme.\n";
}

void printInfo() {
    BSpline& c = cur();
    std::cout << "courbe " << active + 1 << "/" << curves.size()
              << " | p=" << c.degree << " | points=" << c.pts.size()
              << " | nodal=" << (c.customKnots ? "perso" : (c.clamped ? "uniforme clamped" : "uniforme"))
              << " | pas=" << steps << " | comparaison=" << (showCompare ? "ON" : "OFF") << "\n";
    if (!c.knots.empty()) {
        std::cout << "  noeuds: ";
        for (double k : c.knots) std::cout << k << ' ';
        std::cout << "\n";
    }
}

void askDegree() {
    int p;
    std::cout << "Degre p : " << std::flush;
    if (std::cin >> p && p >= 1) { cur().degree = p; rebuild(); }
    else std::cout << "Degre invalide.\n";
    std::cin.clear();
    std::cin.ignore(100000, '\n');
}

void askKnots() {
    BSpline& c = cur();
    if (!c.isValid()) { std::cout << "Il faut au moins p+1 points.\n"; return; }
    std::cout << "Entre " << c.knots.size()
              << " noeuds croissants separes par des espaces (ex: 0 1 2 4 5 7 8 9 10 11), puis Entree : "
              << std::flush;
    std::string line;
    std::getline(std::cin, line);
    std::istringstream iss(line);
    std::vector<double> k;
    double v;
    while (iss >> v) k.push_back(v);
    if (c.setKnots(k)) std::cout << "Vecteur nodal non-uniforme applique.\n";
    else std::cout << "Invalide : il faut exactement " << c.knots.size() << " valeurs croissantes.\n";
}

// ---------- CALLBACKS ----------
void mouse_button_callback(GLFWwindow* w, int button, int action, int) {
    if (button != GLFW_MOUSE_BUTTON_LEFT) return;
    double x, y;
    glfwGetCursorPos(w, &x, &y);
    if (action == GLFW_PRESS) {
        for (int i = 0; i < (int)cur().pts.size(); ++i) {
            double dx = cur().pts[i].x - x, dy = cur().pts[i].y - y;
            if (dx * dx + dy * dy < 100) { draggedPoint = i; sel = i; return; }
        }
        cur().pts.push_back(Vec2(x, y));
        sel = (int)cur().pts.size() - 1;
        rebuild();
    } else {
        draggedPoint = -1;
    }
}

void cursor_callback(GLFWwindow*, double x, double y) {
    if (draggedPoint != -1 && draggedPoint < (int)cur().pts.size()) {
        cur().pts[draggedPoint].x = x;
        cur().pts[draggedPoint].y = y;
    }
}

void key_callback(GLFWwindow*, int key, int, int action, int) {
    if (action != GLFW_PRESS && action != GLFW_REPEAT) return;
    BSpline& c = cur();
    switch (key) {
        // --- Q1a : degre ---
        case GLFW_KEY_UP:   c.degree++; rebuild(); break;
        case GLFW_KEY_DOWN: if (c.degree > 1) c.degree--; rebuild(); break;
        case GLFW_KEY_P:    askDegree(); break;

        // --- Q1c : nodal ---
        case GLFW_KEY_K: c.clamped = !c.clamped; c.customKnots = false; rebuild(); break;
        case GLFW_KEY_V: askKnots(); break;
        case GLFW_KEY_R: c.customKnots = false; rebuild(); break;
        case GLFW_KEY_U: showCompare = !showCompare; break;

        // --- Q3 : repetition de point / noeud ---
        case GLFW_KEY_D:
            if (sel >= 0 && sel < (int)c.pts.size()) {
                c.pts.insert(c.pts.begin() + sel + 1, c.pts[sel]);
                rebuild();
            }
            break;
        case GLFW_KEY_I:
            if (sel >= 0 && c.interpolatePoint(sel))
                std::cout << "Noeud de multiplicite p applique : la courbe passe par P" << sel << ".\n";
            else std::cout << "Impossible pour ce point (hors domaine : il faut p-1 <= i <= n). "
                              "Pour les extremites, utilise K.\n";
            break;

        // --- Q2 : plusieurs courbes ---
        case GLFW_KEY_N: {
            BSpline b;
            b.degree = c.degree;
            curves.push_back(b);
            active = (int)curves.size() - 1;
            sel = -1;
            break;
        }
        case GLFW_KEY_TAB:
            active = (active + 1) % (int)curves.size();
            sel = -1;
            break;
        case GLFW_KEY_X:
            if (curves.size() > 1) {
                curves.erase(curves.begin() + active);
                if (active >= (int)curves.size()) active = (int)curves.size() - 1;
            } else {
                c.pts.clear(); c.knots.clear(); c.customKnots = false;
            }
            sel = -1;
            break;
        case GLFW_KEY_C: c.pts.clear(); c.knots.clear(); c.customKnots = false; sel = -1; break;

        // --- pas ---
        case GLFW_KEY_EQUAL: case GLFW_KEY_KP_ADD:      steps += 10; break;
        case GLFW_KEY_MINUS: case GLFW_KEY_KP_SUBTRACT: if (steps > 10) steps -= 10; break;
        default: return;
    }
    printInfo();
}

// ---------- AFFICHAGE ----------
void drawStrip(const std::vector<Vec2>& v) {
    glBegin(GL_LINE_STRIP);
    for (auto& p : v) glVertex2d(p.x, p.y);
    glEnd();
}

void render() {
    glClear(GL_COLOR_BUFFER_BIT);

    for (int ci = 0; ci < (int)curves.size(); ++ci) {
        BSpline& c = curves[ci];
        bool isActive = (ci == active);
        const float* col = COLORS[ci % 6];

        // polygone de controle
        glColor3f(isActive ? 0.5f : 0.25f, isActive ? 0.5f : 0.25f, isActive ? 0.5f : 0.25f);
        drawStrip(c.pts);

        // points de controle
        glPointSize(isActive ? 8.0f : 5.0f);
        glColor3f(1, 1, 1);
        glBegin(GL_POINTS);
        for (auto& p : c.pts) glVertex2d(p.x, p.y);
        glEnd();

        // courbe
        if (c.isValid()) {
            glColor3f(col[0], col[1], col[2]);
            glLineWidth(isActive ? 3.0f : 1.5f);
            drawStrip(c.sample(steps));
            glLineWidth(1.0f);
        }

        // comparaison : meme courbe avec nodal uniforme (orange, active seulement)
        if (isActive && showCompare && c.isValid()) {
            BSpline ref = c;
            ref.customKnots = false;
            ref.resetKnots();
            glColor3f(1.0f, 0.5f, 0.0f);
            drawStrip(ref.sample(steps));
        }
    }

    // point selectionne en rouge
    BSpline& c = cur();
    if (sel >= 0 && sel < (int)c.pts.size()) {
        glPointSize(12.0f);
        glColor3f(1, 0, 0);
        glBegin(GL_POINTS);
        glVertex2d(c.pts[sel].x, c.pts[sel].y);
        glEnd();
    }
}

int main() {
    if (!glfwInit()) return -1;
    GLFWwindow* window = glfwCreateWindow(800, 600, "BSpline", NULL, NULL);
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

    std::cout <<
        "--- COMMANDES ---\n"
        "Clic          : ajouter / selectionner+deplacer un point\n"
        "Haut/Bas, P   : degre p (P = saisie console)\n"
        "K             : nodal clamped on/off (interpole P0 et Pn)\n"
        "V             : saisir un vecteur nodal non-uniforme (console)\n"
        "R             : revenir au nodal uniforme\n"
        "U             : superposer la courbe uniforme (orange) pour comparer\n"
        "D             : dupliquer le point selectionne (multiplicite de point)\n"
        "I             : noeud de multiplicite p => passe par le point selectionne\n"
        "N / TAB / X   : nouvelle courbe / courbe suivante / supprimer la courbe\n"
        "+ / -         : pas d'echantillonnage\n"
        "C             : effacer la courbe active\n";

    while (!glfwWindowShouldClose(window)) {
        render();
        glfwSwapBuffers(window);
        glfwPollEvents();
    }
    glfwTerminate();
    return 0;
}