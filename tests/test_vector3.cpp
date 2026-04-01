#include "math/Vector3.h"
#include <cassert>

int main() {
    Vector3 v1(1, 2, 3);
    Vector3 v2(4, 5, 6);
    Vector3 sum = v1 + v2;
    assert(sum.x == 5 && sum.y == 7 && sum.z == 9);

    Vector3 norm = v1.normalize();
    assert(norm.length() > 0.99f && norm.length() < 1.01f);

    return 0;
}