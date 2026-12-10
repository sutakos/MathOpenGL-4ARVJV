#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <vector>
#include <iostream>
#include <chrono>
#include <cstdlib>
#include "curves/Bezier.h"

// --- VARIABLES GLOBALES ---
double t_visuel = 0.5;         // Le 't' pour l'animation du squelette
int draggedPoint = -1;         // Index du point déplacé
Noeud* tete = nullptr;
Noeud* courbeActive = tete;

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

void render()
{
    glClear(GL_COLOR_BUFFER_BIT);
    for (Noeud* courant = tete; courant != nullptr; courant = courant->next)
    {
        if (courant->curve.points.empty()) continue;

        // 1. Polygone de contrôle
        glColor3f(0.4f, 0.4f, 0.4f);
        glBegin(GL_LINE_STRIP);
        for (const auto& p : courant->curve.points) glVertex2d(p.x, p.y);
        glEnd();

        // 2. Courbe de Bézier (De Casteljau ou Pascal selon le mode actif)
        if (courant->curve.points.size() >= 2)
        {
            if (courant == courbeActive)
                glColor3f(0.0f, 1.0f, 0.0f); // Vert pour courbeActive
            else if (courant->curve.Pascal)
                glColor3f(1.0f, 0.5f, 0.2f); // Orange pour Pascal
            else
                glColor3f(0.2f, 0.5f, 1.0f); // Bleu pour De Casteljau

            glLineWidth(2.0f);
            glBegin(GL_LINE_STRIP);
            for (int i = 0; i <= courant->curve.k; ++i)
            {
                double t = (double)i / courant->curve.k;
                Point q = courant->curve.Pascal ? courant->curve.bezierPascal(t) : courant->curve.deCasteljau(t);
                glVertex2d(q.x, q.y);
            }
            glEnd();
            glLineWidth(1.0f);
        }

        // 3. Squelette visuel
        if (courant == courbeActive)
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
    if (!courbeActive) return;
    if (button == GLFW_MOUSE_BUTTON_LEFT)
    {
        double xpos, ypos;
        glfwGetCursorPos(window, &xpos, &ypos);
        if (action == GLFW_PRESS)
        {
            for (int i = 0; i < (int)courbeActive->curve.points.size(); ++i)
            {
                if (Bezier::getDistance(courbeActive->curve.points[i], { xpos, ypos }) < 10.0)
                {
                    draggedPoint = i;
                    return;
                }
            }
            courbeActive->curve.points.push_back({ xpos, ypos });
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
        for (int i = 0; i < (int)courbeActive->curve.points.size(); ++i)
        {
            if (Bezier::getDistance(courbeActive->curve.points[i], { xpos, ypos }) < 10.0)
            {
                courbeActive->curve.points.erase(courbeActive->curve.points.begin() + i);
                draggedPoint = -1;
                return;
            }
        }
    }
}

void cursor_position_callback(GLFWwindow* window, double xpos, double ypos)
{
    if (draggedPoint != -1 && courbeActive != nullptr)
        courbeActive->curve.points[draggedPoint] = { xpos, ypos };
}

void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
    if (action == GLFW_PRESS && key == GLFW_KEY_N)
    {
        AddCurves(Bezier());
        draggedPoint = -1;
    }
    if (!courbeActive) return;
    if (action == GLFW_PRESS)
    {
        if (key == GLFW_KEY_PAGE_UP) NextCurve();
        if (key == GLFW_KEY_PAGE_DOWN) PrevCurve();
        if (key == GLFW_KEY_DELETE || key == GLFW_KEY_BACKSPACE) DelCurves();
        draggedPoint = -1;
    }
    if (action == GLFW_PRESS || action == GLFW_REPEAT)
    {
        if (key == GLFW_KEY_RIGHT && t_visuel < 1.0) t_visuel += 0.01;
        if (key == GLFW_KEY_LEFT && t_visuel > 0.0)  t_visuel -= 0.01;
        if (key == GLFW_KEY_UP || key == GLFW_KEY_KP_ADD) courbeActive->curve.k += 5;
        if ((key == GLFW_KEY_DOWN || GLFW_KEY_KP_SUBTRACT) && courbeActive->curve.k > 5) courbeActive->curve.k -= 5;
        // Translation
        if (key == GLFW_KEY_W) courbeActive->curve.Transformation(Matrice::translation(0, -5));
        if (key == GLFW_KEY_S) courbeActive->curve.Transformation(Matrice::translation(0, 5));
        if (key == GLFW_KEY_A) courbeActive->curve.Transformation(Matrice::translation(-5, 0));
        if (key == GLFW_KEY_D) courbeActive->curve.Transformation(Matrice::translation(5, 0));
        // Rotation
        if (key == GLFW_KEY_Q || key == GLFW_KEY_E)
        {
            double angle = (key == GLFW_KEY_Q) ? -0.05 : 0.05;
            Point c = courbeActive->curve.findCenter();
            courbeActive->curve.Transformation(
                Matrice::translation(c.x, c.y)
                .multiplier(Matrice::rotation(angle))
                .multiplier(Matrice::translation(-c.x, -c.y))
                );
        }
        // Homothétie (Scale)
        if (key == GLFW_KEY_R || key == GLFW_KEY_F)
        {
            double s = (key == GLFW_KEY_R) ? 1.05 : 0.95;
            Point c = courbeActive->curve.findCenter();
            courbeActive->curve.Transformation(
                Matrice::translation(c.x, c.y)
                .multiplier(Matrice::scale(s, s))
                .multiplier(Matrice::translation(-c.x, -c.y))
                );
        }
        // Cisaillement (Shear)
        if (key == GLFW_KEY_T || key == GLFW_KEY_G)
        {
            double sh = (key == GLFW_KEY_T) ? 0.05 : -0.05;
            Point c = courbeActive->curve.findCenter();
            courbeActive->curve.Transformation(
                Matrice::translation(c.x, c.y)
                .multiplier(Matrice::shear(sh, 0.0))
                .multiplier(Matrice::translation(-c.x, -c.y))
                );
        }
        if (key == GLFW_KEY_C)
        {
            courbeActive->curve.points.clear();
            draggedPoint = -1;
        }
        if (key == GLFW_KEY_M && action == GLFW_PRESS)
        {
            courbeActive->curve.Pascal = !courbeActive->curve.Pascal;
            std::cout << "Methode active : " << (courbeActive->curve.Pascal ? "Pascal (Directe)" : "De Casteljau") << std::endl;
        }
        if (key == GLFW_KEY_B && action == GLFW_PRESS)
        {
            courbeActive->curve.points.clear();
            for (int i = 0; i < 65; ++i)
            {
                double xpos, ypos;
                xpos = std::rand() % (width * 2) - width / 2;
                ypos = std::rand() % (height * 2) - height / 2;
                
                courbeActive->curve.points.push_back({ xpos, ypos });
            }
            
            auto t1 = std::chrono::high_resolution_clock::now();
            for (int i = 0; i < (int)courbeActive->curve.k; ++i)
            {
                double t = (double)i / courbeActive->curve.k;
                courbeActive->curve.deCasteljau(t);
            }
            auto DureeCasteljau = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::high_resolution_clock::now() - t1).count();
            
            auto t2 = std::chrono::high_resolution_clock::now();
            for (int i = 0; i < (int)courbeActive->curve.k; ++i)
            {
                double t = (double)i / courbeActive->curve.k;
                courbeActive->curve.bezierPascal(t);
            }
            auto DureePascal = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::high_resolution_clock::now() - t2).count();
            
            std::cout << "Casteljau : " << DureeCasteljau << ", Pascal : " << DureePascal << std::endl;
        }
        if (key == GLFW_KEY_P && action == GLFW_PRESS)
        {
            double xpos, ypos;
            glfwGetCursorPos(window, &xpos, &ypos);
            for (int i = 0; i < (int)courbeActive->curve.points.size(); ++i)
            {
                if (Bezier::getDistance(courbeActive->curve.points[i], { xpos, ypos }) < 10.0)
                {
                    courbeActive->curve.points.insert(courbeActive->curve.points.begin() + i, courbeActive->curve.points[i]);
                    std::cout << "Point duplique (nouveau degre : " << courbeActive->curve.points.size() - 1 << ")" << std::endl;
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
    
    AddCurves(Bezier());

    std::cout << "--- COMMANDES ---" << std::endl;
    std::cout << "Clic Gauche       : Ajouter/Deplacer un point" << std::endl;
    std::cout << "Fleches G/D       : Modifier t" << std::endl;
    std::cout << "Touches +/-       : Modifier resolution (k)" << std::endl;
    std::cout << "Page UP           : Courbe suivante" << std::endl;
    std::cout << "Page DOWN         : Courbe précédante" << std::endl;
    std::cout << "Touche Z/Q/S/D    : Translation" << std::endl;
    std::cout << "Touche M          : Basculer De Casteljau / Pascal" << std::endl;
    std::cout << "Touche B          : Benchmark (> 50 points)" << std::endl;
    std::cout << "Touche C          : Effacer " << std::endl;
    std::cout << "Touche N          : Nouvelle courbe" << std::endl;
    std::cout << "Touche supp       : Supprimer la courbe actuelle" << std::endl;
    std::cout << "Touche A/E        : Rotation" << std::endl;
    std::cout << "Touche R/F        : Homotéthie" << std::endl;
    std::cout << "Touche T/G        : Cisaillement" << std::endl;
    std::cout << "Touche P          : Dupliquer un point" << std::endl;

    while (!glfwWindowShouldClose(window))
    {
        render();
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}