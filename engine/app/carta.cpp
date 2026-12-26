#include "app/carta.hpp"

#include <algorithm>
#include <cmath>
#include <queue>

using namespace grafica;

namespace {
std::size_t u(int i) { return static_cast<std::size_t>(i); }
constexpr int QW = Carta::W / 2, QH = Carta::H / 2;
constexpr Colore SABBIA = ACCENTI + 7, RAME = ACCENTI + 6, OMBRA = ACCENTI + 5, ACCIAIO = ACCENTI + 14, CROMO = ACCENTI + 15;

// k contorno, b carrozzeria, d ombra della carrozzeria, w vetri, l fari, s stop, t gomma, c cerchione
constexpr std::array<const char*, 11> CAMION{
    "         kkkkkkk       ", "        kwwkwwwwk      ", "        kwwkwwwwwk     ", "kkkkkkkkkbbkbbbbbbkkkk ", "kbbbbbbbbbbbbbbbbbbbbbk", "sbdbdbdbdbbbbbbbbbbbblk",
    "kbdbdbdbdbbbbbbbbbbbbbk", "kddkttkdddddddkttkdddk ", " kktccttkkkkkktccttkk  ", "   tcctt      tcctt    ", "    ttt        ttt     "};
constexpr std::array<const char*, 9> AUTO{
    "     kkkkkk      ", "   kkwwkwwwkk    ", "  kwwwwkwwwwwk   ", "kkbbbbbkbbbbbbkkk", "sbbbbbbbbbbbbbblk", "kbbbbbbbbbbbbbbbk", "kdkttkdddddkttkdk", " ktccttkkkktcctt ", "   tt       tt   "};
constexpr std::array<std::array<const char*, 7>, 2> FORMICA{{{" t    t    ", "  t  t  t  ", " rrr rrrrr ", "rrrrrrrryrr", " rrr rrrrr ", "  t  t  t  ", " t    t    "}, {"   t    t  ", "  t  t  t  ", " rrr rrrrr ", "rrrrrrrryrr", " rrr rrrrr ", "  t  t  t  ", "   t    t  "}}};
constexpr std::array<std::array<const char*, 9>, 17> ICONE{{
    {"kkkkkkkkk", "kaakakaak", "kakaaakak", "kkkkkkkkk", "kaakkkaak", "kaakykaak", "kaaakaaak", "kaaaaaaak", "kkkkkkkkk"},          // cassa
    {" kkkkkkk ", "kqqqqqqqk", "kqqkkkqqk", "kqkqqqkqk", "kqqqqkqqk", "kqqqkqqqk", "kqqqqqqqk", "kqqqkqqqk", " kkkkkkk "},          // pista
    {" kkkkkkk ", "krrrrwwrk", "krrrwwrrk", "krrwwrrrk", "krwwwwwrk", "krrrwwrrk", "krrwwrrrk", "krrwrrrrk", " kkkkkkk "},          // raid
    {" kkkkkkk ", "kgkkkkkgk", "kkwwwwwkk", "kkwkkkwkk", "kggkwkggk", "kgkwwwkgk", "kgkwkwkgk", "kgkwwwkgk", " kkkkkkk "},          // telefono
    {" kkkkkkk ", "kvvvvykvk", "kvvvkvvvk", "kvkkkkkvk", "kvkrrrkvk", "kvkrrrkvk", "kvkrrrkvk", "kvkkkkkvk", " kkkkkkk "},          // carica
    {" kkkkkkk ", "kwwkkwwwk", "kwkwwkwwk", "kwkkkkwwk", "kwwkkkkwk", "kwwwwkkkk", "kwwwwwkkk", "kwwwwwwkk", " kkkkkkk "},          // chiave
    {" kkkkkkk ", "kykyyykyk", "kkyykyykk", "kkykkkykk", "kkykrkykk", "kkykkkykk", "kkyykyykk", "kykykykyk", " kkkkkkk "},          // onde
    {" kkkkkkk ", "krkrrrkrk", "krrkrkrrk", "kkkkkkkkk", "krrkkkrrk", "kkkkkkkkk", "krrkkkrrk", "krkrrrkrk", " kkkkkkk "},          // formica
    {"kkkkkkkkk", "kgggwgggk", "kgggwgggk", "kgwwwwwgk", "kgggwgggk", "kgggwgggk", " kggwggk ", "  kgggk  ", "   kkk   "},          // scudo
    {"    k    ", "   kak   ", "  kaaak  ", "  kakak  ", " kaakaak ", " kakykak ", "kaakykaak", "kakyyykak", "kkkkkkkkk"},          // tenda
    {" kkk     ", " krkkkkk ", " kkrrrrkk", " krrrrrrk", " krkrrkrk", " krrkkrrk", " krkrrkrk", " krrrrrrk", " kkkkkkkk"},          // tanica
    {"kkkkkkkkk", "krrrwrrrk", "krrrwrrrk", "krrrwrrrk", "krrrwrrrk", "krrrwrrrk", "krrrrrrrk", "krrrwrrrk", "kkkkkkkkk"},          // sos
    {" kkkkkkk ", "kqqqqqqqk", "kqqqqkkqk", "kqqkkkkqk", "kkkkqqkqk", "kqqkkkkqk", "kqqqqkkqk", "kqqqqqqqk", " kkkkkkk "},          // richiamo
    {" kkkkkkk ", "kyyyyyyyk", "kykkykkyk", "kykwkwkyk", "kyykkkyyk", "kykwkwkyk", "kykkykkyk", "kyyyyyyyk", " kkkkkkk "},          // bobina
    {"         ", "kkkkkkkkk", "kwkwwwkwk", "kwwkwkwwk", "kwwwkwwwk", "kwwkrkwwk", "kwkwwwkwk", "kkkkkkkkk", "         "},          // busta
    {"    k    ", "   krk   ", "  krrk   ", " krrarkk ", " krayarrk", "krryyyark", "kraywwyrk", " kraywark", "  kkkkkk "},          // fiamma
    {"  kkkk   ", " kyyyyk  ", "kyqwqqyk ", "kywqqqyk ", "kyqqqqyk ", " kyyyyk  ", "  kkkkak ", "     kaak", "      kk "},          // ingrandimento
}};
Colore tinta(char c, Colore corpo) {
  switch (c) {
    case 'k': return BUIO; case 'w': return BIANCO; case 'l': return ACCENTI + 7; case 's': return ACCENTI + 12; case 't': return OMBRA; case 'c': return ACCENTI + 13;
    case 'b': return corpo; case 'd': return ACCENTI + 10; case 'a': return RAME; case 'y': return SABBIA; case 'q': return ACQUA; case 'r': return ROSSO; case 'g': return VERDE; case 'v': return VIOLA;
    default: return BUIO;
  }
}
}  // namespace

Carta::Carta(const Archivio& a) : i_(&a.immagine("mappa")), fatica_(u(QW * QH), 5) {
  for (int l = 0; l < nucleo::LUOGHI; ++l) { const auto& q = a.luogo(l); posti_[u(l)] = {(q.x0 + q.x1) / 2, (q.y0 + q.y1) / 2}; }
  // le quattro vie del centro hanno le stesse coordinate dell'incrocio: qui si allontanano di qualche passo
  posti_[35] = {308, 204}; posti_[36] = {306, 215}; posti_[37] = {296, 210}; posti_[38] = {317, 209}; posti_[32] = {300, 206}; posti_[33] = {300, 200};
  for (int y = 0; y < QH; ++y) for (int x = 0; x < QW; ++x) {
    std::array<int, 8> n{};
    for (int k = 0; k < 4; ++k) ++n[i_->px[u((y * 2 + k / 2) * W + x * 2 + k % 2)] & 7];
    fatica_[u(y * QW + x)] = n[5] ? 1 : n[1] >= 3 ? 2 : n[4] >= 2 || n[0] ? 14 : 7;       // asfalto, pista di terra, roccia, deserto
  }
}

const std::vector<Carta::Punto>& Carta::via(int da, int a, const nucleo::Intralcio* evita) {
  const auto voce = [&](int p, int q) { return evita ? std::array{p, q, evita->x, evita->y, evita->raggio} : std::array{p, q, 0, 0, 0}; };
  auto& v = vie_[voce(da, a)];
  if (!v.empty()) return v;
  if (const auto r = vie_.find(voce(a, da)); r != vie_.end() && !r->second.empty()) { v.assign(r->second.rbegin(), r->second.rend()); return v; }
  const auto casella = [&](int l) { const auto [x, y] = posto(l); return std::clamp(y / 2, 0, QH - 1) * QW + std::clamp(x / 2, 0, QW - 1); };
  const int via = casella(da), meta = casella(a);
  std::vector<int> quanto(fatica_.size(), 1 << 30), prima(fatica_.size(), -1);
  std::priority_queue<std::pair<int, int>, std::vector<std::pair<int, int>>, std::greater<>> coda;
  quanto[u(via)] = 0; coda.push({0, via});
  while (!coda.empty()) {
    const auto [c, p] = coda.top();
    coda.pop();
    if (p == meta) break;
    if (c > quanto[u(p)]) continue;
    for (int d = 0; d < 9; ++d) {
      const int x = p % QW + d % 3 - 1, y = p / QW + d / 3 - 1;
      if (d == 4 || x < 0 || y < 0 || x >= QW || y >= QH) continue;
      const int q = y * QW + x, dx = evita ? x * 2 - evita->x : 999, dy = evita ? y * 2 - evita->y : 0;
      const int n = c + fatica_[u(q)] * (d % 2 ? 10 : 14) * (evita && dx * dx + dy * dy < (evita->raggio + 3) * (evita->raggio + 3) ? 12 : 1);
      if (n < quanto[u(q)]) { quanto[u(q)] = n; prima[u(q)] = p; coda.push({n, q}); }
    }
  }
  for (int p = meta; p >= 0; p = prima[u(p)]) v.push_back({p % QW * 2 + 1, p / QW * 2 + 1});
  std::reverse(v.begin(), v.end());
  v.front() = posto(da); v.back() = posto(a);
  return v;
}

std::vector<Carta::Punto> Carta::via(int da, int tappa, int a, const nucleo::Intralcio& i) {
  if (!tappa) return via(da, a);
  auto v = via(da, tappa, &i);
  const auto& w = via(tappa, a, &i);
  v.insert(v.end(), w.begin(), w.end());
  return v;
}

Carta::Punto Carta::lungo(const std::vector<Punto>& v, float f, bool* sinistra) {
  const float k = std::clamp(f, 0.f, 1.f) * static_cast<float>(v.size() - 1);
  const auto i = std::min(v.size() - 1, static_cast<std::size_t>(k)), j = std::min(v.size() - 1, i + 1);
  const float r = k - static_cast<float>(i);
  if (sinistra) *sinistra = v[std::min(v.size() - 1, i + 6)].first < v[i > 6 ? i - 6 : 0].first;
  return {static_cast<int>(std::lround(static_cast<float>(v[i].first) + static_cast<float>(v[j].first - v[i].first) * r)), static_cast<int>(std::lround(static_cast<float>(v[i].second) + static_cast<float>(v[j].second - v[i].second) * r))};
}

std::optional<Carta::Punto> Carta::schermo(Punto p) const {
  if (lente) {
    if (in_centro(p)) return Punto{x_ + GX + (p.first - LX) * 3 + 1, y_ + GY + (p.second - LY) * 3 + 1};
    if (sotto_lente(x_ + p.first, y_ + p.second)) return std::nullopt;
  }
  return Punto{x_ + p.first, y_ + p.second};
}

void Carta::fondo(Tela& t) const {
  for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) t.pixel(x_ + x, y_ + y, static_cast<Colore>(CARTA + (i_->px[u(y * W + x)] & 7)));
}

void Carta::vetro(Tela& t) const {
  if (!lente) return;
  t.rettangolo(x_ + GX + 4, y_ + GY + 5, LW * 3 + 2, LH * 3 + 2, OMBRA);
  for (int y = 0; y < LH * 3; ++y) for (int x = 0; x < LW * 3; ++x) t.pixel(x_ + GX + x, y_ + GY + y, static_cast<Colore>(CARTA + (i_->px[u((LY + y / 3) * W + LX + x / 3)] & 7)));
  for (int k = 0; k < 3; ++k) t.cornice(x_ + GX - 1 - k, y_ + GY - 1 - k, LW * 3 + 2 + 2 * k, LH * 3 + 2 + 2 * k, k == 1 ? static_cast<Colore>(AMBRA) : static_cast<Colore>(BUIO));
}

void Carta::tracciato(Tela& t, const std::vector<Punto>& v, Colore c, bool corre) const {
  for (const bool bordo : {true, false}) for (std::size_t i = 0; i < v.size(); ++i) {
    if ((i + static_cast<std::size_t>(corre ? 4000 - t_ / 2 % 4000 : 0)) % 8 > 4) continue;
    if (const auto p = schermo(v[i])) { if (bordo) t.rettangolo(p->first - 2, p->second - 2, 5, 5, BUIO); else t.rettangolo(p->first - 1, p->second - 1, 3, 3, c); }
  }
}

// Che cosa blocca la strada oggi: sabbia che gira, un camion di traverso, l'acqua, i detriti
void Carta::intralcio(Tela& t, const nucleo::Intralcio& w) const {
  const float T = static_cast<float>(t_);
  for (int y = -w.raggio - 2; y <= w.raggio + 2; ++y) for (int x = -w.raggio - 2; x <= w.raggio + 2; ++x) {
    const float r = std::hypot(static_cast<float>(x), static_cast<float>(y)), a = std::atan2(static_cast<float>(y), static_cast<float>(x)), k = r / static_cast<float>(w.raggio);
    if (k > 1.02f) continue;
    const int px = w.x + x, py = w.y + y;
    if (px < 0 || py < 0 || px >= W || py >= H) continue;
    const auto s = schermo({px, py});
    if (!s) continue;
    const auto [sx, sy] = *s;
    if (w.sgombro) { if (k > .95f && static_cast<int>((a + 3.2f) * 9) % 2) t.pixel(sx, sy, VERDE); continue; }
    if (k > .95f) { if (static_cast<int>((a + 3.2f) * 9 + T * .08f) % 2) t.pixel(sx, sy, ROSSO); continue; }
    const float q = retino(px, py);
    if (w.tipo == 0) { const float n = .5f + .5f * std::sin(a * 3 + r * .35f - T * .16f); if (n * (1.1f - k * .7f) > q) t.pixel(sx, sy, n > .8f ? SABBIA : RAME); }
    else if (w.tipo == 2) { const float n = .5f + .5f * std::sin(static_cast<float>(x) * .3f + 2 * std::sin(static_cast<float>(y) * .4f + T * .05f) - T * .2f); if ((1 - k) * 1.5f > q) t.pixel(sx, sy, n > .86f ? CROMO : n > .4f ? ACCIAIO : static_cast<Colore>(ACCENTI + 13)); }
    else if ((1 - k) * .35f > q) t.pixel(sx, sy, RAME);
  }
  if (w.sgombro) return;
  if (w.tipo == 1) veicolo(t, {w.x, w.y}, w.x % 2, ACCENTI + 13, true, false);
  if (w.tipo == 3) for (int i = 0; i < 14; ++i) {
    const float a = static_cast<float>(i) * 2.4f, r = static_cast<float>(w.raggio) * .85f * std::sqrt((static_cast<float>(i) + .5f) / 14);
    if (const auto s = schermo({w.x + static_cast<int>(std::cos(a) * r), w.y + static_cast<int>(std::sin(a) * r)})) {
      const int k = 3 + i % 3;
      t.rettangolo(s->first - 1, s->second - 1, k + 3, k + 2, BUIO); t.rettangolo(s->first, s->second, k + 1, k, ACCENTI + 11); t.rettangolo(s->first, s->second, k, 1, RAME);
    }
  }
}

void Carta::colonna(Tela& t, const std::vector<Punto>& v, bool rada, bool ferma) const {
  const int quante = std::clamp(static_cast<int>(v.size()) / (rada ? 18 : 9), 1, 14);
  for (int i = 0; i < quante; ++i) {
    bool sinistra = false;
    const float f = std::fmod((static_cast<float>(i) + (ferma ? .5f : static_cast<float>(t_ % 300) / 60.f)) / static_cast<float>(quante), 1.f);
    const auto p = schermo(lungo(v, f, &sinistra));
    if (!p) continue;
    const auto& f2 = FORMICA[u(ferma ? 0 : (t_ / 4 + i) % 2)];
    for (int y = 0; y < 7; ++y) for (int x = 0; x < 11; ++x) if (const char c = f2[u(y)][sinistra ? 10 - x : x]; c != ' ') {
      const int px = p->first - 5 + x, py = p->second - 3 + y;
      if (c == 'r') { t.pixel(px, py + 1, BUIO); }
    }
    for (int y = 0; y < 7; ++y) for (int x = 0; x < 11; ++x) if (const char c = f2[u(y)][sinistra ? 10 - x : x]; c != ' ') t.pixel(p->first - 5 + x, p->second - 3 + y, c == 't' ? static_cast<Colore>(BUIO) : tinta(c, ROSSO));
  }
}

void Carta::segno(Tela& t, Punto p, Colore c, bool grande) const {
  const auto s = schermo(p);
  if (!s) return;
  const int r = grande ? 3 : 2;
  t.rettangolo(s->first - r - 1, s->second - r - 1, 2 * r + 3, 2 * r + 3, BUIO); t.rettangolo(s->first - r, s->second - r, 2 * r + 1, 2 * r + 1, c);
  if (grande) t.rettangolo(s->first - 1, s->second - 1, 3, 3, BUIO);
}

void Carta::icona(Tela& t, int px, int py, Icona i) const {
  for (int y = 0; y < 9; ++y) for (int x = 0; x < 9; ++x) if (const char c = ICONE[u(i)][u(y)][x]; c != ' ') t.pixel(px + x, py + y, tinta(c, AMBRA));
}

void Carta::veicolo(Tela& t, Punto p, bool sinistra, Colore c, bool camion, bool in_moto) const {
  const auto s = schermo(p);
  if (!s) return;
  const auto metti = [&](const auto& righe) {
    const int w = static_cast<int>(std::char_traits<char>::length(righe[0])), h = static_cast<int>(righe.size()), x0 = s->first - w / 2, y0 = s->second - h + 2 - (in_moto && t_ % 6 < 2);
    for (int x = 2; x < w - 2; ++x) if ((x + y0) % 2) t.pixel(x0 + x, s->second + 2, OMBRA);
    for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) if (const char k = righe[u(y)][sinistra ? w - 1 - x : x]; k != ' ') t.pixel(x0 + x, y0 + y, tinta(k, c));
    if (in_moto) for (int i = 0; i < 9; ++i) {                   // la polvere che resta indietro
      const int d = (i * 7 + t_) % 22, y = s->second + 1 - (i * 5 + d) % 6 * d / 24;
      t.rettangolo(sinistra ? x0 + w + d : x0 - d, y, d > 14 ? 2 : 3, d > 14 ? 1 : 2, i % 3 ? SABBIA : RAME);
    }
  };
  if (camion) metti(CAMION); else metti(AUTO);
}

void Carta::onda(Tela& t, Punto p, Colore c) const {
  const auto s = schermo(p);
  if (!s) return;
  for (int k = 0; k < 2; ++k) {
    const int r = 5 + (t_ / 2 + k * 9) % 18;
    for (int g = 0; g < 64; ++g) { const float a = static_cast<float>(g) * .0982f; if (r < 16 || g % 2) t.pixel(s->first + static_cast<int>(std::lround(std::cos(a) * static_cast<float>(r))), s->second + static_cast<int>(std::lround(std::sin(a) * static_cast<float>(r))), c); }
  }
}
