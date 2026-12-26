#include "app/strada.hpp"

#include <cmath>

using namespace grafica;
using namespace nucleo;

namespace {
std::size_t u(int i) { return static_cast<std::size_t>(i); }
int i(float v) { return static_cast<int>(std::floor(v)); }

// La tavolozza della corsa: ogni strato originale ha i suoi colori, il resto è dipinto dal motore
enum : int { AUTO = 0, CRUSCOTTO = 32, COFANO = 64, TETTO = 96, MONTI = 128, LONTANI = 136, CIELO = 140, SABBIA = 172, ASFALTO = 188,
  PALO = 204, PALO_L, CACTUS, CACTUS_M, CACTUS_L, ROCCIA, ROCCIA_M, ROCCIA_L, RIGA, MEZZERIA, CONSUMATA, OMBRA, SOLE, SOLE_B, CREPA, AGO, NUBE, NUBE_L, FARO, FILO };

std::uint32_t caso(std::uint32_t a, std::uint32_t b) {
  std::uint32_t h = a * 374761393u + b * 668265263u;
  h = (h ^ (h >> 13)) * 1274126177u;
  return h ^ (h >> 16);
}
struct Cima { float x, y; };
float liscio(float a, float b, float k) { return a + (b - a) * k * k * (3 - 2 * k); }
// rumore morbido, ripetuto ogni `giro` celle in orizzontale
float rumore(float x, float y, int giro, std::uint32_t seme) {
  const int a = i(x), b = i(y);
  const auto q = [&](int c, int d) { return static_cast<float>(caso(static_cast<std::uint32_t>(((c % giro) + giro) % giro), static_cast<std::uint32_t>(d) + seme) & 1023) / 1023.f; };
  const float fx = x - static_cast<float>(a), fy = y - static_cast<float>(b);
  return liscio(liscio(q(a, b), q(a + 1, b), fx), liscio(q(a, b + 1), q(a + 1, b + 1), fx), fy);
}

// Seno e solchi delle ruote da tabella: servono a ogni pixel della strada
int giu(float v) { const int k = static_cast<int>(v); return k - (static_cast<float>(k) > v); }      // floor, senza chiamate
struct Tabelle {
  std::array<float, 4096> seno;
  std::array<float, 640> solco;                                                 // passo di 1/256
  Tabelle() {
    for (std::size_t k = 0; k < seno.size(); ++k) seno[k] = std::sin(static_cast<float>(k) * 6.2831853f / 4096);
    for (std::size_t k = 0; k < solco.size(); ++k) solco[k] = std::exp(-std::pow((static_cast<float>(k) / 256 - 1.05f) * 4.5f, 2.f)) * 1.9f;
  }
};
const Tabelle TAB;
float seno(float a) { return TAB.seno[static_cast<std::size_t>(giu(a * (4096 / 6.2831853f)) & 4095)]; }

// Scale3x sulle figure originali
std::vector<std::uint8_t> tripla(const std::vector<std::uint8_t>& p, int w, int h) {
  std::vector<std::uint8_t> o(u(w * h * 9));
  const auto q = [&](int x, int y) { return p[u(std::clamp(y, 0, h - 1) * w + std::clamp(x, 0, w - 1))]; };
  for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
    const auto A = q(x - 1, y - 1), B = q(x, y - 1), C = q(x + 1, y - 1), D = q(x - 1, y), E = q(x, y), F = q(x + 1, y), G = q(x - 1, y + 1), H = q(x, y + 1), I = q(x + 1, y + 1);
    std::array<std::uint8_t, 9> r;
    r.fill(E);
    if (B != H && D != F) {
      if (D == B) r[0] = D;
      if ((D == B && E != C) || (B == F && E != A)) r[1] = B;
      if (B == F) r[2] = F;
      if ((D == B && E != G) || (D == H && E != A)) r[3] = D;
      if ((B == F && E != I) || (H == F && E != C)) r[5] = F;
      if (D == H) r[6] = D;
      if ((D == H && E != I) || (H == F && E != G)) r[7] = H;
      if (H == F) r[8] = F;
    }
    for (int k = 0; k < 9; ++k) o[u((y * 3 + k / 3) * w * 3 + x * 3 + k % 3)] = r[u(k)];
  }
  return o;
}
}  // namespace

Strada::Strada(const Archivio& a) {
  const auto figura = [&](const std::string& n, int base, int chiave, bool colori) {
    const Immagine& g = a.immagine("ice/" + n);
    auto px = g.px;
    for (auto& c : px) c = c == chiave ? std::uint8_t{255} : static_cast<std::uint8_t>(c + base);
    if (colori) for (std::size_t k = 0; k < g.colori.size() / 3 && k < 32; ++k)
      if (std::find(g.px.begin(), g.px.end(), k) != g.px.end()) base_[u(base) + k] = static_cast<std::uint32_t>(g.colori[k * 3] << 16 | g.colori[k * 3 + 1] << 8 | g.colori[k * 3 + 2]);
    return Figura{tripla(px, g.w, g.h), g.w * 3, g.h * 3};
  };
  const auto& c = a.immagine("ice/road").colori;
  for (std::size_t k = 0; k < 32; ++k) base_[k] = static_cast<std::uint32_t>(c[k * 3] << 16 | c[k * 3 + 1] << 8 | c[k * 3 + 2]);
  for (int k = 0; k < 18; ++k) auto_[u(k)] = figura(k ? "HROD/" + std::to_string(k + 1) : "HROD", AUTO, 0, false);
  sterza_ = {figura("HSRV", AUTO, 0, false), figura("HSRV/2", AUTO, 0, false)};
  cruscotto_ = figura("dash", CRUSCOTTO, -1, true);
  cofano_ = figura("hood", COFANO, 0, true);
  tetto_ = figura("roof", TETTO, 0, true);
  // dove il cofano copre di sicuro la strada, contando che ondeggia di qualche pixel: lì sotto non si disegna
  for (int y = 0; y < ALTO; ++y) {
    int sx = 0, dx = LARGO;
    for (int j = y - 317 - 1; j <= y - 317; ++j) {
      if (j < 0 || j >= cofano_.h) { sx = dx = LARGO / 2; break; }
      const auto* q = cofano_.px.data() + u(j * cofano_.w);
      int inizio = LARGO / 2 + 72, b = inizio;
      if (q[inizio] == 255) { sx = dx = LARGO / 2; break; }
      while (inizio > 0 && q[inizio - 1] != 255) --inizio;
      while (b < cofano_.w && q[b] != 255) ++b;
      sx = std::max(sx, inizio - 72 + 9); dx = std::min(dx, b - 72 - 9);
    }
    if (dx > sx) coperto_[u(y)] = {sx, dx};
  }
  monti_ = figura("mtns", MONTI, 0, true);
  lontani_ = figura("mtns1", LONTANI, 2, true);

  nuvole_.resize(u(STRISCIA * ORIZZONTE));
  for (int y = 0; y < ORIZZONTE; ++y) for (int x = 0; x < STRISCIA; ++x) {          // cirri: tirati in orizzontale, più fitti in alto
    const float X = static_cast<float>(x), Y = static_cast<float>(y);
    const float n = rumore(X / 128, Y / 17, 8, 5) * .55f + rumore(X / 32, Y / 7, 32, 77) * .3f + rumore(X / 8, Y / 3, 128, 991) * .15f;
    nuvole_[u(y * STRISCIA + x)] = static_cast<std::uint8_t>(std::clamp((n - .5f - Y / 1300) * 800, 0.f, 255.f));
  }
  grana_.resize(256 * 256);
  for (int y = 0; y < 256; ++y) for (int x = 0; x < 256; ++x) {
    const float X = static_cast<float>(x), Y = static_cast<float>(y);
    const auto torna = [&](float d, std::uint32_t s) { const float fy = Y / d; const int n = static_cast<int>(256 / d); return liscio(rumore(X / d, fy, n, s), rumore(X / d, fy - static_cast<float>(n), n, s), Y / 256); };
    grana_[u(y * 256 + x)] = static_cast<std::uint8_t>(std::clamp((torna(32, 3) * .4f + torna(8, 41) * .3f + static_cast<float>(caso(static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y) + 9000) & 255) / 255 * .3f) * 255, 0.f, 255.f));
  }
}

void Strada::riparti(const Sfida& s) { x_ = prima_ = static_cast<float>(s.stato().x); tempo_ = 0; }
void Strada::passo(const Sfida& s) { prima_ = x_; x_ = static_cast<float>(s.stato().x); ++tempo_; }

void Strada::incolla(Tela& t, const Figura& f, int x, int y, float scala) const {
  const int w = static_cast<int>(static_cast<float>(f.w) * scala), h = static_cast<int>(static_cast<float>(f.h) * scala);
  for (int j = std::max(0, -y); j < h && y + j < ALTO; ++j) {
    const auto* r = f.px.data() + u(std::min(f.h - 1, static_cast<int>((static_cast<float>(j) + .5f) / scala)) * f.w);
    Colore* o = t.riga(y + j);
    for (int k = std::max(0, -x); k < w && x + k < LARGO; ++k) if (const auto c = r[std::min(f.w - 1, static_cast<int>((static_cast<float>(k) + .5f) / scala))]; c != 255) o[x + k] = c;
  }
}

void Strada::cielo(Tela& t, const Vista& v, const Sfida& s) const {
  const int sole = static_cast<int>(240 + 110 * std::sin(s.fase()) + v.volta * 3), deriva = tempo_ / 6 - static_cast<int>(v.volta * 3);
  for (int y = 0; y < ORIZZONTE; ++y) {
    Colore* r = t.riga(y);
    const float dy = static_cast<float>(y - 150), quota = static_cast<float>(y) * 31.f / ORIZZONTE * .85f;
    for (int x = 0; x < LARGO; ++x) {
      const float d = retino(x, y), dx = static_cast<float>(x - sole), q = dx * dx + dy * dy;
      const float alone = q < 260 * 260 ? 1 - std::sqrt(q) / 260 : 0;
      const int l = std::min(31, static_cast<int>(quota + alone * alone * 11 + d));
      r[x] = static_cast<Colore>(CIELO + l);
      const float nube = nuvole_[u(y * STRISCIA + ((x + deriva) & (STRISCIA - 1)))] / 255.f;
      if (nube > d * .9f + .06f) r[x] = static_cast<Colore>(nube > .45f + d * .5f ? NUBE_L : NUBE);
      if (q < 47 * 47 && !(dy > 8 && (y / 4) % 3 == 0)) r[x] = static_cast<Colore>(dy + 47 > d * 34 + 34 ? SOLE_B : SOLE);
    }
  }
  const auto fascia = [&](const Figura& f, int x0, int y0) {
    for (int j = 0; j < f.h && y0 + j < ORIZZONTE + 6; ++j) {
      const auto* riga = f.px.data() + u(j * f.w);
      Colore* o = t.riga(y0 + j);
      for (int x = 0, k = (-x0 % f.w + f.w) % f.w; x < LARGO; ++x, k = k + 1 == f.w ? 0 : k + 1) if (riga[k] != 255) o[x] = riga[k];
    }
  };
  fascia(lontani_, static_cast<int>(v.volta * 3 - 240), ORIZZONTE - 92);
  fascia(monti_, static_cast<int>(v.volta * 6 - 360), ORIZZONTE - 90);
}

// Ogni riga della tela è una striscia di deserto a una certa distanza: 1800/v, con v che cresce scendendo
void Strada::terra(Tela& t, const Vista& v, bool tempesta) const {
  for (int y = ORIZZONTE; y < 426; ++y) {
    const float riga = (static_cast<float>(y - ORIZZONTE) + .6f) / 3, fondo = 1800 / riga, mondo = fondo + v.corsa;
    const float centro = (v.fuga + (v.scarto - v.volta) * riga / 86) * 3, passo = 1800 / riga - 1800 / (riga + .34f);
    const float nitido = std::min(1.f, 5.f / (passo + .5f));                    // lontano la grana svanisce
    const int ry = i(mondo * 2.2f) & 255, ry2 = i(mondo * .35f) & 255;
    const bool tratto = std::fmod(mondo, 44.f) < 24;
    const float ammucchia = (static_cast<float>(grana_[u(ry2 * 256 + 77)]) / 255 - .5f) * .8f;
    const auto *fine = grana_.data() + ry * 256, *grossa = grana_.data() + ry2 * 256;
    const auto pezza = static_cast<std::uint32_t>(i(mondo / 34));
    const float unita = 1 / (riga * 3), vicino = 7.2f + std::min(2.f, riga / 34);
    Colore* o = t.riga(y);
    const auto [copre, scopre] = coperto_[u(y)];
    for (int x = 0; x < LARGO; ++x) {
      if (x == copre && scopre > copre && !v.urto) { x = scopre - 1; continue; }
      const float lato = (static_cast<float>(x) - centro) * unita, a = std::abs(lato);
      const float g = (static_cast<float>(fine[giu(lato * 60) & 255]) * (1 / 255.f) - .5f) * nitido, largo = static_cast<float>(grossa[giu(lato * 11) & 255]) * (1 / 255.f) - .5f;
      const float d = retino(x, y) - .5f;
      const float orlo = 2.32f + g * .22f + largo * .16f;
      int c;
      if (a > orlo) {
        // la sabbia scurisce verso l'orizzonte; increspature e sassolini vicino
        float l = vicino + g * 7 + largo * 5 + (a < 2.75f ? 2.2f : 0);
        l += seno(mondo * .9f + lato * 3) * nitido * .7f;
        c = SABBIA + std::clamp(static_cast<int>(l + d * 1.5f), 0, 15);
        if (g > .33f && riga > 16) c = ROCCIA_M;
      } else {
        float l = 6.f + g * 5.5f + largo * 2.5f + riga / 42 - TAB.solco[std::min<std::size_t>(639, static_cast<std::size_t>(a * 256))];      // le ruote lucidano l'asfalto
        const auto toppa = caso(pezza, static_cast<std::uint32_t>(giu(lato * 1.3f + 9)));
        if (toppa % 13 == 0) l -= 2.4f;                                          // rattoppi di catrame
        if (nitido > .5f && std::abs(seno(mondo * .21f + largo * 9) * 2.1f - lato) < .012f + .02f * nitido) l -= 4;   // crepe
        c = ASFALTO + std::clamp(static_cast<int>(l + d * 1.4f), 0, 15);
        if (a < .055f && tratto && g > -.34f) c = g > .2f ? CONSUMATA : MEZZERIA;
        if (a > 1.97f && a < 2.06f && g > -.3f) c = RIGA;
        const float duna = 2.32f - a - .12f + ammucchia * (tempesta ? 2.4f : 1.f);   // la sabbia invade i bordi
        if (duna < .22f + g * .5f && a > 1.2f && ammucchia < 0) c = SABBIA + std::clamp(static_cast<int>(8 + g * 6 + d), 0, 15);
      }
      o[x] = static_cast<Colore>(c);
    }
  }
}

void Strada::bordo_strada(Tela& t, const Vista& v) const {
  const float primo = std::floor(v.corsa / 34);
  std::array<Cima, 2> filo{{{-9999, 0}, {-9999, 0}}};
  for (int n = 26; n >= 0; --n) {                                               // dal più lontano al più vicino
    const auto k = static_cast<std::uint32_t>(static_cast<int>(primo) + n);
    const float d = (primo + static_cast<float>(n)) * 34 - v.corsa;
    if (d < 19) continue;
    const float r = 1800 / d;
    const auto dove = [&](float lato) { return (v.fuga + r * ((v.scarto - v.volta) / 86 + lato)) * 3; };
    const float suolo = ORIZZONTE + r * 3;
    const auto h = caso(k, 31);
    if (k % 3 == 0) {                                                           // pali del telegrafo a sinistra, coi fili
      const float x = dove(-3.3f), alto = r * 8.6f, spesso = std::max(1.f, r * .2f), cima = suolo - alto;
      for (int y = std::max(0, i(cima)); y < std::min(ALTO, i(suolo)); ++y) for (int j = 0; j < i(spesso) + 1; ++j) t.pixel(i(x) + j, y, static_cast<Colore>(j * 3 < i(spesso) ? PALO_L : PALO));
      for (const float q : {.07f, .17f}) { t.rettangolo(i(x - alto * .13f), i(cima + alto * q), i(alto * .26f) + 1, std::max(1, i(spesso * .7f)), PALO); t.rettangolo(i(x - alto * .13f), i(cima + alto * q), i(alto * .26f) + 1, 1, PALO_L); }
      for (int lato = 0; lato < 2; ++lato) {
        const Cima qui{x + alto * (lato ? .12f : -.12f), cima + alto * .07f}, da = filo[u(lato)];
        if (da.x > -9000) {
          const float passi = std::max(std::abs(qui.x - da.x), std::abs(qui.y - da.y));
          for (float q = 0; q < std::min(passi, 1400.f); ++q) { const float f = q / passi; t.pixel(i(da.x + (qui.x - da.x) * f), i(da.y + (qui.y - da.y) * f + std::sin(f * 3.1416f) * alto * .05f), FILO); }
        }
        filo[u(lato)] = qui;
      }
      continue;
    }
    const float lato = (h & 1 ? 1.f : -1.f) * (3.1f + static_cast<float>(h >> 4 & 63) / 14);
    const float x = dove(lato);
    if (h % 5 < 2) {                                                            // cactus: tronco e due bracci, a coste
      const float alto = r * (1.7f + static_cast<float>(h >> 10 & 15) / 14), w = std::max(1.f, alto * .15f);
      const auto colonna = [&](float cx, float da, float a, float largo) {
        for (int y = i(da); y < i(a); ++y) for (int j = i(-largo / 2); j <= i(largo / 2); ++j) {
          const float q = static_cast<float>(j) / largo + .5f, tondo = static_cast<float>(y) - da;
          if (tondo < largo * .5f && std::pow(q - .5f, 2.f) * 4 + std::pow(1 - tondo / (largo * .5f), 2.f) > 1) continue;
          t.pixel(i(cx) + j, y, static_cast<Colore>((q < .34f ? CACTUS_L : q < .7f ? CACTUS_M : CACTUS) - (largo > 9 && j % 4 == 0 && q >= .34f && q < .7f ? 1 : 0)));
        }
      };
      for (int j = 0; j < i(r * .22f) + 1; ++j) t.rettangolo(i(x - w * .4f), i(suolo) - j, i(w * 3.4f), 1, OMBRA);
      colonna(x, suolo - alto, suolo, w);
      const float gx = alto * .22f;
      for (const float s : {-1.f, 1.f}) {
        const float g = suolo - alto * (s < 0 ? .42f : .55f);
        for (int j = 0; j < i(w * .7f) + 1; ++j) t.rettangolo(i(std::min(x, x + s * gx)), i(g) + j, i(gx) + 1, 1, static_cast<Colore>(j * 3 < i(w * .7f) ? CACTUS_L : CACTUS_M));
        colonna(x + s * gx, g - alto * .3f, g + w * .7f, w * .75f);
      }
    } else if (h % 5 < 4) {                                                     // rocce sfaccettate
      const float w = r * (.5f + static_cast<float>(h >> 9 & 31) / 40), hh = w * .62f;
      for (int y = i(-hh); y <= 0; ++y) for (int j = i(-w); j <= i(w); ++j) {
        const float px = static_cast<float>(j) / w, py = static_cast<float>(-y) / hh, bozza = static_cast<float>(caso(h, static_cast<std::uint32_t>(i(px * 3 + 9))) & 63) / 210;
        if (px * px + py * py > .72f + bozza) continue;
        const float luce = -px * .8f + py + bozza * 1.6f;
        t.pixel(i(x) + j, i(suolo) + y, static_cast<Colore>(luce > .82f ? ROCCIA_L : luce > .2f + retino(j & 3, y & 3) * .2f ? ROCCIA_M : ROCCIA));
      }
    } else for (int j = 0; j < 26; ++j) {                                       // ciuffi d'erba secca
      const auto c = caso(h, static_cast<std::uint32_t>(j) + 50);
      const float a = (static_cast<float>(c & 255) / 255 - .5f) * 2, l = r * (.3f + static_cast<float>(c >> 8 & 63) / 160);
      for (float q = 0; q < l; ++q) t.pixel(i(x + a * q + a * r * .16f), i(suolo - q * (1.2f - std::abs(a) * .5f)), static_cast<Colore>(q > l * .55f ? CONSUMATA : SABBIA + 3));
    }
  }
}

void Strada::ice(Tela& t, const Vista& v, const Sfida& s, float dopo, float avanti) const {
  const Corsa& c = s.stato();
  // le diciannove grandezze originali, con gli intermedi: si parte sempre dalla figura appena più grande
  const float tappa = c.esito == 2 ? std::max(0.f, static_cast<float>(c.distanza) - dopo * .5f) : c.esito == 3 ? std::max(0.f, 1 - dopo * .3f) : std::clamp(17 - avanti * 16, 1.f, 17.f);
  const int a = static_cast<int>(tappa), b = std::min(17, a + 1);
  const float w = std::exp(std::log(static_cast<float>(auto_[u(a)].w)) * (1 - tappa + static_cast<float>(a)) + std::log(static_cast<float>(auto_[u(b)].w)) * (tappa - static_cast<float>(a)));
  const bool scarta = c.esito == 1 && dopo > 2;
  const float size = w / 375;
  float x = (v.fuga + (v.scarto - v.volta) * size * .58f) * 3;
  if (c.esito == 2) x -= dopo * dopo * 1.3f;                                    // ti passa accanto ridendo
  const float suolo = ORIZZONTE + 12 + size * 156;
  if (scarta) x -= (dopo - 2) * (dopo - 2) * 1.55f;
  const Figura& f = scarta ? sterza_[dopo < 9 ? 0 : 1] : auto_[u(a)];
  const float scala = scarta ? 1.f : w / static_cast<float>(f.w), fw = static_cast<float>(f.w) * scala, fh = static_cast<float>(f.h) * scala;
  // il polverone che si porta dietro
  for (int j = 0; j < 260; ++j) {
    const auto k = caso(static_cast<std::uint32_t>(j), static_cast<std::uint32_t>(tempo_ / 2 + j % 7));
    const float px = (static_cast<float>(k & 255) / 255 - .5f) * fw * (scarta ? 2.2f : 1.7f), py = static_cast<float>(k >> 8 & 255) / 255 * fh * .62f;
    const int g = 1 + static_cast<int>(size * static_cast<float>(1 + (k >> 16 & 3)) * 2);
    t.rettangolo(i(x + px + (scarta ? fw * .5f : 0)), i(suolo - py), g, g, static_cast<Colore>(SABBIA + 9 + static_cast<int>(k >> 20 & 5)));
  }
  for (int j = 0; j < std::max(1, i(size * 15)); ++j) { const float o = fw * (.47f - static_cast<float>(j) * .002f); t.rettangolo(i(x - o), i(suolo) - 5 + j, i(o * 2), 1, OMBRA); }
  incolla(t, f, i(x - fw / 2), i(suolo - fh), scala);
  if (!scarta && !c.esito && (tempo_ / 5) % 9 < 2) for (const float l : {-.385f, .385f}) {      // lampeggia coi fari
    const int px = i(x + l * fw), py = i(suolo - fh * .49f), g = std::max(1, i(fw * .05f));
    t.disco(px, py, g / 2, FARO);
    for (int q = -g * 2; q <= g * 2; ++q) { t.pixel(px + q, py, FARO); t.pixel(px, py + q / 2, FARO); }
  }
}

void Strada::abitacolo(Tela& t, const Sfida& s, float avanti, float scossa) const {
  const Corsa& c = s.stato();
  const int trema = (tempo_ % 4 == 0) + static_cast<int>(scossa), piega = static_cast<int>(c.spinta * 1.6);
  incolla(t, cofano_, -72 + piega, 317 + trema);
  t.rettangolo(0, 424 + static_cast<int>(scossa), LARGO, 6, static_cast<Colore>(CRUSCOTTO + 14));    // il bordo del cofano finisce qui
  incolla(t, cruscotto_, -72, 429 + static_cast<int>(scossa));
  incolla(t, tetto_, -72, 26 + static_cast<int>(scossa));
  const auto lancetta = [&](float x, float y, float a, int lungo) {
    for (int k = -8; k < lungo; ++k) { const int px = i(x + std::cos(a) * static_cast<float>(k)), py = i(y + std::sin(a) * static_cast<float>(k)); t.rettangolo(px, py + 2, 2, 2, BUIO); }
    for (int k = -8; k < lungo; ++k) t.rettangolo(i(x + std::cos(a) * static_cast<float>(k)), i(y + std::sin(a) * static_cast<float>(k)), 2, 2, static_cast<Colore>(AGO));
    t.disco(i(x) + 1, i(y) + 1, 4, static_cast<Colore>(CRUSCOTTO + 3));
  };
  const float velocita = c.esito == 2 ? std::max(0.f, .9f - static_cast<float>(c.dopo) * .06f) : c.esito == 3 ? 0.f : std::min(1.f, .15f + avanti * .9f);
  lancetta(384, 512, -3.6f + velocita * 3.6f + std::sin(static_cast<float>(tempo_) * 1.7f) * .015f, 48);
  lancetta(192, 512, -2.2f + std::sin(static_cast<float>(tempo_) * .3f) * .02f, 30);
}

void Strada::disegna(Tela& t, const Sfida& s, float frazione, bool tempesta) {
  const Corsa& c = s.stato();
  const bool ferma = c.esito && c.dopo >= Sfida::CODA - 2;
  const float f = ferma ? 1 : frazione, x = prima_ + (x_ - prima_) * f, tick = static_cast<float>(tempo_) - 1 + f, dopo = c.esito ? static_cast<float>(c.dopo) - (ferma ? 0 : 1 - f) : 0;
  const float avanti = c.tempo ? std::clamp((static_cast<float>(c.tempo) - (c.esito ? 0 : 1 - f)) / static_cast<float>(c.limite), 0.f, 1.f) : 0;
  const float scivola = c.esito == 2 ? std::min(1.f, std::max(0.f, dopo) / 20) : 0;
  Vista v{};
  v.urto = c.esito == 3;
  v.scarto = (190 - x) * .59f + scivola * 135;
  v.volta = v.scarto * .18f + std::sin(static_cast<float>(s.fase()) + tick * .036f) * 5;
  v.fuga = 160 + v.volta;
  const float corre = c.esito == 3 ? std::max(0.f, 1 - dopo / 3) : c.esito == 2 ? std::max(0.f, 1 - dopo / 24) : 1;
  v.corsa = (static_cast<float>(c.tempo) + (c.esito ? dopo * corre : f - 1)) * (3.6f + 2.2f * avanti) + 400;
  cielo(t, v, s);
  terra(t, v, tempesta);
  bordo_strada(t, v);
  ice(t, v, s, std::max(0.f, dopo), avanti);
  for (int j = 0; j < (tempesta ? 420 : 70) + (c.esito == 1 || c.esito == 2 ? 700 : 0); ++j) {      // sabbia nel vento, dalla parte in cui spinge
    const auto k = caso(static_cast<std::uint32_t>(j), 7);
    const float w = static_cast<float>(s.vento()), corsa = (tick * (6 + static_cast<float>(k & 7)) * (w < 0 ? -1.f : 1.f) * 2.4f);
    const int px = ((static_cast<int>(k >> 3 & 1023) + static_cast<int>(corsa)) % LARGO + LARGO) % LARGO, py = 120 + static_cast<int>((k >> 14) % 300);
    t.rettangolo(px, py, 3 + static_cast<int>(k & 7), 1 + (k >> 5 & 1), static_cast<Colore>(SABBIA + 8 + static_cast<int>(k >> 8 & 7)));
  }
  const float scossa = c.esito == 3 && dopo < 16 ? (static_cast<int>(dopo) % 2 ? 1.f : -1.f) * (16 - dopo) * .7f : 0;
  abitacolo(t, s, avanti, scossa);
  if (c.esito != 3) return;
  if (dopo < 3) { t.rettangolo(0, 0, LARGO, ALTO, FARO); return; }
  // il parabrezza: raggi spezzati e tele di ragno dal punto dell'urto
  const float cx = 505, cy = 270, apre = std::min(1.f, (dopo - 2) / 5);
  std::array<std::array<Cima, 9>, 19> nodi{};
  for (int r = 0; r < 19; ++r) for (int q = 0; q < 9; ++q) {
    const auto k = caso(static_cast<std::uint32_t>(r), static_cast<std::uint32_t>(q) + 400);
    const float a = (static_cast<float>(r) + static_cast<float>(k & 63) / 150) * 6.2832f / 19, l = std::pow(static_cast<float>(q), 1.45f) * 21 * (1 + static_cast<float>(k >> 6 & 31) / 160) * apre;
    nodi[u(r)][u(q)] = {cx + std::cos(a) * l * 1.35f, cy + std::sin(a) * l};
  }
  const auto linea = [&](Cima a, Cima b, Colore col) {
    const float n = std::max(1.f, std::max(std::abs(a.x - b.x), std::abs(a.y - b.y)));
    for (float q = 0; q <= n; ++q) { const int px = i(a.x + (b.x - a.x) * q / n), py = i(a.y + (b.y - a.y) * q / n); if (py < 60 || py > 425) continue; t.pixel(px + 1, py + 1, OMBRA); t.pixel(px, py, col); }
  };
  for (int r = 0; r < 19; ++r) for (int q = 0; q < 8; ++q) {
    linea(nodi[u(r)][u(q)], nodi[u(r)][u(q + 1)], CREPA);
    if (q && caso(static_cast<std::uint32_t>(r * 9 + q), 5) % 4) linea(nodi[u(r)][u(q)], nodi[u((r + 1) % 19)][u(q)], q % 2 ? static_cast<Colore>(CREPA) : static_cast<Colore>(NUBE));
  }
}

void Strada::colori(Tavolozza& p, const Sfida& s, bool tempesta) const {
  const auto k = [](double r, double g, double b) { const auto c = [](double v) { return static_cast<std::uint32_t>(std::clamp(v, 0., 255.)); }; return c(r) << 16 | c(g) << 8 | c(b); };
  for (std::size_t j = 0; j < 140; ++j) p[j] = base_[j];
  // ogni sfida ha la sua mattina: dal rosa dell'alba al giallo secco, fino al cielo sporco della tempesta
  constexpr std::array<std::array<double, 6>, 6> ORA{{{44, 58, 118, 255, 178, 128}, {38, 82, 140, 250, 200, 140}, {60, 50, 104, 255, 150, 110}, {34, 92, 150, 238, 214, 170}, {76, 48, 86, 255, 136, 88}, {92, 40, 58, 255, 116, 66}}};
  auto o = ORA[u(s.stato().giro)];
  if (tempesta) o = {104, 74, 62, 222, 162, 104};
  for (int j = 0; j < 32; ++j) { const double f = std::pow(j / 31., 1.15); p[u(CIELO + j)] = k(o[0] + (o[3] - o[0]) * f, o[1] + (o[4] - o[1]) * f, o[2] + (o[5] - o[2]) * f); }
  for (int j = 0; j < 16; ++j) { p[u(SABBIA + j)] = k(112 + 9 * j, 66 + 7.4 * j, 46 + 5 * j); p[u(ASFALTO + j)] = k(34 + 8.6 * j, 32 + 8 * j, 42 + 7.6 * j); }
  constexpr std::array<std::uint32_t, 20> VARI{0x38282f, 0x836949, 0x1f3a2a, 0x3d6a3b, 0x7a9c55, 0x4a2f30, 0x8a5a45, 0xd09a6c, 0xf0dcb4, 0xffd45a, 0xc8a254, 0x261c2b, 0xfff0b4, 0xffb45e, 0xf4f8ff, 0xff4b2b, 0xe8b9a0, 0xffe6c8, 0xfffadc, 0x3a2f3c};
  for (std::size_t j = 0; j < VARI.size(); ++j) p[PALO + j] = VARI[j];
  if (tempesta) { p[NUBE] = 0xc09468; p[NUBE_L] = 0xd8ac7c; for (std::size_t j = MONTI; j < CIELO; ++j) { const auto c = base_[j]; p[j] = k(((c >> 16 & 255) + 170) / 2., ((c >> 8 & 255) + 120) / 2., ((c & 255) + 84) / 2.); } }
}
