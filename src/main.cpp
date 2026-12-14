#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <vector>
#include <string>
#include <iostream>
#include <chrono>
#include <cstdlib>
#include <cmath>
#include <algorithm>
#include <sstream>
#include "app/Scene.h"
#include "curves/Bezier.h"
#include "curves/BSpline.h"
#include "curves/Conics.h"

// =====================================================================
// VARIABLES GLOBALES
// =====================================================================

Scene scene;                   // Toutes les courbes (Bezier, BSpline) + la courbe selectionnee
double t_visuel = 0.5;         // Le 't' du squelette de De Casteljau
int selectedPoint = -1;        // Index du dernier point clique (-1 = aucun) : la molette change son poids
std::vector<int> selectedPoints; // Points selectionnes (Maj+clic pour selection multiple)
std::vector<Vec2> dragStartPoints;
double dragStartX = 0.0, dragStartY = 0.0;
bool draggingPoints = false;
int bsplineSteps = 100;        // Nombre de segments pour dessiner une BSpline

int width = 1920, height = 1080;

// =====================================================================
// COURBE SELECTIONNEE
// =====================================================================

NURBS* active()
{
    return scene.selected();
}

Bezier* activeBezier()
{
    return dynamic_cast<Bezier*>(scene.selected());
}

void pointsChanged(NURBS& curve)
{
    curve.resetKnots();
}

void deselectionnerPoints()
{
    selectedPoint = -1;
    selectedPoints.clear();
    dragStartPoints.clear();
    draggingPoints = false;
}

void retirerCourbeVide()
{
    NURBS* curve = active();
    if (curve != nullptr && curve->pts.empty())
    {
        scene.removeSelected();
    }
}

Bezier& nouvelleBezier()
{
    retirerCourbeVide();
    deselectionnerPoints();
    return scene.addBezier();
}

BSpline& nouvelleBSpline()
{
    retirerCourbeVide();
    deselectionnerPoints();
    return scene.addBSpline();
}

int numeroCourbeSelectionnee()
{
    int numero = 1;
    for (const std::unique_ptr<NURBS>& owned : scene.curves())
    {
        if (owned.get() == scene.selected())
        {
            return numero;
        }
        numero++;
    }
    return 0;
}

void printSelection(GLFWwindow* window)
{
    std::string texte;
    int numero = numeroCourbeSelectionnee();

    if (numero == 0)
    {
        texte = "Aucune courbe (N = Bezier, J = BSpline)";
    }
    else
    {
        texte = "Courbe " + std::to_string(numero) + "/" + std::to_string(scene.size());
        if (activeBezier() != nullptr)
        {
            texte += " (Bezier)";
        }
        else
        {
            texte += " (BSpline)";
        }
    }

    std::cout << texte << std::endl;
    glfwSetWindowTitle(window, texte.c_str());
}

int trouverPoint(const NURBS& curve, double x, double y)
{
    for (int i = 0; i < (int)curve.pts.size(); ++i)
    {
        if (Bezier::get_distance(curve.pts[i], Vec2(x, y)) < 10.0)
        {
            return i;
        }
    }
    return -1;
}

// =====================================================================
// AFFICHAGE
// =====================================================================

void dessinerLigne(const std::vector<Vec2>& points)
{
    glBegin(GL_LINE_STRIP);
    for (const Vec2& p : points)
    {
        glVertex2d(p.x, p.y);
    }
    glEnd();
}

void dessinerPoints(const std::vector<Vec2>& points, float taille)
{
    glPointSize(taille);
    glBegin(GL_POINTS);
    for (const Vec2& p : points)
    {
        glVertex2d(p.x, p.y);
    }
    glEnd();
}

void dessinerSqueletteCasteljau(const std::vector<Vec2>& points, double t)
{
    if (points.size() < 2) return;

    std::vector<Vec2> niveau;
    for (const Vec2& p : points)
    {
        niveau.push_back(Vec2(p.w * p.x, p.w * p.y, p.w));
    }

    while (niveau.size() > 1)
    {
        std::vector<Vec2> suivant;
        std::vector<Vec2> aAfficher;
        for (size_t i = 0; i < niveau.size() - 1; ++i)
        {
            Vec2 q(
                (1.0 - t) * niveau[i].x + t * niveau[i + 1].x,
                (1.0 - t) * niveau[i].y + t * niveau[i + 1].y,
                (1.0 - t) * niveau[i].w + t * niveau[i + 1].w
            );
            suivant.push_back(q);
            aAfficher.push_back(Vec2(q.x / q.w, q.y / q.w));
        }

        glColor3f(0.2f, 0.8f, 0.2f);
        dessinerLigne(aAfficher);
        glColor3f(1.0f, 1.0f, 0.0f);
        dessinerPoints(aAfficher, 6.0f);

        niveau = suivant;
    }

    std::vector<Vec2> pointCourbe;
    pointCourbe.push_back(Vec2(niveau[0].x / niveau[0].w, niveau[0].y / niveau[0].w));
    glColor3f(1.0f, 0.0f, 0.0f);
    dessinerPoints(pointCourbe, 10.0f);
}

void remplirScanline(const std::vector<Vec2>& poly)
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
            Vec2 a = poly[i];
            Vec2 b = poly[(i + 1) % poly.size()];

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

void generer8CubiquesC2(GLFWwindow* window)
{
    while (scene.size() > 0)
    {
        scene.removeSelected();
    }

    double margeX = 60.0;
    double largeurTotale = width - 2.0 * margeX;
    double pasX = largeurTotale / 8.0;

    for (int idx = 0; idx < 8; ++idx)
    {
        Bezier& b = scene.addBezier();
        double x0 = margeX + idx * pasX;
        double x3 = x0 + pasX;
        double signe = (idx % 2 == 0) ? -1.0 : 1.0;

        b.pts = {
            Vec2(x0, height * 0.5),
            Vec2(x0 + pasX / 3.0, height * 0.5 + signe * 120.0),
            Vec2(x0 + 2.0 * pasX / 3.0, height * 0.5 + signe * 120.0),
            Vec2(x3, height * 0.5)
        };
        pointsChanged(b);

        if (idx > 0)
        {
            b.raccord = 3; // Raccord C2 sur la courbe precedente
        }
    }

    // Revenir sur la premiere cubique pour manipuler le debut de la chaine
    if (!scene.curves().empty())
    {
        while (scene.selected() != scene.curves().front().get())
        {
            scene.selectNext();
        }
    }

    deselectionnerPoints();
    printSelection(window);
    std::cout << "8 courbes cubiques raccordees C2 generees (courbe 1 active)." << std::endl;
}

void genererComparaisonBSplines(GLFWwindow* window)
{
    retirerCourbeVide();
    const std::vector<Vec2> controls = {
        Vec2(90, 430), Vec2(190, 130), Vec2(300, 500),
        Vec2(430, 120), Vec2(560, 470), Vec2(710, 210)
    };

    BSpline& uniform = scene.addBSpline();
    uniform.degree = 3;
    uniform.clamped = true;
    uniform.pts = controls;
    uniform.resetKnots();

    BSpline& nonUniform = scene.addBSpline();
    nonUniform.degree = 3;
    nonUniform.clamped = true;
    nonUniform.pts = controls;
    nonUniform.resetKnots();
    nonUniform.setKnots({0, 0, 0, 0, 0.2, 0.8, 1, 1, 1, 1});

    deselectionnerPoints();
    printSelection(window);
    std::cout << "Comparaison creee : deux cubiques avec les memes points; uniforme puis non-uniforme." << std::endl;
}

void dessinerCourbe(const NURBS& curve, bool estSelectionnee)
{
    if (curve.pts.empty()) return;

    const Bezier* bezier = dynamic_cast<const Bezier*>(&curve);

    // 1. Polygone de controle
    if (estSelectionnee)
    {
        glColor3f(0.0f, 0.9f, 0.9f);
    }
    else
    {
        glColor3f(0.4f, 0.4f, 0.4f);
    }
    dessinerLigne(curve.pts);

    // 2. La courbe elle-meme
    if (bezier != nullptr)
    {
        if (bezier->pts.size() >= 2)
        {
            if (estSelectionnee)
            {
                glColor3f(0.0f, 1.0f, 0.0f);   // vert : courbe selectionnee
            }
            else if (bezier->pascal)
            {
                glColor3f(1.0f, 0.5f, 0.2f);   // orange : Pascal
            }
            else
            {
                glColor3f(0.2f, 0.5f, 1.0f);   // bleu : De Casteljau
            }

            std::vector<Vec2> poly = bezier->discretize();
            glLineWidth(2.0f);
            dessinerLigne(poly);
            glLineWidth(1.0f);

            if (bezier->closed && bezier->fill)
            {
                remplirScanline(poly);
            }
        }
    }
    else
    {
        if (curve.isValid())
        {
            if (estSelectionnee)
            {
                glColor3f(0.0f, 1.0f, 0.0f);
            }
            else
            {
                glColor3f(0.9f, 0.4f, 0.9f);
            }
            glLineWidth(2.0f);
            const BSpline* spline = dynamic_cast<const BSpline*>(&curve);
            if (spline != nullptr)
                dessinerLigne(spline->sampleCached(bsplineSteps));
            else
                dessinerLigne(curve.sample(bsplineSteps));
            glLineWidth(1.0f);
        }
    }

    // 3. Squelette de De Casteljau (Bezier selectionnee uniquement)
    if (estSelectionnee && bezier != nullptr)
    {
        dessinerSqueletteCasteljau(bezier->pts, t_visuel);
    }

    // 4. Points de controle
    if (estSelectionnee)
    {
        glColor3f(0.0f, 0.9f, 0.9f);
        dessinerPoints(curve.pts, 10.0f);
    }
    else
    {
        glColor3f(1.0f, 1.0f, 1.0f);
        dessinerPoints(curve.pts, 6.0f);
    }

    // Points selectionnes en magenta (la molette agit sur le dernier clique)
    if (estSelectionnee)
    {
        std::vector<Vec2> pointsSelectionnes;
        for (int index : selectedPoints)
            if (index >= 0 && index < static_cast<int>(curve.pts.size()))
                pointsSelectionnes.push_back(curve.pts[static_cast<size_t>(index)]);
        glColor3f(1.0f, 0.0f, 1.0f);
        dessinerPoints(pointsSelectionnes, 14.0f);
    }
}

void render()
{
    glClear(GL_COLOR_BUFFER_BIT);

    const auto& curves = scene.curves();

    // Maintien dynamique des raccords C0 / C1 / C2 entre courbes de Bezier consecutives
    const Bezier* prevBezier = nullptr;
    for (const std::unique_ptr<NURBS>& owned : curves)
    {
        Bezier* currBezier = dynamic_cast<Bezier*>(owned.get());
        if (currBezier != nullptr && prevBezier != nullptr && currBezier->raccord > 0)
        {
            currBezier->raccorder_sur(*prevBezier, currBezier->raccord);
        }
        prevBezier = currBezier;
    }

    for (const std::unique_ptr<NURBS>& owned : curves)
    {
        bool estSelectionnee = (owned.get() == scene.selected());
        dessinerCourbe(*owned, estSelectionnee);
    }
}

// =====================================================================
// SOURIS
// =====================================================================

void mouse_button_callback(GLFWwindow* window, int button, int action, int mods)
{
    NURBS* curve = active();
    if (curve == nullptr) return;

    double xpos, ypos;
    glfwGetCursorPos(window, &xpos, &ypos);

    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
    {
        int i = trouverPoint(*curve, xpos, ypos);
        if (i != -1)
        {
            selectedPoint = i;
            const bool addOrToggle = (mods & GLFW_MOD_SHIFT) != 0;
            auto selected = std::find(selectedPoints.begin(), selectedPoints.end(), i);
            if (addOrToggle) {
                if (selected == selectedPoints.end()) selectedPoints.push_back(i);
                else if (selectedPoints.size() > 1) selectedPoints.erase(selected);
            } else if (selected == selectedPoints.end()) {
                selectedPoints.assign(1, i);
            }
            if (selectedPoints.empty()) selectedPoints.push_back(i);

            draggingPoints = true;
            dragStartX = xpos;
            dragStartY = ypos;
            dragStartPoints.clear();
            for (int index : selectedPoints)
                dragStartPoints.push_back(curve->pts[static_cast<size_t>(index)]);
            return;
        }

        selectedPoints.clear();
        curve->pts.push_back(Vec2(xpos, ypos));
        selectedPoint = (int)curve->pts.size() - 1;
        selectedPoints.push_back(selectedPoint);
        pointsChanged(*curve);
    }

    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_RELEASE)
    {
        draggingPoints = false;
        dragStartPoints.clear();
    }

    if (button == GLFW_MOUSE_BUTTON_RIGHT && action == GLFW_PRESS)
    {
        int i = trouverPoint(*curve, xpos, ypos);
        if (i != -1)
        {
            curve->pts.erase(curve->pts.begin() + i);
            pointsChanged(*curve);
            deselectionnerPoints();
        }
    }
}

void cursor_position_callback(GLFWwindow* window, double xpos, double ypos)
{
    NURBS* curve = active();
    if (curve == nullptr) return;
    if (!draggingPoints || dragStartPoints.size() != selectedPoints.size()) return;
    const double dx = xpos - dragStartX, dy = ypos - dragStartY;
    BSpline* spline = dynamic_cast<BSpline*>(curve);
    for (size_t j = 0; j < selectedPoints.size(); ++j) {
        const int index = selectedPoints[j];
        if (index < 0 || index >= static_cast<int>(curve->pts.size())) continue;
        const Vec2& start = dragStartPoints[j];
        if (spline != nullptr)
            spline->moveControlPoint(static_cast<size_t>(index), start.x + dx, start.y + dy, bsplineSteps);
        else {
            curve->pts[static_cast<size_t>(index)].x = start.x + dx;
            curve->pts[static_cast<size_t>(index)].y = start.y + dy;
        }
    }
}

void scroll_callback(GLFWwindow* window, double xoffset, double yoffset)
{
    NURBS* curve = active();
    if (curve == nullptr) return;
    if (selectedPoint < 0 || selectedPoint >= (int)curve->pts.size()) return;

    Vec2& point = curve->pts[selectedPoint];

    if (yoffset > 0)
    {
        point.w = point.w * 1.1;
    }
    else
    {
        point.w = point.w / 1.1;
    }

    BSpline* spline = dynamic_cast<BSpline*>(curve);
    if (spline != nullptr) spline->invalidateSampleCache();

    std::cout << "Poids du point " << selectedPoint << " : " << point.w;

    bool estArcDeConique = (activeBezier() != nullptr && curve->pts.size() == 3 && selectedPoint == 1);
    if (estArcDeConique)
    {
        std::cout << " -> " << conicName(point.w);
    }
    std::cout << std::endl;
}

// =====================================================================
// CLAVIER
// =====================================================================

void transformerAutourDuCentre(Bezier& b, const Matrice& m)
{
    Vec2 c = b.find_Center();
    Matrice versOrigine = Matrice::translation(-c.x, -c.y);
    Matrice retour = Matrice::translation(c.x, c.y);

    b.transformation(retour.multiplier(m).multiplier(versOrigine));
}

void creerArcDeConique(GLFWwindow* window, double w)
{
    Bezier& arc = nouvelleBezier();
    makeConicArc(arc, Vec2(200, 500), Vec2(400, 100), Vec2(600, 500), w);

    selectedPoint = 1;
    printSelection(window);
    std::cout << "Poids du point du milieu : " << w << " -> " << conicName(w) << std::endl;
}

bool gererListeDeCourbes(GLFWwindow* window, int key)
{
    if (key == GLFW_KEY_N)
    {
        nouvelleBezier();
    }
    else if (key == GLFW_KEY_J)
    {
        nouvelleBSpline();
    }
    else if (key == GLFW_KEY_8)
    {
        generer8CubiquesC2(window);
        return true;
    }
    else if (key == GLFW_KEY_9)
    {
        genererComparaisonBSplines(window);
        return true;
    }
    else if (key == GLFW_KEY_PAGE_UP)
    {
        scene.selectNext();
        deselectionnerPoints();
    }
    else if (key == GLFW_KEY_PAGE_DOWN)
    {
        scene.selectPrevious();
        deselectionnerPoints();
    }
    else if (key == GLFW_KEY_DELETE || key == GLFW_KEY_BACKSPACE)
    {
        scene.removeSelected();
        deselectionnerPoints();
    }
    else if (key == GLFW_KEY_F1)
    {
        makeCircle(nouvelleBSpline(), 400, 300, 150);
    }
    else if (key == GLFW_KEY_F2)
    {
        makeEllipse(nouvelleBSpline(), 400, 300, 250, 120);
    }
    else if (key == GLFW_KEY_F3)
    {
        creerArcDeConique(window, 1.0);
        return true;
    }
    else if (key == GLFW_KEY_F4)
    {
        creerArcDeConique(window, 3.0);
        return true;
    }
    else
    {
        return false;
    }

    printSelection(window);
    return true;
}

void benchmark(Bezier& b)
{
    b.pts.clear();
    for (int i = 0; i < 65; ++i)
    {
        double x = std::rand() % (width * 2) - width / 2;
        double y = std::rand() % (height * 2) - height / 2;
        b.pts.push_back(Vec2(x, y));
    }
    pointsChanged(b);
    deselectionnerPoints();

    auto t1 = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < b.k; ++i)
    {
        double t = (double)i / b.k;
        b.de_casteljau(t);
    }
    auto DureeCasteljau = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::high_resolution_clock::now() - t1).count();

    auto t2 = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < b.k; ++i)
    {
        double t = (double)i / b.k;
        b.bezier_pascal(t);
    }
    auto DureePascal = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::high_resolution_clock::now() - t2).count();

    std::cout << "Casteljau : " << DureeCasteljau << ", Pascal : " << DureePascal << std::endl;
}

void dupliquerPoint(GLFWwindow* window, Bezier& b)
{
    double xpos, ypos;
    glfwGetCursorPos(window, &xpos, &ypos);

    int i = trouverPoint(b, xpos, ypos);
    if (i == -1) return;

    b.pts.insert(b.pts.begin() + i, b.pts[i]);
    pointsChanged(b);
    std::cout << "Point duplique (nouveau degre : " << b.degree << ")" << std::endl;
}

void gererBezier(GLFWwindow* window, Bezier& b, int key, int action)
{
    // Squelette de De Casteljau : t
    if (key == GLFW_KEY_RIGHT && t_visuel < 1.0) t_visuel += 0.01;
    if (key == GLFW_KEY_LEFT && t_visuel > 0.0)  t_visuel -= 0.01;

    // Resolution (pas)
    if (key == GLFW_KEY_UP || key == GLFW_KEY_KP_ADD || key == GLFW_KEY_EQUAL)
    {
        b.k += 5;
    }
    if (key == GLFW_KEY_DOWN || key == GLFW_KEY_KP_SUBTRACT || key == GLFW_KEY_MINUS)
    {
        if (b.k > 5) b.k -= 5;
    }

    // Translation
    if (key == GLFW_KEY_W) b.transformation(Matrice::translation(0, -5));
    if (key == GLFW_KEY_S) b.transformation(Matrice::translation(0, 5));
    if (key == GLFW_KEY_A) b.transformation(Matrice::translation(-5, 0));
    if (key == GLFW_KEY_D) b.transformation(Matrice::translation(5, 0));

    // Rotation
    if (key == GLFW_KEY_Q) transformerAutourDuCentre(b, Matrice::rotation(-0.05));
    if (key == GLFW_KEY_E) transformerAutourDuCentre(b, Matrice::rotation(0.05));

    // Homothetie (Scale)
    if (key == GLFW_KEY_R) transformerAutourDuCentre(b, Matrice::scale(1.05, 1.05));
    if (key == GLFW_KEY_F) transformerAutourDuCentre(b, Matrice::scale(0.95, 0.95));

    // Cisaillement (Shear)
    if (key == GLFW_KEY_T) transformerAutourDuCentre(b, Matrice::shear(0.05, 0.0));
    if (key == GLFW_KEY_G) transformerAutourDuCentre(b, Matrice::shear(-0.05, 0.0));

    // Actions ponctuelles (un seul declenchement par appui)
    if (action != GLFW_PRESS) return;

    if (key == GLFW_KEY_L) b.close((b.c + 1) % 4);
    if (key == GLFW_KEY_O) b.fill = !b.fill;

    if (key == GLFW_KEY_K)
    {
        const Bezier* prevBezier = nullptr;
        for (const std::unique_ptr<NURBS>& owned : scene.curves())
        {
            if (owned.get() == &b)
            {
                break;
            }
            prevBezier = dynamic_cast<const Bezier*>(owned.get());
        }

        if (prevBezier != nullptr)
        {
            int nextNiveau = (b.raccord + 1) % 4;
            b.raccorder_sur(*prevBezier, nextNiveau);
            std::cout << "Raccord avec courbe precedente : "
                      << (nextNiveau == 0 ? "Aucun" : "C" + std::to_string(nextNiveau - 1)) << std::endl;
        }
        else
        {
            std::cout << "Aucune courbe de Bezier precedente sur laquelle se raccorder." << std::endl;
        }
    }

    if (key == GLFW_KEY_M)
    {
        b.pascal = !b.pascal;
        std::cout << "Methode active : " << (b.pascal ? "Pascal (Directe)" : "De Casteljau") << std::endl;
    }
    if (key == GLFW_KEY_B) benchmark(b);
    if (key == GLFW_KEY_P) dupliquerPoint(window, b);
}

bool gererBSpline(BSpline& spline, int key)
{
    if (key == GLFW_KEY_LEFT_BRACKET || key == GLFW_KEY_RIGHT_BRACKET) {
        const int nextDegree = spline.degree + (key == GLFW_KEY_RIGHT_BRACKET ? 1 : -1);
        if (spline.setDegree(nextDegree))
            std::cout << "Degre B-Spline : " << spline.degree << std::endl;
        else
            std::cout << "Degre refuse : il faut au moins p+1 points de controle." << std::endl;
        return true;
    }

    if (key == GLFW_KEY_E) {
        spline.clamped = !spline.clamped;
        spline.resetKnots();
        std::cout << "Nœuds " << (spline.clamped ? "clampes (extremites interpolees)" : "uniformes") << std::endl;
        return true;
    }

    if (key == GLFW_KEY_U) {
        std::cout << "Entrez les noeuds separes par des espaces (" 
                  << spline.pts.size() + static_cast<size_t>(spline.degree) + 1 << " valeurs requises): " << std::flush;
        std::string line;
        if (!std::getline(std::cin >> std::ws, line)) return true;
        std::istringstream input(line);
        std::vector<double> knots;
        double value;
        while (input >> value) knots.push_back(value);
        if (spline.setKnots(knots)) {
            std::cout << "Vecteur nodal applique." << std::endl;
        } else {
            std::cout << "Vecteur invalide: taille incorrecte, valeurs non croissantes ou domaine vide." << std::endl;
        }
        return true;
    }
    if (key == GLFW_KEY_I) {
        if (selectedPoint < 0 || !spline.interpolateControlPoint(static_cast<size_t>(selectedPoint))) {
            std::cout << "Selectionnez un point interpolable (I); son parametre associe peut etre bloque par les noeuds repetes." << std::endl;
        } else {
            std::cout << "La B-Spline passe maintenant par le point choisi (I)." << std::endl;
        }
        return true;
    }
    return false;
}

void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
    if (action == GLFW_PRESS)
    {
        bool traitee = gererListeDeCourbes(window, key);
        if (traitee) return;
    }

    if (action != GLFW_PRESS && action != GLFW_REPEAT) return;

    NURBS* curve = active();
    if (curve == nullptr) return;

    if (key == GLFW_KEY_C)
    {
        curve->pts.clear();
        pointsChanged(*curve);
        deselectionnerPoints();
        return;
    }

    Bezier* bezier = activeBezier();
    if (bezier != nullptr)
    {
        gererBezier(window, *bezier, key, action);
        return;
    }

    BSpline* spline = dynamic_cast<BSpline*>(curve);
    if (spline != nullptr && action == GLFW_PRESS) gererBSpline(*spline, key);
}

// =====================================================================
// PROGRAMME PRINCIPAL
// =====================================================================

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
    glfwSetScrollCallback(window, scroll_callback);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, width, height, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);

    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);

    // Transparence du remplissage (glColor4f avec alpha 0.3)
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    scene.addBezier();

    std::cout << "--- COMMANDES ---" << '\n';
    std::cout << "Clic Gauche       : Ajouter / Deplacer / Selectionner un point" << '\n';
    std::cout << "Maj + clic gauche : Ajouter/retirer un point de la selection multiple" << '\n';
    std::cout << "Clic Droit        : Supprimer un point" << '\n';
    std::cout << "Molette           : Poids w du point selectionne (magenta)" << '\n';
    std::cout << "Touche N          : Nouvelle courbe de Bezier" << '\n';
    std::cout << "Touche J          : Nouvelle courbe BSpline (4 points minimum)" << '\n';
    std::cout << "Page UP / DOWN    : Courbe suivante / precedente" << '\n';
    std::cout << "Touche Suppr      : Supprimer la courbe actuelle" << '\n';
    std::cout << "Touche C          : Effacer les points de la courbe" << '\n';
    std::cout << "--- B-SPLINE ---" << '\n';
    std::cout << "Touches [ / ]     : Diminuer / augmenter le degre" << '\n';
    std::cout << "Touche E          : Basculer noeuds uniformes / extremites interpolees" << '\n';
    std::cout << "Touche U          : Saisir un vecteur nodal (console)" << '\n';
    std::cout << "Touche I          : Faire passer la courbe par le point selectionne" << '\n';
    std::cout << "Touche 9          : Comparer deux B-Splines cubiques uniformes / non-uniformes" << '\n';
    std::cout << "F1 / F2           : Cercle / Ellipse (NURBS)" << '\n';
    std::cout << "F3 / F4           : Parabole / Hyperbole (Bezier rationnelle de degre 2)" << '\n';
    std::cout << "--- BEZIER ---" << '\n';
    std::cout << "Touche P          : Dupliquer un point (multiplicite)" << '\n';
    std::cout << "Fleches G/D       : Modifier t" << '\n';
    std::cout << "Touches +/-       : Modifier resolution (k)" << '\n';
    std::cout << "Touche M          : Basculer De Casteljau / Pascal" << '\n';
    std::cout << "Touche B          : Benchmark (> 50 points)" << '\n';
    std::cout << "Touches Z/Q/S/D   : Translation" << '\n';
    std::cout << "Touches A/E       : Rotation" << '\n';
    std::cout << "Touches R/F       : Homothetie" << '\n';
    std::cout << "Touches T/G       : Cisaillement" << '\n';
    std::cout << "Touche L          : Fermer la courbe (Ouvert / C0 / C1 / C2)" << '\n';
    std::cout << "Touche O          : Activer / Desactiver le remplissage (Scanline)" << '\n';
    std::cout << "Touche K          : Raccorder a la Bezier precedente (Aucun / C0 / C1 / C2)" << '\n';
    std::cout << "Touche 8          : Generer 8 cubiques raccordees C2 (test controle local)" << std::endl;
    printSelection(window);

    while (!glfwWindowShouldClose(window))
    {
        render();
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}
