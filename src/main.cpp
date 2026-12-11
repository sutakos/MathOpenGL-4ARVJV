#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <vector>
#include <iostream>
#include <chrono>
#include <cstdlib>
#include <cmath>
#include <algorithm>
#include <string>
#include "curves/Bezier.h"

// --- VARIABLES GLOBALES ---
double t_visuel = 0.5;         // Le 't' pour l'animation du squelette
int draggedPoint = -1;         // Index du point déplacé
noeud* tete = nullptr;
noeud* courbe_active = tete;

int width = 800, height = 600;

void dessinerSqueletteCasteljau(std::vector<Point> pts, double t)
{
    if (pts.size() < 2) return;
    while (pts.size() > 1)
    {
        std::vector<Point> nouveaux_points;
        for (size_t i = 0; i < pts.size() - 1; ++i)
        {
            nouveaux_points.push_back({
                (1.0 - t) * pts[i].x + t * pts[i + 1].x,
                (1.0 - t) * pts[i].y + t * pts[i + 1].y
            });
        }
        glColor3f(0.2f, 0.8f, 0.2f);
        glBegin(GL_LINE_STRIP);
        for (const auto& p : nouveaux_points) glVertex2d(p.x, p.y);
        glEnd();

        glColor3f(1.0f, 1.0f, 0.0f);
        glPointSize(6.0f);
        glBegin(GL_POINTS);
        for (const auto& p : nouveaux_points) glVertex2d(p.x, p.y);
        glEnd();

        pts = nouveaux_points;
    }
    glColor3f(1.0f, 0.0f, 0.0f);
    glPointSize(10.0f);
    glBegin(GL_POINTS);
    glVertex2d(pts[0].x, pts[0].y);
    glEnd();
}

void remplirScanline(const std::vector<Point>& poly)
{
    if (poly.size() < 3) return;

    double ymin = poly[0].y, ymax = poly[0].y;
    for (const auto& p : poly)
    {
        if (p.y < ymin) ymin = p.y;
        if (p.y > ymax) ymax = p.y;
    }

    glColor4f(0.0f, 0.8f, 0.4f, 0.3f);
    glBegin(GL_LINES);

    for (int y = (int)std::ceil(ymin); y <= (int)std::floor(ymax); ++y)
    {
        std::vector<double> xs;
        for (size_t i = 0; i < poly.size(); ++i)
        {
            Point a = poly[i];
            Point b = poly[(i + 1) % poly.size()];

            if ((y >= std::min(a.y, b.y)) && (y < std::max(a.y, b.y)))
            {
                double x = a.x + (y - a.y) / (b.y - a.y) * (b.x - a.x);
                xs.push_back(x);
            }
        }

        std::sort(xs.begin(), xs.end());
        for (size_t i = 0; i + 1 < xs.size(); i += 2)
        {
            glVertex2d(xs[i], y);
            glVertex2d(xs[i + 1], y);
        }
    }
    glEnd();
}

void generer8CubiquesC2()
{
    while (tete != nullptr)
    {
        del_curves();
    }

    double margeX = 60.0;
    double largeurTotale = width - 2.0 * margeX;
    double pasX = largeurTotale / 8.0;

    for (int idx = 0; idx < 8; ++idx)
    {
        Bezier b;
        double x0 = margeX + idx * pasX;
        double x3 = x0 + pasX;
        double signe = (idx % 2 == 0) ? -1.0 : 1.0;

        b.points = {
            { x0, height * 0.5 },
            { x0 + pasX / 3.0, height * 0.5 + signe * 120.0 },
            { x0 + 2.0 * pasX / 3.0, height * 0.5 + signe * 120.0 },
            { x3, height * 0.5 }
        };

        if (idx > 0)
        {
            b.raccord = 3; // Raccord C2 sur la courbe précédente
        }

        add_curves(b);
    }

    // Replacer la courbe active sur la première cubique pour manipuler le début de la chaîne
    courbe_active = tete;
    draggedPoint = -1;
    std::cout << "8 courbes cubiques raccordees C2 generees (courbe 1 active)." << std::endl;
}

void render()
{
    glClear(GL_COLOR_BUFFER_BIT);
    for (noeud* courant = tete; courant != nullptr; courant = courant->next)
    {
        // Maintien dynamique du raccord C0 / C1 / C2 avec la courbe précédente
        if (courant->previous != nullptr && courant->curve.raccord > 0)
        {
            courant->curve.raccorder_sur(courant->previous->curve, courant->curve.raccord);
        }

        if (courant->curve.points.empty()) continue;

        // 1. Polygone de contrôle
        glColor3f(0.4f, 0.4f, 0.4f);
        glBegin(GL_LINE_STRIP);
        for (const auto& p : courant->curve.points) glVertex2d(p.x, p.y);
        glEnd();

        // 2. Courbe de Bézier (De Casteljau ou Pascal selon le mode actif)
        if (courant->curve.points.size() >= 2)
        {
            if (courant == courbe_active)
                glColor3f(0.0f, 1.0f, 0.0f); // Vert pour courbe_active
            else if (courant->curve.pascal)
                glColor3f(1.0f, 0.5f, 0.2f); // Orange pour Pascal
            else
                glColor3f(0.2f, 0.5f, 1.0f); // Bleu pour De Casteljau

            glLineWidth(2.0f);
            glBegin(GL_LINE_STRIP);
            for (int i = 0; i <= courant->curve.k; ++i)
            {
                double t = (double)i / courant->curve.k;
                Point q = courant->curve.pascal ? courant->curve.bezier_pascal(t) : courant->curve.de_casteljau(t);
                glVertex2d(q.x, q.y);
            }
            glEnd();
            glLineWidth(1.0f);

            std::vector<Point> poly = courant->curve.discretize();
            if (courant->curve.closed && courant->curve.fill)
            {
                remplirScanline(poly);
            }
        }

        // 3. Squelette visuel
        if (courant == courbe_active)
        {
            dessinerSqueletteCasteljau(courant->curve.points, t_visuel);
        }

        // 4. Points de contrôle
        glColor3f(1.0f, 1.0f, 1.0f);
        glPointSize(8.0f);
        glBegin(GL_POINTS);
        for (const auto& p : courant->curve.points) glVertex2d(p.x, p.y);
        glEnd();
    }
}

void mouse_button_callback(GLFWwindow* window, int button, int action, int mods)
{
    if (!courbe_active) return;
    if (button == GLFW_MOUSE_BUTTON_LEFT)
    {
        double xpos, ypos;
        glfwGetCursorPos(window, &xpos, &ypos);
        if (action == GLFW_PRESS)
        {
            for (int i = 0; i < (int)courbe_active->curve.points.size(); ++i)
            {
                if (Bezier::get_distance(courbe_active->curve.points[i], { xpos, ypos }) < 10.0)
                {
                    draggedPoint = i;
                    return;
                }
            }
            courbe_active->curve.points.push_back({ xpos, ypos });
        }
        else if (action == GLFW_RELEASE)
        {
            draggedPoint = -1;
        }
    }
    if (button == GLFW_MOUSE_BUTTON_RIGHT && action == GLFW_PRESS)
    {
        double xpos, ypos;
        glfwGetCursorPos(window, &xpos, &ypos);
        for (int i = 0; i < (int)courbe_active->curve.points.size(); ++i)
        {
            if (Bezier::get_distance(courbe_active->curve.points[i], { xpos, ypos }) < 10.0)
            {
                courbe_active->curve.points.erase(courbe_active->curve.points.begin() + i);
                draggedPoint = -1;
                return;
            }
        }
    }
}

void cursor_position_callback(GLFWwindow* window, double xpos, double ypos)
{
    if (draggedPoint != -1 && courbe_active != nullptr)
        courbe_active->curve.points[draggedPoint] = { xpos, ypos };
}

void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
    if (action == GLFW_PRESS && key == GLFW_KEY_N)
    {
        add_curves(Bezier());
        draggedPoint = -1;
    }
    if (action == GLFW_PRESS && key == GLFW_KEY_8)
    {
        generer8CubiquesC2();
        return;
    }
    if (!courbe_active) return;
    if (action == GLFW_PRESS)
    {
        if (key == GLFW_KEY_PAGE_UP) next_curve();
        if (key == GLFW_KEY_PAGE_DOWN) prev_curve();
        if (key == GLFW_KEY_DELETE || key == GLFW_KEY_BACKSPACE) del_curves();
        draggedPoint = -1;
    }
    if (action == GLFW_PRESS || action == GLFW_REPEAT)
    {
        if (key == GLFW_KEY_RIGHT && t_visuel < 1.0) t_visuel += 0.01;
        if (key == GLFW_KEY_LEFT && t_visuel > 0.0)  t_visuel -= 0.01;
        if (key == GLFW_KEY_UP || key == GLFW_KEY_KP_ADD || key == GLFW_KEY_EQUAL) courbe_active->curve.k += 5;
        if ((key == GLFW_KEY_DOWN || key == GLFW_KEY_KP_SUBTRACT || key == GLFW_KEY_MINUS) && courbe_active->curve.k > 5) courbe_active->curve.k -= 5;

        if (key == GLFW_KEY_L && action == GLFW_PRESS)
        {
            courbe_active->curve.close((courbe_active->curve.c + 1) % 4);
        }
        if (key == GLFW_KEY_O && action == GLFW_PRESS)
        {
            courbe_active->curve.fill = !courbe_active->curve.fill;
        }
        if (key == GLFW_KEY_J && action == GLFW_PRESS)
        {
            if (courbe_active->previous != nullptr)
            {
                int nextNiveau = (courbe_active->curve.raccord + 1) % 4;
                courbe_active->curve.raccorder_sur(courbe_active->previous->curve, nextNiveau);
                std::cout << "Raccord avec courbe precedente : "
                          << (nextNiveau == 0 ? "Aucun" : "C" + std::to_string(nextNiveau - 1)) << std::endl;
            }
            else
            {
                std::cout << "Aucune courbe precedente sur laquelle se raccorder." << std::endl;
            }
        }

        // Translation
        if (key == GLFW_KEY_W) courbe_active->curve.transformation(Matrice::translation(0, -5));
        if (key == GLFW_KEY_S) courbe_active->curve.transformation(Matrice::translation(0, 5));
        if (key == GLFW_KEY_A) courbe_active->curve.transformation(Matrice::translation(-5, 0));
        if (key == GLFW_KEY_D) courbe_active->curve.transformation(Matrice::translation(5, 0));
        // Rotation
        if (key == GLFW_KEY_Q || key == GLFW_KEY_E)
        {
            double angle = (key == GLFW_KEY_Q) ? -0.05 : 0.05;
            Point c = courbe_active->curve.find_Center();
            courbe_active->curve.transformation(
                Matrice::translation(c.x, c.y)
                .multiplier(Matrice::rotation(angle))
                .multiplier(Matrice::translation(-c.x, -c.y))
            );
        }
        // Homothétie (Scale)
        if (key == GLFW_KEY_R || key == GLFW_KEY_F)
        {
            double s = (key == GLFW_KEY_R) ? 1.05 : 0.95;
            Point c = courbe_active->curve.find_Center();
            courbe_active->curve.transformation(
                Matrice::translation(c.x, c.y)
                .multiplier(Matrice::scale(s, s))
                .multiplier(Matrice::translation(-c.x, -c.y))
            );
        }
        // Cisaillement (Shear)
        if (key == GLFW_KEY_T || key == GLFW_KEY_G)
        {
            double sh = (key == GLFW_KEY_T) ? 0.05 : -0.05;
            Point c = courbe_active->curve.find_Center();
            courbe_active->curve.transformation(
                Matrice::translation(c.x, c.y)
                .multiplier(Matrice::shear(sh, 0.0))
                .multiplier(Matrice::translation(-c.x, -c.y))
            );
        }
        if (key == GLFW_KEY_C && action == GLFW_PRESS)
        {
            courbe_active->curve.points.clear();
            draggedPoint = -1;
        }
        if (key == GLFW_KEY_M && action == GLFW_PRESS)
        {
            courbe_active->curve.pascal = !courbe_active->curve.pascal;
            std::cout << "Methode active : " << (courbe_active->curve.pascal ? "Pascal (Directe)" : "De Casteljau") << std::endl;
        }
        if (key == GLFW_KEY_B && action == GLFW_PRESS)
        {
            courbe_active->curve.points.clear();
            for (int i = 0; i < 65; ++i)
            {
                double xpos = std::rand() % (width * 2) - width / 2;
                double ypos = std::rand() % (height * 2) - height / 2;
                courbe_active->curve.points.push_back({ xpos, ypos });
            }

            auto t1 = std::chrono::high_resolution_clock::now();
            for (int i = 0; i < (int)courbe_active->curve.k; ++i)
            {
                double t = (double)i / courbe_active->curve.k;
                courbe_active->curve.de_casteljau(t);
            }
            auto DureeCasteljau = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::high_resolution_clock::now() - t1).count();

            auto t2 = std::chrono::high_resolution_clock::now();
            for (int i = 0; i < (int)courbe_active->curve.k; ++i)
            {
                double t = (double)i / courbe_active->curve.k;
                courbe_active->curve.bezier_pascal(t);
            }
            auto DureePascal = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::high_resolution_clock::now() - t2).count();

            std::cout << "Casteljau : " << DureeCasteljau << ", Pascal : " << DureePascal << std::endl;
        }
        if (key == GLFW_KEY_P && action == GLFW_PRESS)
        {
            double xpos, ypos;
            glfwGetCursorPos(window, &xpos, &ypos);
            for (int i = 0; i < (int)courbe_active->curve.points.size(); ++i)
            {
                if (Bezier::get_distance(courbe_active->curve.points[i], { xpos, ypos }) < 10.0)
                {
                    courbe_active->curve.points.insert(courbe_active->curve.points.begin() + i, courbe_active->curve.points[i]);
                    std::cout << "Point duplique (nouveau degre : " << courbe_active->curve.points.size() - 1 << ")" << std::endl;
                    return;
                }
            }
        }
    }
}

int main()
{
    if (!glfwInit()) return -1;
    GLFWwindow* window = glfwCreateWindow(width, height, "Bezier - Rider", NULL, NULL);
    if (!window) { glfwTerminate(); return -1; }

    glfwMakeContextCurrent(window);
    glewInit();

    glfwSetMouseButtonCallback(window, mouse_button_callback);
    glfwSetCursorPosCallback(window, cursor_position_callback);
    glfwSetKeyCallback(window, key_callback);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, width, height, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);

    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);

    add_curves(Bezier());

    std::cout << "--- COMMANDES ---" << '\n';
    std::cout << "Clic Gauche       : Ajouter / Deplacer un point" << '\n';
    std::cout << "Clic Droit        : Supprimer un point" << '\n';
    std::cout << "Touche P          : Dupliquer un point (multiplicite)" << '\n';
    std::cout << "Fleches G/D       : Modifier t" << '\n';
    std::cout << "Touches +/-       : Modifier resolution (k)" << '\n';
    std::cout << "Page UP / DOWN    : Courbe suivante / precedente" << '\n';
    std::cout << "Touche N          : Nouvelle courbe" << '\n';
    std::cout << "Touche Suppr      : Supprimer la courbe actuelle" << '\n';
    std::cout << "Touche C          : Effacer les points de la courbe" << '\n';
    std::cout << "Touche M          : Basculer De Casteljau / Pascal" << '\n';
    std::cout << "Touche B          : Benchmark (> 50 points)" << '\n';
    std::cout << "Touches Z/Q/S/D   : Translation" << '\n';
    std::cout << "Touches A/E       : Rotation" << '\n';
    std::cout << "Touches R/F       : Homothetie" << '\n';
    std::cout << "Touches T/G       : Cisaillement" << '\n';
    std::cout << "Touche L          : Fermer la courbe (Ouvert / C0 / C1 / C2)" << '\n';
    std::cout << "Touche O          : Activer / Desactiver le remplissage (Scanline)" << '\n';
    std::cout << "Touche J          : Raccorder a la courbe precedente (Aucun / C0 / C1 / C2)" << '\n';
    std::cout << "Touche 8          : Generer 8 cubiques raccordees C2 (test controle local)" << std::endl;

    while (!glfwWindowShouldClose(window))
    {
        render();
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}