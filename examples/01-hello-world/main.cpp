/**
 * Example — Math Test
 *
 * Prueba las operaciones básicas de zoldrix-math.
 */

#include <iomanip>
#include <iostream>
#include <zoldrix/math/math.h>

using namespace Zoldrix::Math;

void PrintVec3(const char *label, const Vec3 &v) {
  std::cout << std::fixed << std::setprecision(3);
  std::cout << "  " << label << ": (" << v.x << ", " << v.y << ", " << v.z
            << ")\n";
}

int main() {
  std::cout << "=== Zoldrix Math Test ===\n\n";

  // ── Vectores ──
  std::cout << "[Vectores]\n";
  Vec3 a(1.0f, 2.0f, 3.0f);
  Vec3 b(4.0f, 5.0f, 6.0f);
  PrintVec3("a", a);
  PrintVec3("b", b);
  PrintVec3("a + b", a + b);
  PrintVec3("a * 2", a * 2.0f);
  PrintVec3("normalize(a)", glm::normalize(a));
  std::cout << "  dot(a, b): " << glm::dot(a, b) << "\n";
  PrintVec3("cross(a, b)", glm::cross(a, b));
  std::cout << "\n";

  // ── Distancias ──
  std::cout << "[Distancias]\n";
  std::cout << "  Distance(a, b): " << Distance(a, b) << "\n";
  std::cout << "  DistanceSq(a, b): " << DistanceSq(a, b) << "\n";
  std::cout << "  AngleBetween(a, b): " << Degrees(AngleBetween(a, b))
            << " grados\n\n";

  // ── Interpolacion ──
  std::cout << "[Interpolacion]\n";
  std::cout << "  Lerp(0, 100, 0.5): " << Lerp(0.0f, 100.0f, 0.5f) << "\n";
  PrintVec3("Lerp(a, b, 0.5)", Lerp(a, b, 0.5f));
  std::cout << "\n";

  // ── Transform ──
  std::cout << "[Transform]\n";
  Transform t;
  t.position = Vec3(10.0f, 0.0f, -5.0f);
  t.rotation = glm::angleAxis(Radians(45.0f), UP);
  t.scale = Vec3(2.0f);

  PrintVec3("Position", t.position);
  PrintVec3("Forward", t.GetForward());
  PrintVec3("Right", t.GetRight());
  PrintVec3("Up", t.GetUp());
  std::cout << "  Scale: " << t.scale.x << "\n\n";

  // ── Constantes ──
  std::cout << "[Constantes]\n";
  PrintVec3("UP", UP);
  PrintVec3("FORWARD", FORWARD);
  PrintVec3("RIGHT", RIGHT);
  std::cout << "  PI: " << PI << "\n";
  std::cout << "\n=== Test completo ===\n";

  return 0;
}
