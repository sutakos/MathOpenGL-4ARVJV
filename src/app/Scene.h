#pragma once

#include <cstddef>
#include <list>
#include <memory>

#include "curves/NURBS.h"

class BSpline;
class Bezier;

class Scene {
public:
    using CurveList = std::list<std::unique_ptr<NURBS>>;

    NURBS& addCurve(std::unique_ptr<NURBS> curve);
    BSpline& addBSpline();
    Bezier& addBezier();

    bool select(NURBS* curve);
    void selectNext();
    void selectPrevious();
    bool removeSelected();

    NURBS* selected() { return selectedCurve; }

    const CurveList& curves() const { return curveList; }
    std::size_t size() const { return curveList.size(); }
    bool empty() const { return curveList.empty(); }

private:
    CurveList curveList;
    NURBS* selectedCurve = nullptr;
};
