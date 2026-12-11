#include "app/Scene.h"

#include <stdexcept>
#include <utility>

#include "curves/BSpline.h"
#include "curves/Bezier.h"

NURBS& Scene::addCurve(std::unique_ptr<NURBS> curve) {
    if (!curve) {
        throw std::invalid_argument("Scene::addCurve: curve cannot be null");
    }

    NURBS* raw = curve.get();
    curveList.push_back(std::move(curve));
    selectedCurve = raw;
    return *raw;
}

BSpline& Scene::addBSpline() {
    std::unique_ptr<BSpline> curve = std::make_unique<BSpline>();
    BSpline* raw = curve.get();
    addCurve(std::move(curve));
    return *raw;
}

Bezier& Scene::addBezier() {
    std::unique_ptr<Bezier> curve = std::make_unique<Bezier>();
    Bezier* raw = curve.get();
    addCurve(std::move(curve));
    return *raw;
}

bool Scene::select(NURBS* curve) {
    if (!curve) {
        selectedCurve = nullptr;
        return true;
    }

    for (const std::unique_ptr<NURBS>& owned : curveList) {
        if (owned.get() == curve) {
            selectedCurve = curve;
            return true;
        }
    }

    return false;
}

void Scene::selectNext() {
    if (curveList.empty()) {
        selectedCurve = nullptr;
        return;
    }

    bool selectedFound = false;
    for (const std::unique_ptr<NURBS>& owned : curveList) {
        if (selectedFound) {
            selectedCurve = owned.get();
            return;
        }
        if (owned.get() == selectedCurve) selectedFound = true;
    }

    selectedCurve = curveList.front().get();
}

void Scene::selectPrevious() {
    if (curveList.empty()) {
        selectedCurve = nullptr;
        return;
    }

    NURBS* previous = nullptr;
    NURBS* last = curveList.back().get();

    for (const std::unique_ptr<NURBS>& owned : curveList) {
        NURBS* current = owned.get();
        if (current == selectedCurve) {
            selectedCurve = previous ? previous : last;
            return;
        }
        previous = current;
    }

    selectedCurve = last;
}

bool Scene::removeSelected() {
    if (!selectedCurve || curveList.empty()) return false;

    NURBS* curveToRemove = selectedCurve;

    for (CurveList::iterator it = curveList.begin(); it != curveList.end(); ++it) {
        if (it->get() == curveToRemove) {
            if (curveList.size() == 1) selectedCurve = nullptr;
            else selectNext();

            curveList.erase(it);
            return true;
        }
    }

    selectedCurve = nullptr;
    return false;
}
