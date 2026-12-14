// Silbato de árbitro en 3D (dorado, con cordón violeta), por ray marching de distancias con signo.
// Salida: RGBA de 8 bits sin cabecera (ancho x alto x 4) en el archivo indicado.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct { float x, y, z; } v3;
static v3 V(float x, float y, float z) { v3 r = { x, y, z }; return r; }
static v3 add(v3 a, v3 b) { return V(a.x + b.x, a.y + b.y, a.z + b.z); }
static v3 sub(v3 a, v3 b) { return V(a.x - b.x, a.y - b.y, a.z - b.z); }
static v3 mul(v3 a, float s) { return V(a.x * s, a.y * s, a.z * s); }
static v3 mulv(v3 a, v3 b) { return V(a.x * b.x, a.y * b.y, a.z * b.z); }
static float dot(v3 a, v3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static float len(v3 a) { return sqrtf(dot(a, a)); }
static v3 nrm(v3 a) { return mul(a, 1.0f / len(a)); }
static float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
static float maxf(float a, float b) { return a > b ? a : b; }
static float minf(float a, float b) { return a < b ? a : b; }
static float mixf(float a, float b, float t) { return a + (b - a) * t; }
static float smin(float a, float b, float k) { float h = clampf(0.5f + 0.5f * (b - a) / k, 0, 1); return mixf(b, a, h) - k * h * (1 - h); }
static float smax(float a, float b, float k) { return -smin(-a, -b, k); }

// rotaciones del objeto (en radianes)
static float cy_, sy_, cx_, sx_, cz_, sz_;
static v3 rotObj(v3 p) {   // mundo -> objeto (inversa de Rz*Rx*Ry)
  // inversa de Z
  v3 q = V(cz_ * p.x + sz_ * p.y, -sz_ * p.x + cz_ * p.y, p.z);
  // inversa de X
  q = V(q.x, cx_ * q.y + sx_ * q.z, -sx_ * q.y + cx_ * q.z);
  // inversa de Y
  q = V(cy_ * q.x - sy_ * q.z, q.y, sy_ * q.x + cy_ * q.z);
  return q;
}

static float sdBox(v3 p, v3 b, float r) {
  v3 q = V(fabsf(p.x) - b.x + r, fabsf(p.y) - b.y + r, fabsf(p.z) - b.z + r);
  v3 m = V(maxf(q.x, 0), maxf(q.y, 0), maxf(q.z, 0));
  return len(m) + minf(maxf(q.x, maxf(q.y, q.z)), 0) - r;
}
static float sdCylZ(v3 p, float ra, float hz, float r) {   // cilindro con eje Z, bordes redondeados
  float dx = sqrtf(p.x * p.x + p.y * p.y) - ra + r, dz = fabsf(p.z) - hz + r;
  return minf(maxf(dx, dz), 0) + sqrtf(maxf(dx, 0) * maxf(dx, 0) + maxf(dz, 0) * maxf(dz, 0)) - r;
}
static float sdTorusZ(v3 p, float R, float r) { float q = sqrtf(p.x * p.x + p.y * p.y) - R; return sqrtf(q * q + p.z * p.z) - r; }

// material: 1 = metal dorado, 2 = grip (dorado más oscuro, en franjas)
static int mat_, ESCENA = 0;   // 0 = palo, 1 = bocha
static float yGrip_ = 0;
static float mapa(v3 pw, int conMat) {
  v3 p = rotObj(pw);
  if (ESCENA == 1) {   // bocha con hoyuelos suaves
    float d = len(p) - 0.42f;
    float hoy = 0.0035f * sinf(22 * p.x) * sinf(22 * p.y) * sinf(22 * p.z);
    if (conMat) mat_ = 3;
    return d + hoy;
  }
  // caña: cápsula de arriba hasta el comienzo de la cuchara
  v3 a = V(0, 2.6f, 0), b = V(0, -0.9f, 0), pa = sub(p, a), ba = sub(b, a);
  float h = clampf(dot(pa, ba) / dot(ba, ba), 0, 1);
  v3 q = sub(pa, mul(ba, h));
  float grip = p.y > 1.15f ? 0.022f : 0;
  float cana = sqrtf(q.x * q.x + q.z * q.z * 1.25f + q.y * q.y) - 0.15f - grip;
  // cuchara: arco de toro de 180° hacia abajo y a la derecha, un poco aplanado
  const float cx = 0.38f, cy = -0.9f, R = 0.38f;
  float ang = atan2f(p.y - cy, p.x - cx);
  float th = ang < 0 ? ang + 6.2831853f : ang;
  if (th <= 0.38f) th += 6.2831853f;
  else if (th < 3.14159265f) th = (th - 0.38f < 3.14159265f - th) ? 6.2831853f + 0.38f : 3.14159265f;
  v3 c = V(cx + R * cosf(th), cy + R * sinf(th), 0);
  v3 dq = sub(p, c);
  float cuchara = sqrtf(dq.x * dq.x + dq.y * dq.y + dq.z * dq.z * 2.2f) - 0.165f;
  float d = smin(cana, cuchara, 0.06f);
  if (conMat) { mat_ = p.y > 1.15f ? 2 : 1; yGrip_ = p.y + atan2f(p.z, p.x) / 6.2831853f / 7.0f; }
  return d;
}
static v3 normal(v3 p) {
  const float e = 0.0015f;
  return nrm(V(mapa(add(p, V(e, 0, 0)), 0) - mapa(sub(p, V(e, 0, 0)), 0),
               mapa(add(p, V(0, e, 0)), 0) - mapa(sub(p, V(0, e, 0)), 0),
               mapa(add(p, V(0, 0, e)), 0) - mapa(sub(p, V(0, 0, e)), 0)));
}
static float oclusion(v3 p, v3 n) {
  float o = 0, w = 1;
  for (int i = 1; i <= 6; i++) { float h = 0.06f * i; o += w * (h - mapa(add(p, mul(n, h)), 0)); w *= 0.7f; }
  return clampf(1 - 2.2f * o, 0, 1);
}
// entorno de estudio: arriba claro y cálido, piso oscuro, dos ventanas de luz
static v3 entorno(v3 r) {
  v3 c;
  if (r.y < -0.15f) c = V(0.05f, 0.035f, 0.02f);
  else if (r.y < 0.30f) { float t = (r.y + 0.15f) / 0.45f; c = add(mul(V(0.05f, 0.035f, 0.02f), 1 - t), mul(V(0.55f, 0.40f, 0.22f), t)); }
  else { float t = clampf((r.y - 0.30f) / 0.6f, 0, 1); c = add(mul(V(0.55f, 0.40f, 0.22f), 1 - t), mul(V(1.15f, 1.05f, 0.88f), t)); }
  if (r.x > 0.50f && r.x < 0.78f && r.y > -0.3f) c = mul(c, 0.30f);   // franja oscura: da el reflejo metálico
  float k1 = dot(r, nrm(V(-0.55f, 0.65f, 0.55f)));
  if (k1 > 0.90f) c = add(c, mul(V(2.6f, 2.5f, 2.3f), clampf((k1 - 0.90f) / 0.03f, 0, 1)));
  float k3 = dot(r, nrm(V(-0.30f, 0.38f, 0.88f)));
  if (k3 > 0.80f) c = add(c, mul(V(1.25f, 1.15f, 0.95f), clampf((k3 - 0.80f) / 0.12f, 0, 1)));
  float k2 = dot(r, nrm(V(0.85f, 0.15f, 0.45f)));
  if (k2 > 0.95f) c = add(c, mul(V(1.3f, 1.2f, 1.05f), clampf((k2 - 0.95f) / 0.02f, 0, 1)));
  return c;
}

int main(int argc, char **argv) {
  const int W = argc > 2 ? atoi(argv[2]) : 700, H = W, SS = 3;
  ESCENA = argc > 3 ? atoi(argv[3]) : 0;
  float ry = ESCENA ? 0.4f : 0.45f, rx = ESCENA ? 0.5f : 0.10f, rz = 0.0f;
  cy_ = cosf(ry); sy_ = sinf(ry); cx_ = cosf(rx); sx_ = sinf(rx); cz_ = cosf(rz); sz_ = sinf(rz);
  v3 ojo = ESCENA ? V(0, 0, 9.0f) : V(0.25f, 0.85f, 9.0f), centro = ESCENA ? V(0, 0, 0) : V(0.25f, 0.85f, 0);
  v3 fw = nrm(sub(centro, ojo)), rt = nrm(V(1, 0, 0)), up = V(0, 1, 0);
  const float escala = ESCENA ? 0.6f : 2.1f;   // medio ancho visible
  v3 luz = nrm(V(-0.5f, 0.8f, 0.6f));
  unsigned char *img = calloc((size_t)W * H * 4, 1);
  for (int j = 0; j < H; j++) for (int i = 0; i < W; i++) {
    v3 acc = V(0, 0, 0); float alfa = 0;
    for (int sj = 0; sj < SS; sj++) for (int si = 0; si < SS; si++) {
      float u = ((i + (si + 0.5f) / SS) / W * 2 - 1) * escala, v = -((j + (sj + 0.5f) / SS) / H * 2 - 1) * escala;
      v3 ro = add(add(ojo, mul(rt, u)), mul(up, v)), rd = fw;   // cámara ortográfica
      float t = 0; int pega = 0;
      for (int k = 0; k < 260 && t < 20; k++) { float d = mapa(add(ro, mul(rd, t)), 0); if (d < 0.0006f) { pega = 1; break; } t += d * 0.9f; }
      if (!pega) continue;
      v3 p = add(ro, mul(rd, t));
      mapa(p, 1);
      int m = mat_;
      v3 n = normal(p);
      float ao = oclusion(p, n);
      float cosv = clampf(-dot(rd, n), 0, 1);
      v3 r = sub(rd, mul(n, 2 * dot(rd, n)));
      v3 col;
      if (m == 1) {
        v3 F0 = V(1.0f, 0.70f, 0.26f);
        float f = powf(1 - cosv, 5);
        v3 F = add(F0, mul(sub(V(1, 1, 1), F0), f));
        col = mulv(F, entorno(r));
        col = add(col, mul(F0, 0.10f * maxf(0, dot(n, luz))));
        col = mul(col, 0.25f + 0.75f * ao);
      } else {
        v3 base = V(0.36f, 0.24f, 0.62f);
        if (m == 2) { float fr = yGrip_ * 7.0f - floorf(yGrip_ * 7.0f); base = fr < 0.40f ? V(0.30f, 0.20f, 0.58f) : V(0.90f, 0.88f, 0.96f); }
        if (m == 3) base = V(0.93f, 0.92f, 0.88f);
        float dif = maxf(0, dot(n, luz));
        col = mul(base, 0.30f + 0.85f * dif);
        float es = powf(maxf(0, dot(r, luz)), m == 3 ? 40 : 24) * (m == 3 ? 0.55f : 0.35f);
        col = add(col, V(es, es, es));
        col = mul(col, 0.35f + 0.65f * ao);
      }
      acc = add(acc, col); alfa += 1;
    }
    if (alfa > 0) {
      v3 c = mul(acc, 1.0f / alfa);
      c = V(c.x / (1 + 0.18f * c.x), c.y / (1 + 0.18f * c.y), c.z / (1 + 0.18f * c.z));   // compresión suave de brillos
      unsigned char *px = img + ((size_t)j * W + i) * 4;
      px[0] = (unsigned char)(255 * powf(clampf(c.x, 0, 1), 1 / 2.2f));
      px[1] = (unsigned char)(255 * powf(clampf(c.y, 0, 1), 1 / 2.2f));
      px[2] = (unsigned char)(255 * powf(clampf(c.z, 0, 1), 1 / 2.2f));
      px[3] = (unsigned char)(255 * alfa / (SS * SS));
    }
  }
  FILE *fo = fopen(argv[1], "wb"); fwrite(img, 1, (size_t)W * H * 4, fo); fclose(fo);
  return 0;
}
