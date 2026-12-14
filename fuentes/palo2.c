// Palo de hockey sobre césped (compuesto, brillante) y bocha blanca con hoyuelos, por ray marching.
// Medidas en cm, como uno de verdad: 92 cm de largo, cabeza "midi" de unos 9 cm, bocha de 7,3 cm.
// Uso: palo2 salida.rgba ancho alto escena   (escena 0 = palo, 1 = bocha). Salida: RGBA de 8 bits sin cabecera.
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
static v3 mixv(v3 a, v3 b, float t) { return add(mul(a, 1 - t), mul(b, t)); }
static float smin(float a, float b, float k) { float h = clampf(0.5f + 0.5f * (b - a) / k, 0, 1); return mixf(b, a, h) - k * h * (1 - h); }
static float sstep(float a, float b, float x) { float t = clampf((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }

static int ESCENA = 0;
static float cy_, sy_, cx_, sx_;
static v3 rotObj(v3 p) {   // mundo -> objeto (inversa de Rx * Ry)
  v3 q = V(p.x, cx_ * p.y + sx_ * p.z, -sx_ * p.y + cx_ * p.z);
  return V(cy_ * q.x - sy_ * q.z, q.y, sy_ * q.x + cy_ * q.z);
}

// ---- palo: silueta en el plano (x, y) y extrusión redondeada en z ----
#define LARGO 92.0f
static const float HC_X = 2.8f, HC_Y = 4.6f, HR = 2.8f, HT = 1.8f, ANG_PUNTA = 0.6f;   // cabeza: arco grueso
static float anchoCana(float y) { return mixf(1.8f, 1.25f, sstep(5.0f, 24.0f, y)); }   // se ensancha hacia la cabeza
static float silueta(float x, float y) {
  float w = anchoCana(y);
  // caña sin tapa abajo: desde la altura del centro de la cabeza se une sin escalón con el arco
  float dc = y < HC_Y ? 1e3f : maxf(fabsf(x) - w, y - (LARGO - 1.0f));
  // punta de arriba redondeada
  if (y > LARGO - 1.0f) { float dx = fabsf(x) - (w - 1.0f); dc = sqrtf(maxf(dx, 0) * maxf(dx, 0) + (y - (LARGO - 1.0f)) * (y - (LARGO - 1.0f))) - 1.0f; if (dx < 0) dc = y - LARGO; }
  float ux = x - HC_X, uy = (y - HC_Y) * (y < HC_Y ? 1.12f : 1.0f), a = atan2f(uy, ux), r = sqrtf(ux * ux + uy * uy);
  // grosor: parejo en el talón y un poco más fino hacia la punta
  float tp = HT - 0.12f * sstep(-1.2f, ANG_PUNTA, a);
  float dh;
  if (a <= ANG_PUNTA) dh = fabsf(r - HR) - tp;
  else {
    float tf = HT - 0.12f;
    float ex = HC_X + HR * cosf(ANG_PUNTA) - x, ey = HC_Y + HR * sinf(ANG_PUNTA) - y;
    float d1 = sqrtf(ex * ex + ey * ey) - tf;
    float sx = HC_X - HR - x, sy = HC_Y - y;
    float d2 = sqrtf(sx * sx + sy * sy) - HT;
    dh = minf(d1, d2);
  }
  return minf(dc, dh);
}
static float grosorZ(float y) { return mixf(1.30f, 1.15f, sstep(4.0f, 20.0f, y)); }
static int mat_; static float gy_, gang_;
static float mapaPalo(v3 p, int conMat) {
  const float rr = 0.95f;
  float d2 = silueta(p.x, p.y), hz = grosorZ(p.y);
  // agarre (grip): de 60 a 91 cm, un poco más grueso y con la cinta enrollada en espiral
  float enGrip = sstep(59.5f, 60.5f, p.y) * (1 - sstep(90.6f, 91.0f, p.y));
  float ang = atan2f(p.z, p.x);
  float vuelta = (p.y + ang / 6.2831853f * 2.4f) / 2.4f, fr = vuelta - floorf(vuelta);
  float ranura = 0.05f * sstep(0.0f, 0.08f, fr) * (1 - sstep(0.12f, 0.2f, fr));
  d2 -= enGrip * (0.16f - ranura); hz += enGrip * (0.16f - ranura);
  float wx = d2 + rr, wz = fabsf(p.z) - hz + rr;
  float d = minf(maxf(wx, wz), 0) + sqrtf(maxf(wx, 0) * maxf(wx, 0) + maxf(wz, 0) * maxf(wz, 0)) - rr;
  if (conMat) {
    gy_ = p.y; gang_ = ang;
    if (p.y > 91.0f) mat_ = 4;                 // tapa negra
    else if (enGrip > 0.5f) mat_ = 3;          // grip
    else mat_ = 1;                             // cuerpo (con dibujo violeta)
  }
  return d;
}
// ---- bocha ----
static float mapaBocha(v3 p, int conMat) { if (conMat) mat_ = 5; return len(p) - 3.65f; }
static float mapa(v3 pw, int conMat) { v3 p = rotObj(pw); return ESCENA ? mapaBocha(p, conMat) : mapaPalo(p, conMat); }

static v3 normal(v3 p) {
  const float e = 0.004f;
  return nrm(V(mapa(add(p, V(e, 0, 0)), 0) - mapa(sub(p, V(e, 0, 0)), 0),
               mapa(add(p, V(0, e, 0)), 0) - mapa(sub(p, V(0, e, 0)), 0),
               mapa(add(p, V(0, 0, e)), 0) - mapa(sub(p, V(0, 0, e)), 0)));
}
static float oclusion(v3 p, v3 n) {
  float o = 0, w = 1;
  for (int i = 1; i <= 5; i++) { float h = 0.25f * i; o += w * (h - mapa(add(p, mul(n, h)), 0)); w *= 0.65f; }
  return clampf(1 - 0.9f * o, 0, 1);
}
// estudio neutro: techo claro, piso gris oscuro, dos cajas de luz
static v3 entorno(v3 r) {
  v3 piso = V(0.10f, 0.10f, 0.11f), hor = V(0.45f, 0.46f, 0.50f), cielo = V(0.95f, 0.96f, 1.0f), c;
  if (r.y < -0.1f) c = piso;
  else if (r.y < 0.35f) c = mixv(piso, hor, (r.y + 0.1f) / 0.45f);
  else c = mixv(hor, cielo, clampf((r.y - 0.35f) / 0.5f, 0, 1));
  float k1 = dot(r, nrm(V(-0.6f, 0.55f, 0.6f)));
  if (k1 > 0.93f) c = add(c, mul(V(3.0f, 3.0f, 2.9f), sstep(0.93f, 0.95f, k1)));
  float k2 = dot(r, nrm(V(0.8f, 0.2f, 0.55f)));
  if (k2 > 0.96f) c = add(c, mul(V(1.4f, 1.4f, 1.45f), sstep(0.96f, 0.975f, k2)));
  return c;
}
// dibujo del cuerpo: amarillo lima con una franja violeta en diagonal y una línea fina
static v3 colorCuerpo(float x, float y) {
  v3 lima = V(0.70f, 0.84f, 0.06f), violeta = V(0.10f, 0.07f, 0.42f);
  (void)x;
  if (y > 27.0f && y < 37.0f) return violeta;
  if (y > 38.4f && y < 39.0f) return violeta;
  return lima;
}
// hoyuelos de la bocha: puntos repartidos parejo (espiral de Fibonacci), cóncavos
#define NH 110
static int HOYUELOS = 0;
static v3 hoy_[NH];
static v3 normalBocha(v3 n) {
  float mejor = -2; v3 c = n;
  for (int i = 0; i < NH; i++) { float d = dot(n, hoy_[i]); if (d > mejor) { mejor = d; c = hoy_[i]; } }
  float th = acosf(clampf(mejor, -1, 1)), rd = 0.17f;
  if (th >= rd) return n;
  float k = 0.55f * (th / rd) * (1 - sstep(0.82f, 1.0f, th / rd));
  v3 t = sub(c, mul(n, dot(n, c)));
  float lt = len(t);
  if (lt < 1e-5f) return n;
  return nrm(add(n, mul(t, k / lt * 1.0f)));
}

int main(int argc, char **argv) {
  const int W = atoi(argv[2]), H = atoi(argv[3]), SS = 3;
  ESCENA = atoi(argv[4]);
  int cerca = ESCENA == 2; if (cerca) ESCENA = 0;
  for (int i = 0; i < NH; i++) {
    float y = 1 - 2 * (i + 0.5f) / NH, r = sqrtf(1 - y * y), a = i * 2.39996323f;
    hoy_[i] = V(r * cosf(a), y, r * sinf(a));
  }
  float ry = ESCENA ? 0.5f : 0.42f, rx = ESCENA ? 0.35f : 0.06f;
  cy_ = cosf(ry); sy_ = sinf(ry); cx_ = cosf(rx); sx_ = sinf(rx);
  // encuadre ortográfico: (x0..x1, y0..y1) en cm
  float x0, x1, y0, y1;
  if (ESCENA) { x0 = -3.75f; x1 = 3.75f; y0 = -3.75f; y1 = 3.75f; }
  else if (cerca) { x0 = -3.6f; x1 = 9.2f; y0 = -0.6f; y1 = 15.0f; }
  else { x0 = -3.6f; x1 = 9.2f; y0 = -0.6f; y1 = 92.8f; }
  v3 luz = nrm(V(-0.55f, 0.75f, 0.6f));
  unsigned char *img = calloc((size_t)W * H * 4, 1);
  for (int j = 0; j < H; j++) for (int i = 0; i < W; i++) {
    v3 acc = V(0, 0, 0); float alfa = 0;
    for (int sj = 0; sj < SS; sj++) for (int si = 0; si < SS; si++) {
      float u = x0 + (i + (si + 0.5f) / SS) / W * (x1 - x0), v = y1 - (j + (sj + 0.5f) / SS) / H * (y1 - y0);
      v3 ro = V(u, v, 30), rd = V(0, 0, -1);
      float t = 0; int pega = 0;
      for (int k = 0; k < 300 && t < 60; k++) { float d = mapa(add(ro, mul(rd, t)), 0); if (d < 0.002f) { pega = 1; break; } t += d * 0.8f; }
      if (!pega) continue;
      v3 p = add(ro, mul(rd, t));
      mapa(p, 1);
      int m = mat_;
      v3 n = normal(p);
      if (m == 5 && HOYUELOS) n = normalBocha(n);
      float ao = oclusion(p, n);
      v3 po = rotObj(p);
      v3 alb; float brillo, rug;   // brillo: reflejo de barniz; rug: qué tan mate
      if (m == 1) { alb = colorCuerpo(po.x, po.y); brillo = 0.06f; rug = 0; }
      else if (m == 3) {
        float vuelta = (po.y + gang_ / 6.2831853f * 2.4f) / 2.4f, fr = vuelta - floorf(vuelta);
        alb = fr < 0.22f ? V(0.80f, 0.80f, 0.86f) : V(0.06f, 0.045f, 0.22f);
        brillo = 0.025f; rug = 1;
      }
      else if (m == 4) { alb = V(0.02f, 0.02f, 0.025f); brillo = 0.05f; rug = 0; }
      else { alb = V(0.86f, 0.86f, 0.84f); brillo = 0.05f; rug = 0.3f; }
      float dif = maxf(0, dot(n, luz)), envuelve = maxf(0, (dot(n, luz) + 0.4f) / 1.4f);
      v3 r = sub(rd, mul(n, 2 * dot(rd, n)));
      float cosv = clampf(-dot(rd, n), 0, 1), fres = brillo + (1 - brillo) * powf(1 - cosv, 5);
      v3 amb = mixv(V(0.20f, 0.20f, 0.24f), V(0.42f, 0.42f, 0.46f), n.y * 0.5f + 0.5f);
      v3 col = mulv(alb, add(amb, mul(V(1.05f, 1.02f, 0.98f), 0.55f * dif + 0.35f * envuelve)));
      col = mul(col, 0.45f + 0.55f * ao);
      v3 h = nrm(sub(luz, rd));
      float es = powf(maxf(0, dot(n, h)), rug > 0.5f ? 14.0f : 90.0f) * (rug > 0.5f ? 0.08f : 0.9f);
      col = add(col, V(es, es, es));
      v3 env = entorno(r);
      if (rug > 0.5f) env = mul(env, 0.25f);
      col = add(mul(col, 1 - fres), mul(env, fres * (0.5f + 0.5f * ao)));
      acc = add(acc, col); alfa += 1;
    }
    if (alfa > 0) {
      v3 c = mul(acc, 1.0f / alfa);
      c = V(c.x / (1 + 0.15f * c.x), c.y / (1 + 0.15f * c.y), c.z / (1 + 0.15f * c.z));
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
