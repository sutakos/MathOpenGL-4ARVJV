#include <cmath>
#include <iostream>
#include <vector>

#include "curves/BSpline.h"

int main() {
    BSpline curve;
    curve.degree = 3;
    curve.clamped = false;

    for (int i = 0; i < 20; ++i) {
        const double x = 35.0 + 28.0 * i;
        const double y = 280.0 + 75.0 * std::sin(0.45 * i);
        curve.pts.emplace_back(x, y, 1.0);
    }

    curve.resetKnots();
    if (!curve.isValid()) {
        std::cerr << "ECHEC : la B-Spline de test n'est pas valide.\n";
        return 1;
    }

    const int controlIndex = 8;
    const int sampleCount = 4000;
    const double tolerance = 1e-7;
    const double supportStart = curve.knots[controlIndex];
    const double supportEnd = curve.knots[controlIndex + curve.degree + 1];

    std::vector<Vec2> samplesBefore;
    samplesBefore.reserve(sampleCount + 1);

    const double tMin = curve.tMin();
    const double tMax = curve.tMax();

    for (int i = 0; i <= sampleCount; ++i) {
        const double t = tMin + (tMax - tMin) * i / sampleCount;
        samplesBefore.push_back(curve.evaluate(t));
    }

    curve.pts[controlIndex].x += 90.0;
    curve.pts[controlIndex].y -= 55.0;

    int unaffectedSamples = 0;
    int affectedSamples = 0;

    for (int i = 0; i <= sampleCount; ++i) {
        const double t = tMin + (tMax - tMin) * i / sampleCount;
        const Vec2 after = curve.evaluate(t);
        const Vec2 before = samplesBefore[i];
        const double difference = std::hypot(after.x - before.x, after.y - before.y);
        const bool insideSupport = t >= supportStart && t <= supportEnd;

        if (insideSupport) {
            if (difference > tolerance) ++affectedSamples;
        } else {
            ++unaffectedSamples;
            if (difference > tolerance) {
                std::cerr << "ECHEC : la courbe a changé hors du support local, t="
                          << t << ", différence=" << difference << '\n';
                return 1;
            }
        }
    }

    if (unaffectedSamples == 0) {
        std::cerr << "ECHEC : aucun échantillon hors du support n'a été vérifié.\n";
        return 1;
    }

    if (affectedSamples == 0) {
        std::cerr << "ECHEC : aucun échantillon dans le support n'a changé.\n";
        return 1;
    }

    std::cout << "REUSSITE : contrôle local vérifié sur une B-Spline cubique à 20 points.\n"
              << "Point déplacé : " << controlIndex << '\n'
              << "Support paramétrique : [" << supportStart << ", " << supportEnd << "]\n"
              << "Échantillons inchangés hors support : " << unaffectedSamples << '\n'
              << "Échantillons modifiés dans le support : " << affectedSamples << '\n';
    return 0;
}
