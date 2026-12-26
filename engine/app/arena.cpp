#include "app/arena.hpp"

#include <cmath>

using namespace grafica;
using namespace nucleo;

namespace {
std::size_t u(int i) { return static_cast<std::size_t>(i); }
int giu(float v) { const int k = static_cast<int>(v); return k - (static_cast<float>(k) > v); }

enum : int { LV = 5, TERRA = 160, BLU = 192, SABBIA = 201, CROMO = 210, FARO = 217, ALONE, FANALE, POLVERE, VETRO, SCINTILLA, LAMA_L };
constexpr int CX = 480, CY = 232, Z = 4;                    // il centro del filmato (160, 100) sulla tela, e l'ingrandimento

// Le tracce di KFAN, nell'ordine alfabetico del file: guardia, schivate, parata, affondo, fendente, finta, colpito, a terra, riposo
constexpr std::array<std::array<int, 10>, 3> TRACCE{{{3, 6, 2, 5, 18, 20, 7, 8, 4, 19}, {53, 58, 51, 56, 73, 76, 60, 62, 54, 75}, {23, 29, 21, 27, 44, 47, 31, 33, 25, 46}}};
enum { COLPITO = 7, A_TERRA = 8, RIPOSO = 9 };

std::uint32_t caso(std::uint32_t a, std::uint32_t b) {
  std::uint32_t h = a * 374761393u + b * 668265263u;
  h = (h ^ (h >> 13)) * 1274126177u;
  return h ^ (h >> 16);
}
float rumore(float x, float y, std::uint32_t seme) {
  const int a = giu(x), b = giu(y);
  const auto q = [&](int c, int d) { return static_cast<float>(caso(static_cast<std::uint32_t>(c + 999), static_cast<std::uint32_t>(d + 999) + seme * 7919) & 1023) / 1023.f; };
  const auto liscio = [](float p, float r, float k) { return p + (r - p) * k * k * (3 - 2 * k); };
  const float fx = x - static_cast<float>(a), fy = y - static_cast<float>(b);
  return liscio(liscio(q(a, b), q(a + 1, b), fx), liscio(q(a, b + 1), q(a + 1, b + 1), fx), fy);
}

// Scale2x: raddoppia arrotondando le diagonali, senza colori nuovi
std::vector<std::uint8_t> doppia(const std::vector<std::uint8_t>& p, int w, int h) {
  std::vector<std::uint8_t> o(p.size() * 4);
  for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
    const auto q = [&](int a, int b) { return p[u(std::clamp(b, 0, h - 1) * w + std::clamp(a, 0, w - 1))]; };
    const auto E = q(x, y), B = q(x, y - 1), D = q(x - 1, y), F = q(x + 1, y), H = q(x, y + 1);
    const bool si = B != H && D != F;
    auto* r = o.data() + u((y * 2) * w * 2 + x * 2);
    r[0] = si && D == B ? D : E; r[1] = si && B == F ? F : E;
    r[w * 2] = si && D == H ? D : E; r[w * 2 + 1] = si && H == F ? F : E;
  }
  return o;
}
}  // namespace

Arena::Arena(const Archivio& a) : attore_(a, "lame"), a_(&a), auto_(u(LARGO * (Y1 - Y0)), 255), terra_(u(LARGO * (Y1 - Y0))) {
  // la terra battuta originale, triplicata, con sassi, solchi di gomme e le righe sbiadite dei posti
  const auto grande = triplica(a.immagine("FIGHT/terra").px, 320, 200);
  for (int y = Y0; y < Y1; ++y) for (int x = 0; x < LARGO; ++x) {
    const float X = static_cast<float>(x), Y = static_cast<float>(y);
    const int g = grande[u((y + 30) * LARGO + x)];
    float v = g == 26 ? 0.f : g == 25 ? -.9f : g == 18 ? -2.4f : 1.7f;
    v += (rumore(X / 90, Y / 60, 3) - .5f) * 4 + (rumore(X / 14, Y / 9, 9) - .5f) * 2.4f + (rumore(X / 2.4f, Y / 2.2f, 17) - .5f) * 2.4f;
    for (const float s : {0.f, 44.f}) {                     // dove le auto hanno girato per mettersi muso a muso
      const float d1 = std::abs(std::hypot(X - 60, Y + 260) - 420 - s), d2 = std::abs(std::hypot(X - 930, Y - 760) - 440 - s);
      const float d = std::min(d1, d2);
      if (d < 9) v -= (1 - d / 9) * 2.6f - (static_cast<int>(X * .5f + Y * .7f) % 5 == 0 ? 1.1f : 0);
    }
    if ((y / 2 == 42 / 2 + 7 || y / 2 == 404 / 2) && x % 74 < 46 && rumore(X / 4, Y / 3, 31) > .36f) v += 4.5f;
    terra_[u((y - Y0) * LARGO + x)] = static_cast<std::uint8_t>(std::clamp(128 + v * 12, 0.f, 255.f));
  }
  for (std::uint32_t k = 0; k < 90; ++k) {                  // sassolini, con la loro ombra
    const int x = static_cast<int>(caso(k, 1) % LARGO), y = static_cast<int>(caso(k, 2) % (Y1 - Y0 - 8)) + 3, r = 1 + static_cast<int>(caso(k, 3) % 3);
    for (int j = -r; j <= r; ++j) for (int i = -r; i <= r + 2; ++i) if (x + i >= 0 && x + i < LARGO && y + j < Y1 - Y0 && y + j >= 0 && i * i + j * j <= r * r + 4)
      terra_[u((y + j) * LARGO + x + i)] = i > r - 1 ? 84 : i + j < 0 ? 186 : 146;
  }
  automobile(false); automobile(true);
  tempio();

  fondo_.resize(u(GW * GH)); luce_ = piena_ = fondo_;
  for (int j = 0; j < GH; ++j) for (int i = 0; i < GW; ++i) {
    const float x = static_cast<float>(i * 4 + 2), y = static_cast<float>(j * 4 + 2 + Y0);
    const float schermo = std::exp(-(y - Y0) / 90) * (.6f + .4f * std::cos((x - 480) / 330));      // il film illumina il bordo alto
    float v = .11f + .1f * std::max(0.f, schermo);
    const float rimbalzo = std::hypot((x - CX) / 330, (y - CY) / 190);
    v += .13f * std::max(0.f, 1 - rimbalzo);
    fondo_[u(j * GW + i)] = v;
  }
  for (int k = 0; k < 4; ++k) {
    Faro& f = fari_[u(k)];
    f.x = k < 2 ? 146.f : 814.f; f.y = static_cast<float>(k % 2 ? CY + 70 : CY - 70);
    f.forza.resize(u(GW * GH)); f.distanza = f.tonda = f.forza; f.raggio.assign(u(GW * GH), -1);
    for (int j = 0; j < GH; ++j) for (int i = 0; i < GW; ++i) {
      const float dx = (static_cast<float>(i * 4 + 2) - f.x) * (k < 2 ? 1.f : -1.f), dy = static_cast<float>(j * 4 + 2 + Y0) - f.y, d = std::hypot(dx, dy);
      const std::size_t q = u(j * GW + i);
      f.distanza[q] = d;
      f.tonda[q] = .4f * std::min(1.f, .45f + d / 60) * std::exp(-d / 210);                         // una candela fa luce tutt'intorno
      if (dx < 1) continue;
      const float ang = std::atan2(dy, dx);
      f.raggio[q] = static_cast<std::int16_t>(std::clamp(static_cast<int>((ang + 1.5708f) * RAGGI / 3.1416f), 0, RAGGI - 1));
      const float fascio = std::exp(-std::pow((ang - (k % 2 ? -.06f : .06f)) / .34f, 2.f)), nucleo = std::exp(-std::pow(ang / .13f, 2.f));
      f.forza[q] = (fascio * .42f + nucleo * .2f) * std::min(1.f, d / 26) * std::exp(-d / 620);
    }
  }
  // due Hellcats sul bordo del piazzale: testa e braccia del rivale, col braccio senza lama messo anche dall'altra parte
  for (int k = 0; k < 2; ++k) {
    std::vector<std::uint8_t> q(64000, 255);
    struct Pezzo { const Immagine* i; int x, y; };
    std::vector<Pezzo> pezzi;
    attore_.parti(TRACCE[k ? 2 : 1][GUARDIA]);
    attore_.passo([&](const Posa&, const Immagine& s, int x, int y) { pezzi.push_back({&s, x, y}); }, 160, 100);
    const auto testa = std::min_element(pezzi.begin(), pezzi.end(), [](const Pezzo& a1, const Pezzo& b1) { return std::abs(a1.i->w - a1.i->h) < std::abs(b1.i->w - b1.i->h); });
    const float asse = static_cast<float>(testa->x) + static_cast<float>(testa->i->w) / 2;
    const auto metti = [&](const Pezzo& p, bool specchio) {
      for (int j = 0; j < p.i->h; ++j) for (int i = 0; i < p.i->w; ++i) {
        const int v = p.i->px[u(j * p.i->w + i)], x = specchio ? static_cast<int>(2 * asse) - (p.x + i) - 1 : p.x + i, y = p.y + j;
        if (v != p.i->chiave && x >= 0 && x < 320 && y >= 0 && y < 200) q[u(y * 320 + x)] = static_cast<std::uint8_t>(p.i == testa->i && !k ? (v & 23) | 8 : v);
      }
    };
    for (const auto& p : pezzi) if (p.i != testa->i && static_cast<float>(p.x) + static_cast<float>(p.i->w) / 2 > asse) { metti(p, false); metti(p, true); }
    metti(*testa, false);
    folla_[u(k)] = ingrandisci(q);
    folla_[u(k)].x = k ? 634 : 178; folla_[u(k)].y = Y0 - 38;
  }
  riparti(Rivale::ice);
}

// Un'auto dall'alto: una superficie di altezze, illuminata di taglio. A sinistra quella azzurra di Ice, a destra il camion del Doc
void Arena::automobile(bool destra) {
  const float M = 92;
  const auto muso = [&](float l) { return 13 * std::pow(std::abs(l) / M, 4.f) + (destra ? 0.f : 4 * std::pow(std::abs(l) / M, 2.f)); };
  const auto alto = [&](float d, float l) {                  // d: distanza dal paraurti, l: lato
    const float a = std::abs(l), bordo = std::clamp((M - a) / 13, 0.f, 1.f), davanti = std::clamp((d - muso(l)) / 15, 0.f, 1.f);
    float h = 16 * std::sqrt(bordo) * std::sqrt(davanti);
    h += 11 * std::exp(-std::pow((a - 70) / 15, 2.f)) * davanti * (d < 118 ? 1.f : std::max(0.f, 1 - (d - 118) / 20));      // parafanghi
    h += (destra ? 5.f : 9.f) * std::exp(-std::pow(l / 34, 2.f)) * davanti;                                                      // cofano
    if (a < 2.2f && d < 104) h += destra ? -2.5f : 0;
    if (d > 112 + 12 * (l * l) / (M * M)) h += 12;                                                                               // abitacolo
    return h;
  };
  for (int y = Y0; y < Y1; ++y) for (int k = -10; k < 172; ++k) {
    const float l = static_cast<float>(y - CY), d = static_cast<float>(k), a = std::abs(l);
    const int x = destra ? 806 + k : 153 - k;
    if (x < 0 || x >= LARGO) continue;
    int c = -1;
    const float r = retino(x, y);
    const float parabrezza = 112 + 12 * (l * l) / (M * M);
    const auto cromo = [&](float v) { return CROMO + std::clamp(static_cast<int>(v + r), 0, 6); };
    if (a < M && d >= muso(l)) {
      const float gx = alto(d + 1, l) - alto(d - 1, l), gy = alto(d, l + 1) - alto(d, l - 1);
      // luce dallo schermo in alto e riverbero dei fari davanti
      const float n = 1 / std::sqrt(gx * gx + gy * gy + 4), s = (gy * .62f + gx * .55f + 1.5f) * n;
      float v = 1.1f + s * 6.2f - d * .018f + (a > M - 2.5f ? -2.5f : 0);
      if (std::abs(a - 52) < 1.2f && d < 106 && d > 12) v -= 2.6f;              // la linea del cofano
      if (std::abs(d - 107) < 1.3f && a < 60) v -= 2.4f;
      c = (destra ? SABBIA : BLU) + std::clamp(static_cast<int>(v + r - .5f), 0, 8);
      if (d > parabrezza && d < parabrezza + 25 && a < M - 14) {                 // vetro, coi riflessi
        const float riflesso = std::fmod(l * .8f + d + 400, 74.f);
        c = riflesso < 7 || (riflesso > 12 && riflesso < 15) ? VETRO : CROMO + (d < parabrezza + 3 ? 4 : r > .7f ? 1 : 0);
        if (std::abs(l) < 1.5f) c = CROMO + 3;
      }
      if (std::hypot(d - muso(l) - 7, a - 70) < 11) c = std::hypot(d - muso(l) - 5, a - 70) < 7.5f ? FARO : cromo(4);
      if (!destra && a < 17 && d > 40 && d < 92) {                                // il compressore che spunta dal cofano
        const float o = std::fmod(d - 40, 13.f) - 6.5f, e = a - 8;
        c = cromo(3.2f - l * .12f);
        if (o * o / 16 + e * e / 26 < 1) c = CROMO + (o < -1 ? 2 : 0);
        if (a > 15 || d < 42 || d > 90) c = CROMO;
      }
      if (destra && a > 14 && a < 44 && d > 30 && d < 88 && static_cast<int>(d) % 9 < 3) c = SABBIA + (static_cast<int>(d) % 9 == 0 ? 1 : 3);
      if (!destra && std::abs(a - 40) < 2.2f && d > 16 && d < 100) c = VETRO;     // filetti bianchi
    } else if (d >= -8 + muso(l) * .7f && d < muso(l) && a < M - 2) c = cromo(5.2f - std::abs(d - muso(l) * .85f + 4) * 1.1f + (a > 40 && a < 46 ? -2.f : 0));
    else if (d > 20 && d < 58 && a < M + 5 && a >= M) c = CROMO;                   // le gomme
    if (c >= 0) auto_[u((y - Y0) * LARGO + x)] = static_cast<std::uint8_t>(c);
  }
}

// La sala di Nettuno dall'alto: assi di legno scuro, un tridente e un cerchio d'onde intarsiati, le panche spinte ai lati, quattro candelabri
void Arena::tempio() {
  panche_.assign(auto_.size(), 255); tarsia_.resize(terra_.size());
  constexpr float PI = 3.14159f;
  for (int y = Y0; y < Y1; ++y) for (int x = 0; x < LARGO; ++x) {
    const float X = static_cast<float>(x), Y = static_cast<float>(y);
    const int fila = (y - Y0) / 23, dentro = (y - Y0) % 23, corsa = x + static_cast<int>(caso(static_cast<std::uint32_t>(fila), 71) % 190), asse = corsa / 190;
    const auto h = caso(static_cast<std::uint32_t>(fila * 31 + asse), 72);
    float v = (static_cast<float>(h & 255) / 255 - .5f) * 3.4f;
    v += (rumore(X / 46 + static_cast<float>(h >> 8 & 63), Y / 2.6f, 73) - .5f) * 3.2f + (rumore(X / 5, Y / 1.7f, 74) - .5f) * 1.3f;      // la venatura corre lungo l'asse
    if (dentro == 0 || corsa % 190 == 0) v -= 4.5f;
    if (dentro == 1) v += .9f;
    if ((dentro == 5 || dentro == 17) && (corsa % 190 == 5 || corsa % 190 == 184)) v -= 5;                                                       // i chiodi
    const float dx = X - static_cast<float>(CX), dy = Y - static_cast<float>(CY), r = std::hypot(dx, dy), ang = std::atan2(dy, dx);
    const float onda = 176 + 5 * std::sin(ang * 28);
    const auto linea = [&](float d, float meta) { return std::abs(d) < meta; };
    bool chiaro = linea(r - onda, 3.4f) || linea(r - 160, 1.6f) || linea(r - 192, 1.6f);
    // il tridente sta di traverso: l'asta a sinistra, le punte a destra
    const float a = std::abs(dy);
    if (dx > -250 && dx < 172 && a < 5.5f) chiaro = true;
    if (dx > 96 && dx < 110 && a < 58) chiaro = true;
    if (dx >= 104 && dx < 232 && std::abs(a - 52 - 5 * std::sin((dx - 104) / 128 * PI)) < 5.5f) chiaro = true;
    if (dx >= 150 && dx < 250 && a < 5.5f) chiaro = true;
    for (const float punta : {0.f, 52.f}) if (const float da = dx - (punta > 0 ? 226.f : 244.f); da >= 0 && da < 30 && std::abs(a - punta) < 14 * (1 - da / 30)) chiaro = true;
    if (dx < -226 && dx > -262 && std::hypot(dx + 244, dy) < 15) chiaro = std::hypot(dx + 244, dy) > 7;
    if (chiaro) v = v * .5f + 6.2f;
    for (const int riva : {Y0 + 15, Y1 - 16}) if (std::abs(Y - static_cast<float>(riva) - 5 * std::sin(X / 19)) < 2.2f) v = v * .5f + 5;          // due onde lungo le pareti
    tarsia_[u((y - Y0) * LARGO + x)] = static_cast<std::uint8_t>(std::clamp(128 + v * 12, 0.f, 255.f));
  }
  const auto metti = [&](int x, int y, int c) { if (x >= 0 && x < LARGO && y >= Y0 && y < Y1) panche_[u((y - Y0) * LARGO + x)] = static_cast<std::uint8_t>(c); };
  const auto buio = [&](int x, int y) { if (x >= 0 && x < LARGO && y >= Y0 && y < Y1) { auto& c = tarsia_[u((y - Y0) * LARGO + x)]; c = static_cast<std::uint8_t>(c / 3); } };
  for (const bool destra : {false, true}) for (int fila = 0; fila < 2; ++fila) for (int pezzo = 0; pezzo < 2; ++pezzo) {
    const int y0 = Y0 + 12 + pezzo * 196, y1 = y0 + 180, storto = static_cast<int>(caso(static_cast<std::uint32_t>(fila * 2 + pezzo), destra ? 5 : 6) % 9) - 4;
    for (int y = y0; y < y1; ++y) {
      const int da = 6 + fila * 58 + storto * (y - y0) / 180;                                   // la spalliera verso il muro
      for (int k = 0; k < 46; ++k) {
        const int px = destra ? LARGO - 1 - da - k : da + k;
        const bool bordo = y < y0 + 5 || y >= y1 - 5;
        const float grana = (rumore(static_cast<float>(k) / 1.8f, static_cast<float>(y) / 24, static_cast<std::uint32_t>(80 + fila * 2 + pezzo)) - .5f) * 2.6f + retino(px, y) - .5f;
        int c;
        if (k < 9) c = SABBIA + std::clamp(static_cast<int>((k < 2 ? 5.6f : k > 6 ? 1.4f : 4.f) + grana), 0, 8);
        else if (bordo) c = SABBIA + std::clamp(static_cast<int>(4.4f + grana), 0, 8);
        else if (k > 14 && k < 41 && y > y0 + 11 && y < y1 - 12) {                          // il cuscino di velluto, trapuntato
          const float s = std::sin(static_cast<float>(k - 14) / 27 * PI), b = std::hypot(static_cast<float>(k - 28), static_cast<float>((y - y0) % 34 - 17));
          c = BLU + std::clamp(static_cast<int>(1.f + s * 3.1f - (b < 3 ? 2.4f : b < 6 ? .8f : 0) + (retino(px, y) - .5f) * .9f), 0, 8);
        } else c = SABBIA + std::clamp(static_cast<int>((k > 43 ? 5.4f : 2.9f) + grana), 0, 8);
        metti(px, y, c);
      }
      for (int k = 46; k < 55; ++k) if (const int px = destra ? LARGO - 1 - da - k : da + k; retino(px, y) * 9 > static_cast<float>(k - 46)) buio(px, y);
    }
    // qualcuno ha dimenticato il libro dei canti
    if (pezzo == fila) for (int j = 0; j < 26; ++j) for (int i = 0; i < 20; ++i) metti((destra ? LARGO - 40 - fila * 58 : 22 + fila * 58) + i + j / 6, y0 + 60 + j, i == 0 || j == 0 || i == 19 || j == 25 ? CROMO : (std::hypot(static_cast<float>(i) - 9.5f, static_cast<float>(j) - 12.5f) < 4 ? CROMO + 5 : BLU + 1 + (i > 14)));
  }
  for (const int x : {146, 814}) for (const int y : {CY - 70, CY + 70}) {                       // i candelabri, d'ottone
    for (int j = -20; j <= 20; ++j) for (int i = -20; i <= 20; ++i) if (const float r = std::hypot(static_cast<float>(i), static_cast<float>(j)); r < 19) {
      const float s = 3 + 2.6f * std::cos(std::atan2(static_cast<float>(j), static_cast<float>(i)) + 2.2f) - (r > 17 ? 2 : r > 12 && r < 14 ? 1.6f : 0) + retino(x + i, y + j);
      metti(x + i, y + j, CROMO + std::clamp(static_cast<int>(s), 0, 6));
    } else if (r < 23) buio(x + i, y + j);
  }
}

Arena::Figura Arena::ingrandisci(const std::vector<std::uint8_t>& q) const {
  int x0 = 320, y0 = 200, x1 = -1, y1 = -1;
  for (int y = 0; y < 200; ++y) for (int x = 0; x < 320; ++x) if (q[u(y * 320 + x)] != 255) { x0 = std::min(x0, x); x1 = std::max(x1, x); y0 = std::min(y0, y); y1 = std::max(y1, y); }
  if (x1 < 0) return {};
  x0 = std::max(0, x0 - 1); y0 = std::max(0, y0 - 1); x1 = std::min(319, x1 + 1); y1 = std::min(199, y1 + 1);
  const int w = x1 - x0 + 1, h = y1 - y0 + 1;
  std::vector<std::uint8_t> p(u(w * h));
  for (int y = 0; y < h; ++y) std::copy_n(q.begin() + (y0 + y) * 320 + x0, w, p.begin() + y * w);
  return {doppia(doppia(p, w, h), w * 2, h * 2), CX + (x0 - 160) * Z, CY + (y0 - 100) * Z, w * Z, h * Z};
}

void Arena::posa(Figura& f, int traccia, int eta, int x, int y, bool rivale) {
  std::vector<std::uint8_t> q;
  attore_.parti(traccia);
  for (int k = 0; k <= eta; ++k) { q.assign(64000, 255); componi(attore_, q, x, y); }
  // l'ombra arancione disegnata nella figura a terra non serve più: ci pensano i fari. Quella del Doc ha i toni della pelle, e si scurisce
  if (traccia == TRACCE[0][A_TERRA]) { for (auto& c : q) if (c == 2 || c == 4 || c == 29) c = 8; }
  if (traccia == TRACCE[1][A_TERRA] || traccia == TRACCE[2][A_TERRA]) for (auto& c : q) if (c == 18 || c == 25) c = 255;
  if (rivale && chi_ != Rivale::ice && chi_ != Rivale::nick) {              // Nick ha i colori originali; gli altri due la loro giacca e il loro cappello
    static constexpr std::array<std::uint8_t, 17> EDDIE{0, 1, 2, 3, 4, 5, 6, 7, 4, 4, 30, 22, 17, 17, 28, 30, 16}, BILLY{0, 1, 2, 3, 4, 5, 6, 7, 10, 11, 12, 15, 30, 16, 14, 28, 16};
    for (auto& c : q) if (c < 17) c = chi_ == Rivale::eddie ? EDDIE[c] : BILLY[c];
  }
  f = ingrandisci(q);
}

void Arena::riparti(Rivale chi, bool sala) {
  chi_ = chi; sala_ = sala; t_ = 0; ultima_.fill(-1);
}

void Arena::passo(const Lame& l, const std::optional<Azione>& az, bool finito) {
  ++t_;
  int a = 0, b = 0, ea = t_ % 8, eb = t_ % 8;
  if (az) {
    const bool urto = az->eta >= az->q.contatto;
    a = az->q.mia; b = az->q.sua; ea = eb = az->eta;
    if (!a) ea = t_ % 8;
    if (!b) eb = t_ % 8;
    if (urto && az->q.persi) { a = COLPITO; ea = az->eta - az->q.contatto; }
    if (urto && az->q.dati) { b = COLPITO; eb = az->eta - az->q.contatto; }
  } else if (finito) {
    const int e = l.stato().esito;
    if (e == -1) { a = l.stato().vita[0] ? RIPOSO : A_TERRA; ea = std::min(t_ - ultima_[4], 36); }
    if (e == 1) { b = l.stato().vita[1] ? RIPOSO : A_TERRA; eb = std::min(t_ - ultima_[4], 36); }
    if (e == 2) a = b = RIPOSO;
  } else if (const int v = l.intento(); v && t_ % 26 < 9) { b = v; eb = v == FENDENTE ? 1 : 2; }      // si tradisce: un accenno della mossa che farà
  if (!finito) ultima_[4] = t_;
  const int chi = chi_ == Rivale::ice ? 2 : 1;
  const int ta = TRACCE[0][u(a)], tb = TRACCE[u(chi)][u(b)];
  if (ta != ultima_[0] || ea != ultima_[1]) posa(io_, ta, ea, a == A_TERRA ? 184 : 149, a == A_TERRA ? 43 : a == COLPITO ? 118 : 113, false);
  if (tb != ultima_[2] || eb != ultima_[3]) posa(lui_, tb, eb, b == A_TERRA ? 124 : 170, b == A_TERRA ? 124 : b == COLPITO ? 82 : 87, true);
  ultima_[0] = ta; ultima_[1] = ea; ultima_[2] = tb; ultima_[3] = eb;
  illumina();
}

// Ogni faro proietta le sue ombre: per ogni direzione si segna a che distanza incontra un corpo, e dietro è buio
void Arena::illumina() {
  std::vector<std::uint8_t> corpo(u(GW * GH));
  for (const Figura* f : {&io_, &lui_}) for (int j = 0; j < f->h; j += 4) for (int i = 0; i < f->w; i += 4) {
    const int x = (f->x + i) / 4, y = (f->y + j - Y0) / 4;
    if (x >= 0 && x < GW && y >= 0 && y < GH && f->px[u(j * f->w + i)] != 255) corpo[u(y * GW + x)] = 1;
  }
  luce_ = fondo_;
  piena_ = fondo_;
  for (const Faro& f : fari_) {
    const auto& forza = sala_ ? f.tonda : f.forza;
    std::array<float, RAGGI> primo;
    primo.fill(1e9f);
    for (std::size_t q = 0; q < corpo.size(); ++q) if (corpo[q] && f.raggio[q] >= 0) {
      const int largo = 1 + static_cast<int>(2.4f / f.distanza[q] * RAGGI / 3.1416f);
      for (int k = std::max(0, f.raggio[q] - largo); k <= std::min(RAGGI - 1, f.raggio[q] + largo); ++k) primo[u(k)] = std::min(primo[u(k)], f.distanza[q]);
    }
    for (std::size_t q = 0; q < luce_.size(); ++q) if (f.raggio[q] < 0) { if (sala_) { piena_[q] += forza[q]; luce_[q] += forza[q]; } } else {
      const float dietro = f.distanza[q] - primo[u(f.raggio[q])] - 14;
      const float passa = dietro <= 0 ? 1.f : dietro < 170 ? .1f : std::min(1.f, .1f + (dietro - 170) / 260);
      piena_[q] += forza[q];
      luce_[q] += forza[q] * passa;
    }
  }
}

void Arena::incolla(Tela& t, const Figura& f, float buio) const {
  const auto vuoto = [&](int x, int y) { return x < 0 || y < 0 || x >= f.w || y >= f.h || f.px[u(y * f.w + x)] == 255; };
  for (int y = 0; y < f.h; ++y) {
    const int Y = f.y + y;
    if (Y < Y0 || Y >= Y1) continue;
    for (int x = 0; x < f.w; ++x) {
      const int X = f.x + x;
      const auto c = f.px[u(y * f.w + x)];
      if (c == 255 || X < 0 || X >= LARGO) continue;
      // i fari sono bassi, ai due lati: accendono i bordi delle figure
      const float l = piena_[u((Y - Y0) / 4 * GW + X / 4)] * 3.1f * buio + .55f + (vuoto(x - 7, y) || vuoto(x + 7, y) ? .95f * buio : 0) - (vuoto(x, y + 5) ? .5f : 0);
      t.pixel(X, Y, static_cast<Colore>((c & 31) * LV + std::clamp(static_cast<int>(l + retino(X, Y) * .8f), 0, LV - 1)));
    }
  }
}

void Arena::disegna(Tela& t, const Lame& l, const std::optional<Azione>& az) const {
  for (int y = Y0; y < Y1; ++y) {
    Colore* o = t.riga(y);
    const auto *m = (sala_ ? panche_ : auto_).data() + (y - Y0) * LARGO, *g = (sala_ ? tarsia_ : terra_).data() + (y - Y0) * LARGO;
    const float fy = std::clamp((static_cast<float>(y - Y0) - 1.5f) / 4, 0.f, static_cast<float>(GH) - 1.001f);
    const int j = static_cast<int>(fy);
    const float ky = fy - static_cast<float>(j);
    const float *r0 = luce_.data() + j * GW, *r1 = r0 + GW;
    for (int x = 0; x < LARGO; ++x) {
      if (m[x] != 255) { o[x] = m[x]; continue; }
      const float fx = std::min(static_cast<float>(x) * .25f, static_cast<float>(GW) - 1.001f);
      const int i = static_cast<int>(fx);
      const float kx = fx - static_cast<float>(i);
      const float a = r0[i] + (r0[i + 1] - r0[i]) * kx, b = r1[i] + (r1[i + 1] - r1[i]) * kx, luce = a + (b - a) * ky;
      const float v = luce * 25 + static_cast<float>(g[x] - 128) * (1 / 12.f) * (.28f + luce * .9f) + retino(x, y);
      o[x] = static_cast<Colore>(TERRA + std::clamp(static_cast<int>(v), 0, 31));
    }
  }
  for (std::uint32_t k = 0; k < 110; ++k) {                                      // il pulviscolo si vede solo dentro i fasci
    const auto h = caso(k, 55);
    const int x = static_cast<int>((h & 1023) + static_cast<unsigned>(t_) * (1 + (h >> 28 & 1))) % LARGO, y = Y0 + static_cast<int>(static_cast<float>(h >> 10 & 511) * .77f + std::sin(static_cast<float>(t_) * .05f + static_cast<float>(k)) * 7);
    if (y > Y0 && y < Y1 - 1 && luce_[u((y - Y0) / 4 * GW + x / 4)] > .5f + static_cast<float>(h >> 20 & 7) * .03f) t.rettangolo(x, y, 1 + static_cast<int>(h >> 24 & 1), 1, static_cast<Colore>(POLVERE));
  }
  for (const Faro& f : fari_) for (int j = -13; j <= 13; ++j) for (int i = -13; i <= 13; ++i) {
    const int x = static_cast<int>(f.x) + i, y = static_cast<int>(f.y) + j;
    if (sala_) {                                                                   // tre candele per braccio, che tremano
      const float tremo = 5.5f + static_cast<float>(caso(static_cast<std::uint32_t>(t_ / 3), static_cast<std::uint32_t>(f.x + f.y)) % 5) * .5f;
      if (const float d = std::hypot(static_cast<float>(i), static_cast<float>(j)); d < tremo * 1.9f && retino(x, y) > d / (tremo * 1.9f)) t.pixel(x, y, static_cast<Colore>(d < tremo * .7f ? FARO : ALONE));
      continue;
    }
    if (const float d = std::hypot(static_cast<float>(i), static_cast<float>(j)); d < 13 && retino(x, y) > d / 13) t.pixel(x, y, static_cast<Colore>(d < 6 ? FARO : ALONE));
  }
  for (int k = 0; k < 2 && !sala_; ++k) {                                         // la banda guarda, e si agita quando arriva un colpo
    Figura f = folla_[u(k)];
    const bool urlo = az && az->eta >= az->q.contatto && (az->q.persi || az->q.dati);
    f.y += static_cast<int>(std::sin(static_cast<float>(t_) * (urlo ? 1.1f : .07f) + static_cast<float>(k) * 2) * (urlo ? 7 : 3));
    incolla(t, f, .5f);
  }
  const bool io_sotto = io_.h > 260;                                              // chi è a terra sta sotto
  incolla(t, io_sotto ? io_ : lui_, 1);
  incolla(t, io_sotto ? lui_ : io_, 1);
  (void)l;
  if (!az) return;
  const int d = az->eta - az->q.contatto;
  const Scambio& q = az->q;
  if (d >= 0 && d < 6 && (q.persi || q.dati || q.difesa || q.fermato)) {
    const float cx = CX, cy = q.persi ? CY + 62.f : q.dati ? CY - 62.f : static_cast<float>(CY);
    const bool ferro = !q.persi && !q.dati;
    for (int k = 0; k < (ferro ? 34 : 26); ++k) {
      const auto h = caso(static_cast<std::uint32_t>(k), static_cast<std::uint32_t>(l.stato().scambi));
      const float ang = static_cast<float>(h & 1023) / 163, v = (static_cast<float>(h >> 10 & 63) / 9 + 3) * static_cast<float>(d + 1);
      const int x = static_cast<int>(cx + std::cos(ang) * v * 1.5f), y = static_cast<int>(cy + std::sin(ang) * v);
      const int lungo = std::max(1, 5 - d);
      for (int s = 0; s < lungo * 2; ++s) t.pixel(x - static_cast<int>(std::cos(ang) * static_cast<float>(s)), y - static_cast<int>(std::sin(ang) * static_cast<float>(s)), static_cast<Colore>(ferro ? (s < 3 ? SCINTILLA : ALONE) : (k % 3 ? SCINTILLA : FANALE)));
    }
    if (d < 2) for (int s = -26; s <= 26; ++s) { const int e = (26 - std::abs(s)) / 7; t.rettangolo(static_cast<int>(cx) + s, static_cast<int>(cy) - e, 1, e * 2 + 1, static_cast<Colore>(SCINTILLA)); t.rettangolo(static_cast<int>(cx) - e / 2, static_cast<int>(cy) + s / 2, e + 1, 1, static_cast<Colore>(SCINTILLA)); }
  }
}

void Arena::colori(Tavolozza& p) const {
  const auto k = [](double r, double g, double b) { const auto c = [](double v) { return static_cast<std::uint32_t>(std::clamp(v, 0., 255.)); }; return c(r) << 16 | c(g) << 8 | c(b); };
  const auto& c = a_->immagine("FIGHT/terra").colori;
  constexpr std::array<double, LV> F{.34, .62, .9, 1.12, 1.42};
  for (std::size_t i = 0; i < 32; ++i) for (std::size_t l = 0; l < LV; ++l) p[i * LV + l] = k(c[i * 3] * F[l] + 6, c[i * 3 + 1] * F[l] + 4, c[i * 3 + 2] * F[l] + 16 - 3. * static_cast<double>(l));
  // il film cambia inquadratura, e con lui il colore del buio
  const auto scena = caso(static_cast<std::uint32_t>(t_ / 37), 8);
  const double film = .7 + .3 * static_cast<double>(scena & 7) / 7 + .06 * std::sin(t_ * .9), freddo = scena >> 4 & 1 ? 1 : .35;
  const auto rampa = [&](int da, int n, std::initializer_list<std::array<double, 3>> punti) {
    const auto* q = punti.begin();
    for (int i = 0; i < n; ++i) {
      const double f = static_cast<double>(i) * static_cast<double>(punti.size() - 1) / (n - 1);
      const auto a = std::min(static_cast<std::size_t>(f), punti.size() - 2);
      const double z = f - static_cast<double>(a);
      p[u(da + i)] = k(q[a][0] + (q[a + 1][0] - q[a][0]) * z, q[a][1] + (q[a + 1][1] - q[a][1]) * z, q[a][2] + (q[a + 1][2] - q[a][2]) * z);
    }
  };
  rampa(TERRA, 32, {{20 * film, 16 * film, 34 + 16 * film * freddo}, {58, 34, 48 + 8 * film * freddo}, {112, 56, 50}, {172, 88, 58}, {222, 134, 82}, {252, 190, 126}, {255, 232, 184}});
  rampa(BLU, 9, {{8, 14, 44}, {10, 44, 120}, {18, 98, 214}, {80, 176, 255}, {206, 240, 255}});
  rampa(SABBIA, 9, {{28, 20, 22}, {74, 54, 40}, {130, 100, 66}, {190, 154, 104}, {250, 226, 176}});
  rampa(CROMO, 7, {{14, 13, 24}, {62, 62, 80}, {146, 148, 164}, {240, 244, 250}});
  if (sala_) {                                                                    // candele, mogano, velluto blu
    const double fiamma = .94 + .06 * std::sin(t_ * .31) * std::sin(t_ * .13);
    rampa(TERRA, 32, {{10, 10, 24}, {34 * fiamma, 20, 28}, {82 * fiamma, 42, 32}, {140 * fiamma, 76, 40}, {198 * fiamma, 122, 60}, {240 * fiamma, 182, 100}, {255, 228, 160}});
    rampa(BLU, 9, {{8, 12, 36}, {16, 34, 88}, {28, 66, 146}, {62, 118, 196}, {146, 190, 232}});
    rampa(SABBIA, 9, {{22, 10, 14}, {62, 28, 22}, {112, 56, 32}, {164, 94, 48}, {222, 150, 84}});
    rampa(CROMO, 7, {{30, 16, 14}, {104, 66, 22}, {196, 142, 48}, {255, 232, 150}});
  }
  p[FARO] = 0xfffbe2; p[ALONE] = 0xffe09a; p[FANALE] = 0xe0342c; p[POLVERE] = 0xffe6bc; p[VETRO] = 0xb9d6e6; p[SCINTILLA] = 0xffffff; p[LAMA_L] = 0xe6eef4;
}
