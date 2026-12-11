#include "TestUtils.h"
#include "app/Scene.h"
#include "curves/Bezier.h"
#include "curves/BSpline.h"

int main() {
    Scene scene;
    CHECK(scene.empty());
    CHECK(scene.selected() == nullptr);
    CHECK(!scene.removeSelected());

    Bezier& a = scene.addBezier();
    BSpline& b = scene.addBSpline();
    Bezier& c = scene.addBezier();

    CHECK(scene.size() == 3);
    CHECK(scene.selected() == &c);          // la derniere courbe ajoutee est selectionnee

    scene.selectNext();
    CHECK(scene.selected() == &a);          // apres la derniere on revient a la premiere
    scene.selectPrevious();
    CHECK(scene.selected() == &c);          // avant la premiere on va a la derniere
    scene.selectPrevious();
    CHECK(scene.selected() == &b);

    CHECK(scene.removeSelected());          // supprime b, selectionne la suivante
    CHECK(scene.size() == 2);
    CHECK(scene.selected() == &c);

    CHECK(scene.select(&a));
    CHECK(scene.selected() == &a);

    CHECK(scene.removeSelected());
    CHECK(scene.selected() == &c);
    CHECK(scene.removeSelected());
    CHECK(scene.empty());
    CHECK(scene.selected() == nullptr);

    return g_failures != 0;
}
