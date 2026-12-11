#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <vector>
#include <string>
#include <iostream>
#include <chrono>
#include <cstdlib>
#include <cmath>
#include <algorithm>
#include <string>
#include "app/Scene.h"
#include "curves/Bezier.h"
#include "curves/BSpline.h"
#include "curves/Conics.h"

// =====================================================================
// VARIABLES GLOBALES
// =====================================================================

Scene scene;                   // Toutes les courbes (Bezier, BSpline) + la courbe selectionnee
double t_visuel = 0.5;         // Le 't' du squelette de De Casteljau
int draggedPoint = -1;         // Index du point en train d'etre deplace (-1 = aucun)
int selectedPoint = -1;        // Index du dernier point clique (-1 = aucun) : la molette change son poids
int bsplineSteps = 100;        // Nombre de segments pour dessiner une BSpline

int width = 800, height = 600;

// =====================================================================
// COURBE SELECTIONNEE
// =====================================================================

// Courbe selectionnee, ou nullptr si la scene est vide
NURBS* active()
{
    return scene.selected();
}

// Courbe selectionnee si c'est une Bezier, sinon nullptr.
// dynamic_cast renvoie nullptr quand l'objet n'est pas une Bezier.
Bezier* activeBezier()
{
    return dynamic_cast<Bezier*>(scene.selected());
}

// A appeler quand le NOMBRE de points d'une courbe change :
// met a jour le vecteur nodal (et le degre pour une Bezier).
void pointsChanged(NURBS& curve)
{
    curve.resetKnots();
}

void deselectionnerPoints()
{
    draggedPoint = -1;
    selectedPoint = -1;
}

// Si la courbe selectionnee n'a aucun point, on la supprime.
// Ainsi N et J remplacent une courbe vide au lieu d'empiler des courbes invisibles.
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

// Numero (1, 2, 3...) de la courbe selectionnee dans la liste, 0 si aucune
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

// Affiche la courbe selectionnee dans la console et dans le titre de la fenetre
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

// Index du point de controle sous la souris (a moins de 10 pixels), -1 si aucun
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

// Relie les points 2 a 2 par des segments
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

// Squelette de De Casteljau pour le parametre t.
// Meme calcul que Bezier::de_casteljau : en coordonnees homogenes
// (w*x, w*y, w), et on affiche (x/w, y/w). Le point rouge reste donc
// sur la courbe meme quand les poids ne valent pas 1.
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
        std::vector<Vec2> suivant;      // points calcules (coordonnees homogenes)
        std::vector<Vec2> aAfficher;    // les memes points en coordonnees normales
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

    // Le dernier point restant est C(t)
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

        b.pts = {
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

        if (courant->curve.pts.empty()) continue;
// Dessine une courbe : polygone de controle, courbe, points de controle
void dessinerCourbe(const NURBS& curve, bool estSelectionnee)
{
    if (curve.pts.empty()) return;

    const Bezier* bezier = dynamic_cast<const Bezier*>(&curve);

    // 1. Polygone de controle : cyan si la courbe est selectionnee, gris sinon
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
        // Bezier : De Casteljau ou Pascal (Bezier::evaluate choisit)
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
        // BSpline : Cox-de Boor (NURBS::sample)
        if (curve.isValid())
        {
            if (estSelectionnee)
            {
                glColor3f(0.0f, 1.0f, 0.0f);   // vert : courbe selectionnee
            }
            else
            {
                glColor3f(0.9f, 0.4f, 0.9f);   // violet : BSpline
            }
            glLineWidth(2.0f);
            dessinerLigne(curve.sample(bsplineSteps));
            glLineWidth(1.0f);
        }
    }

    // 3. Squelette de De Casteljau (Bezier selectionnee uniquement)
    if (estSelectionnee && bezier != nullptr)
    {
        dessinerSqueletteCasteljau(bezier->pts, t_visuel);
    }

    // 4. Points de controle : cyan et plus gros si la courbe est selectionnee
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

    // 5. Point selectionne (celui dont la molette change le poids) en magenta
    if (estSelectionnee && selectedPoint >= 0 && selectedPoint < (int)curve.pts.size())
    {
        std::vector<Vec2> pointSelectionne;
        pointSelectionne.push_back(curve.pts[selectedPoint]);
        glColor3f(1.0f, 0.0f, 1.0f);
        dessinerPoints(pointSelectionne, 14.0f);
    }
}

void render()
{
    glClear(GL_COLOR_BUFFER_BIT);

    for (const std::unique_ptr<NURBS>& owned : scene.curves())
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

    // Clic gauche : selectionner/deplacer un point existant, sinon en ajouter un
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
    {
        int i = trouverPoint(*curve, xpos, ypos);
        if (i != -1)
        {
            draggedPoint = i;
            selectedPoint = i;
            return;
        }

        curve->pts.push_back(Vec2(xpos, ypos));
        selectedPoint = (int)curve->pts.size() - 1;
        pointsChanged(*curve);
    }

    // On relache le clic gauche : on arrete de deplacer le point
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_RELEASE)
    {
        draggedPoint = -1;
    }

    // Clic droit : supprimer le point sous la souris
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
    if (draggedPoint < 0 || draggedPoint >= (int)curve->pts.size()) return;

    // On ne change que x et y : le poids w du point est conserve
    curve->pts[draggedPoint].x = xpos;
    curve->pts[draggedPoint].y = ypos;
}

// Q5 : la molette change le poids w du point selectionne
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset)
{
    NURBS* curve = active();
    if (curve == nullptr) return;
    if (selectedPoint < 0 || selectedPoint >= (int)curve->pts.size()) return;

    Vec2& point = curve->pts[selectedPoint];

    if (yoffset > 0)
    {
        point.w = point.w * 1.1;   // poids plus grand : la courbe s'approche du point
    }
    if (action == GLFW_PRESS && key == GLFW_KEY_8)
    {
        generer8CubiquesC2();
        return;
    }
    if (!courbe_active) return;
    if (action == GLFW_PRESS)
    else
    {
        point.w = point.w / 1.1;   // poids plus petit : la courbe s'eloigne du point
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

    std::cout << "Poids du point " << selectedPoint << " : " << point.w;

    // Bezier de 3 points : le poids du point du milieu donne le type de conique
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

// Applique la matrice m autour du centre de gravite des points de controle :
// on ramene le centre a l'origine, on applique m, puis on remet le centre en place.
void transformerAutourDuCentre(Bezier& b, const Matrice& m)
{
    Vec2 c = b.find_Center();
    Matrice versOrigine = Matrice::translation(-c.x, -c.y);
    Matrice retour = Matrice::translation(c.x, c.y);

    b.transformation(retour.multiplier(m).multiplier(versOrigine));
}

// Q7 : parabole (F3) ou hyperbole (F4) = Bezier de degre 2 avec un poids w au milieu
void creerArcDeConique(GLFWwindow* window, double w)
{
    Bezier& arc = nouvelleBezier();
    makeConicArc(arc, Vec2(200, 500), Vec2(400, 100), Vec2(600, 500), w);

    selectedPoint = 1; // le point du milieu : la molette change son poids
    printSelection(window);
    std::cout << "Poids du point du milieu : " << w << " -> " << conicName(w) << std::endl;
}

// Touches qui gerent la liste de courbes (Scene) et les coniques.
// Renvoie true si la touche a ete traitee.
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
        creerArcDeConique(window, 1.0);   // parabole
        return true;
    }
    else if (key == GLFW_KEY_F4)
    {
        creerArcDeConique(window, 3.0);   // hyperbole
        return true;
    }
    else
    {
        return false;   // touche non geree ici
    }

    printSelection(window);
    return true;
}

// Q2 (Partie 1) : comparaison des temps de calcul De Casteljau / Pascal sur 65 points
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

// Q8 (Partie 1) : duplique le point sous la souris (multiplicite d'un point)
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

// Touches propres aux Bezier (appelees seulement si la courbe selectionnee est une Bezier)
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

    // Fermeture et remplissage
    if (key == GLFW_KEY_L) b.close((b.c + 1) % 4);
    if (key == GLFW_KEY_O) b.fill = !b.fill;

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

    // Les touches suivantes ne doivent agir qu'une fois par appui (pas en repetition)
    if (action != GLFW_PRESS) return;

    if (key == GLFW_KEY_M)
    {
        b.pascal = !b.pascal;
        if (b.pascal)
        {
            std::cout << "Methode active : Pascal (Directe)" << std::endl;
        }
        else
        {
            std::cout << "Methode active : De Casteljau" << std::endl;
        }
    }
    if (key == GLFW_KEY_B) benchmark(b);
    if (key == GLFW_KEY_P) dupliquerPoint(window, b);
}

void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
    // 1. Liste de courbes et coniques (un appui = une action)
    if (action == GLFW_PRESS)
    {
        bool traitee = gererListeDeCourbes(window, key);
        if (traitee) return;
    }

    if (action != GLFW_PRESS && action != GLFW_REPEAT) return;

    NURBS* curve = active();
    if (curve == nullptr) return;

    // 2. Touches communes a toutes les courbes
    if (key == GLFW_KEY_C)
    {
        curve->pts.clear();
        pointsChanged(*curve);
        deselectionnerPoints();
        return;
    }

    // 3. Touches propres aux Bezier
    Bezier* bezier = activeBezier();
    if (bezier != nullptr)
    {
        gererBezier(window, *bezier, key, action);
    }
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

    add_curves(Bezier());
    // Transparence du remplissage (glColor4f avec alpha 0.3)
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    scene.addBezier();

    std::cout << "--- COMMANDES ---" << '\n';
    std::cout << "Clic Gauche       : Ajouter / Deplacer / Selectionner un point" << '\n';
    std::cout << "Clic Droit        : Supprimer un point" << '\n';
    std::cout << "Molette           : Poids w du point selectionne (magenta)" << '\n';
    std::cout << "Touche N          : Nouvelle courbe de Bezier" << '\n';
    std::cout << "Touche J          : Nouvelle courbe BSpline (4 points minimum)" << '\n';
    std::cout << "Page UP / DOWN    : Courbe suivante / precedente" << '\n';
    std::cout << "Touche Suppr      : Supprimer la courbe actuelle" << '\n';
    std::cout << "Touche C          : Effacer les points de la courbe" << '\n';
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
    std::cout << "Touche J          : Raccorder a la courbe precedente (Aucun / C0 / C1 / C2)" << '\n';
    std::cout << "Touche 8          : Generer 8 cubiques raccordees C2 (test controle local)" << std::endl;
    std::cout << "Touche O          : Activer / Desactiver le remplissage (Scanline)" << std::endl;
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
