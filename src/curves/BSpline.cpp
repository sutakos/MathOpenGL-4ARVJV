#include "curves/BSpline.h"

void BSpline::resetKnots() {
    int n = (int)pts.size() - 1;
    int m = n + degree + 1;          // indices 0..m
    knots.assign(m + 1, 0.0);

    if (!clamped) {
        for (int i = 0; i <= m; ++i) knots[i] = i;   // uniforme
    } else {
        // p+1 fois 0, nœuds internes croissants, p+1 fois max
        for (int i = 0; i <= m; ++i) {
            if (i <= degree)      knots[i] = 0;
            else if (i >= n + 1)  knots[i] = n - degree + 1;
            else                  knots[i] = i - degree;
        }
    }
}