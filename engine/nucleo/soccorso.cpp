#include "nucleo/soccorso.hpp"

#include <algorithm>
#include <cmath>
#include <unordered_set>

namespace nucleo {
namespace {
std::size_t u(int i) { return static_cast<std::size_t>(i); }
constexpr std::array<std::array<int, 2>, 4> VERSI{{{0, -12}, {12, 0}, {0, 12}, {-12, 0}}};
constexpr std::array<int, 11> POSE{0, 0, 28, 0, 16, 20, 24, 0, 4, 8, 12};
constexpr std::array<std::array<int, 2>, 32> MISURE{{{39, 29}, {39, 29}, {39, 29}, {39, 29}, {32, 34}, {32, 34}, {32, 34}, {32, 34}, {32, 38}, {34, 38}, {34, 35}, {34, 38}, {35, 34}, {38, 34}, {38, 32}, {38, 34},
                                                     {32, 34}, {32, 34}, {32, 34}, {32, 34}, {38, 32}, {38, 34}, {35, 34}, {38, 34}, {35, 34}, {38, 34}, {38, 32}, {38, 34}, {39, 29}, {39, 29}, {39, 29}, {39, 29}}};

// L'aggancio vale dalla chiamata seguente, come nella routine originale 0x2348C
void avvista(Inseguitrice& a, Posto p, bool fari) {
  if (a.aggancio) { a.meta_x = p.x - 15; a.meta_y = p.y - 15; }
  else if (std::abs(a.x - p.x) < (fari ? 80 : 160) && std::abs(a.y - p.y) < (fari ? 50 : 100)) a.aggancio = true;
}

int contatto(int x, int y, const Inseguitrice& altra, const Inseguitrice& prima) {
  if (std::abs(x - altra.x) >= 30 || std::abs(y - altra.y) >= 30) return 0;
  return (std::abs(prima.x - altra.x) < 30 ? 2 : 0) | (std::abs(prima.y - altra.y) < 30 ? 1 : 0);
}

void insegui(Stato_soccorso& s, int i) {
  Inseguitrice& a = s.formiche[u(i)];
  const int dx = a.x < a.meta_x ? 1 : a.x - 3 > a.meta_x ? -1 : 0, dy = a.y < a.meta_y ? 1 : a.y - 3 > a.meta_y ? -1 : 0;
  const int v = dx && dy ? 2 : 3, x = a.x + dx * v, y = a.y + dy * v;
  int blocco = 0;
  for (int k = 0; k < s.quante; ++k) if (k != i) blocco |= contatto(x, y, s.formiche[u(k)], a);
  if (!(blocco & 1)) a.x = x;
  if (!(blocco & 2)) a.y = y;
  if (dx || dy) a.posa = POSE[u((dx == 1 ? 1 : dx == -1 ? 2 : 0) + (dy == 1 ? 4 : dy == -1 ? 8 : 0))];
}

bool addosso(const Inseguitrice& a, Posto p, int turno) {
  const auto [w, h] = Soccorso::misura(Soccorso::posa(a, turno));
  return p.x > a.x + 4 && p.x < a.x + w && p.y > a.y + 4 && p.y < a.y + h;
}
int lontano(Posto a, Posto b) { return (std::abs(a.x - b.x) + std::abs(a.y - b.y)) / Soccorso::PASSO; }
}  // namespace

int Soccorso::posa(const Inseguitrice& a, int turno) { return a.posa + std::array{0, 1, 2, 1}[u(turno % 4)]; }
std::array<int, 2> Soccorso::misura(int posa) { return MISURE[u(posa)]; }

Soccorso::Soccorso(std::uint32_t seme, int zona, int chi, int formiche) : chi_(chi) {
  static constexpr std::array<std::array<int, 4>, 3> SETTORI{{{5, 6, 7, 8}, {14, 15, 17, 18}, {31, 32, 33, 34}}};
  std::uint32_t r = seme;
  const auto tira = [&](int n) { r = r * 1664525u + 1013904223u; return static_cast<int>((static_cast<std::uint64_t>(r) * static_cast<std::uint64_t>(n)) >> 32); };
  s_.seme = seme; s_.zona = zona;
  s_.settore = SETTORI[u(zona)][u(tira(4))];
  s_.base = s_.doc = {28, 28 + 12 * tira(13)};
  s_.amico = {268, 28 + 12 * tira(13)};
  s_.quante = std::clamp(formiche, 2, 6);
  for (int i = 0; i < s_.quante; ++i) {
    Inseguitrice& a = s_.formiche[u(i)];
    a.x = a.meta_x = 93 + tira(116) + (i > 3 ? 45 : 0);                   // le due in più, solo nei soccorsi liberi, partono fra le altre ma più avanti
    a.y = a.meta_y = i > 3 ? 26 + 84 * (i - 4) : 5 + 42 * i;
  }
  c_.percorso.push_back(s_.doc);
}

bool Soccorso::posso(const Stato_soccorso& s, int o) {
  if (s.esito || o < 0 || o > FERMO) return false;
  if (o == FERMO) return true;
  if (o == RAZZO) return s.razzi > 0;
  const int x = s.doc.x + VERSI[u(o)][0], y = s.doc.y + VERSI[u(o)][1];
  return x >= X0 && x <= X1 && y >= Y0 && y <= Y1;
}

bool Soccorso::muovi(Stato_soccorso& s, int o, int chi) {
  if (!posso(s, o)) return false;
  if (o == RAZZO) { --s.razzi; s.razzo = s.doc; s.dura = 9 + (chi == 4 && s.insieme ? 4 : 0); }
  else if (o < RAZZO) { s.doc.x += VERSI[u(o)][0]; s.doc.y += VERSI[u(o)][1]; s.verso = o; }
  ++s.turno;
  if (s.doc == s.amico && !s.insieme) {
    s.insieme = true;
    if (chi == 0) s.storditi = 5;                                         // Dusty: la portante della radio le confonde
    if (chi == 1) ++s.razzi;                                              // Louie: la pistola lanciarazzi dell'aereo
    if (chi == 2) s.copertura = true;                                     // Ken: il primo morso lo ferma lui
    if (chi == 3) { s.fari = true; for (int i = 0; i < s.quante; ++i) s.formiche[u(i)].aggancio = false; }     // Biff: i fari le abbagliano
    if (chi == 4) { s.razzo = s.doc; s.dura = 10; }                       // Wells: una fiala di feromone
  }
  if (s.insieme && s.doc == s.base) { s.esito = 100; return true; }
  bool morso = false;
  if (s.storditi) --s.storditi;
  else for (int k = 0; k < 2; ++k) for (int i = 0; i < s.quante; ++i) {
    Inseguitrice& a = s.formiche[u(i)];
    avvista(a, s.dura ? s.razzo : s.doc, s.fari);
    insegui(s, i);
    if (addosso(a, s.doc, s.turno)) morso = true;
  }
  if (s.dura) --s.dura;
  if (s.scudo) --s.scudo;
  else if (morso) { if (s.copertura) s.copertura = false; else --s.salute; s.scudo = 4; }
  if (!s.salute || s.turno >= PASSI) s.esito = 101;
  return true;
}

bool Soccorso::ordina(int o) {
  const Stato_soccorso prima = s_;
  if (!muovi(s_, o, chi_)) return false;
  registro_.push_back(o);
  c_.percorso.push_back(s_.doc);
  if (o == RAZZO) c_.lanci.push_back(s_.doc);
  if (s_.salute < prima.salute) c_.ferite.push_back(s_.doc);
  if (s_.insieme && !prima.insieme) c_.incontro = s_.turno;
  bool dietro = false;
  for (int i = 0; i < s_.quante; ++i) {
    const Inseguitrice& a = s_.formiche[u(i)];
    c_.agganci += a.aggancio && !prima.formiche[u(i)].aggancio;
    dietro = dietro || (a.aggancio && !s_.dura);
    const auto [w, h] = misura(posa(a, s_.turno));
    c_.sfiorato = std::min(c_.sfiorato, static_cast<int>(std::hypot(a.x + w / 2 - s_.doc.x, a.y + h / 2 - s_.doc.y)));
  }
  c_.inseguito += dietro;
  return true;
}

bool Soccorso::rischio(int o) const {
  Stato_soccorso q = s_;
  return muovi(q, o, chi_) && (q.salute < s_.salute || q.esito == 101 || (s_.copertura && !q.copertura));
}

int Soccorso::minimo() const { return 2 * lontano(s_.base, s_.amico); }

// Prima le vie semplici del collaudo originale, poi una ricerca a fascio. Vince chi torna con più salute, poi chi fa meno passi
std::vector<int> Soccorso::piano() const {
  if (s_.esito) return {};
  std::vector<int> scelto;
  int salute = 0;
  const auto prova = [&](const Stato_soccorso& q, const std::vector<int>& v) {
    if (q.esito == 100 && (q.salute > salute || (q.salute == salute && v.size() < scelto.size()))) { salute = q.salute; scelto = v; }
  };
  for (int f = 0; f < 20; ++f) for (int g = 0; g < 20; ++g) for (int via = 0; via < 4; ++via) {
    if ((s_.insieme && f) || (!s_.razzi && (f || g))) continue;
    Stato_soccorso q = s_;
    std::vector<int> v;
    while (!q.esito) {
      const bool b = q.insieme;
      const Posto t = b ? q.base : q.amico;
      const int x = t.x - q.doc.x, y = t.y - q.doc.y;
      const int o = !q.dura && q.razzi && q.doc.x == (b ? 268 - g * 12 : 28 + f * 12) && (b || q.razzi > 1) ? RAZZO : x && (!y || via & (b ? 2 : 1)) ? (x > 0 ? 1 : 3) : y > 0 ? 2 : 0;
      if (!muovi(q, o, chi_)) break;
      v.push_back(o);
    }
    prova(q, v);
  }
  // per corridoi: ci si sposta su una riga, la si percorre tutta, poi si scende dal contatto; e lo stesso al ritorno
  for (int f = 0; f <= 12; ++f) for (int g = 0; g <= 12; ++g) {
    if (s_.insieme && f) continue;
    Stato_soccorso q = s_;
    std::vector<int> v;
    const int va = Y0 + f * PASSO, torna = Y0 + g * PASSO;
    const std::array<Posto, 6> tappe{{{s_.doc.x, va}, {s_.amico.x, va}, s_.amico, {s_.insieme ? s_.doc.x : s_.amico.x, torna}, {s_.base.x, torna}, s_.base}};
    for (std::size_t k = s_.insieme ? 3 : 0; k < 6; ++k) while (!q.esito && !(q.doc == tappe[k])) {
      const int o = q.doc.x != tappe[k].x ? (q.doc.x < tappe[k].x ? 1 : 3) : q.doc.y < tappe[k].y ? 2 : 0;
      if (!muovi(q, o, chi_)) break;
      v.push_back(o);
    }
    prova(q, v);
  }
  if (salute == s_.salute) return scelto;
  struct Nodo { Stato_soccorso s; int padre, ordine, voto; };
  std::vector<Nodo> tutti{{s_, -1, -1, 0}};
  std::size_t da = 0;
  while (da < tutti.size()) {
    const std::size_t a = tutti.size();
    std::vector<Nodo> nuovi;
    std::unordered_set<std::uint64_t> visti;
    for (std::size_t i = da; i < a; ++i) for (int o = 0; o <= FERMO; ++o) {
      Nodo n{tutti[i].s, static_cast<int>(i), o, 0};
      if (!muovi(n.s, o, chi_) || n.s.esito == 101) continue;
      const Stato_soccorso& q = n.s;
      const int resta = q.insieme ? lontano(q.doc, q.base) : lontano(q.doc, q.amico) + lontano(q.amico, q.base);
      if (q.esito != 100 && q.turno + resta > PASSI) continue;
      if (q.esito == 100) {
        std::vector<int> v{o};
        for (int k = n.padre; tutti[u(k)].padre >= 0; k = tutti[u(k)].padre) v.push_back(tutti[u(k)].ordine);
        std::reverse(v.begin(), v.end());
        prova(q, v);
        continue;
      }
      // due storie diverse nello stesso posto con le formiche negli stessi posti sono la stessa cosa
      std::uint64_t h = static_cast<std::uint64_t>(q.doc.x * 200 + q.doc.y) * 64 + u(q.razzi * 16 + q.salute * 4 + q.insieme);
      int vicine = 0;
      for (int k = 0; k < q.quante; ++k) {
        const Inseguitrice& f = q.formiche[u(k)];
        h = (h ^ static_cast<std::uint64_t>(f.x * 1000 + f.y)) * 1099511628211u;
        vicine += std::max(0, 60 - std::max(std::abs(f.x + 17 - q.doc.x), std::abs(f.y + 17 - q.doc.y)));
      }
      if (!visti.insert(h).second) continue;
      n.voto = q.salute * 180 + q.razzi * 40 + q.dura * 3 + q.copertura * 90 - resta * 12 - vicine;
      nuovi.push_back(n);
    }
    if (salute == s_.salute) break;                                       // più di così non si può
    const std::size_t largo = std::min<std::size_t>(500, nuovi.size());
    std::partial_sort(nuovi.begin(), nuovi.begin() + static_cast<std::ptrdiff_t>(largo), nuovi.end(), [](const Nodo& p, const Nodo& q) { return p.voto != q.voto ? p.voto > q.voto : p.padre != q.padre ? p.padre < q.padre : p.ordine < q.ordine; });
    nuovi.resize(largo);
    da = a;
    tutti.insert(tutti.end(), nuovi.begin(), nuovi.end());
  }
  return scelto;
}

bool Soccorso::ripeti(const std::vector<int>& r) { return std::all_of(r.begin(), r.end(), [&](int o) { return ordina(o); }); }

std::string impronta(const Soccorso& f) {
  const Stato_soccorso& s = f.stato();
  std::string o;
  const auto n = [&](int v) { o += std::to_string(v); o += ','; };
  for (const int v : {s.settore, s.base.y, s.amico.y, s.doc.x, s.doc.y, s.turno, s.razzi, s.salute, s.esito, s.scudo, s.dura, static_cast<int>(s.insieme)}) n(v);
  if (s.dura) { n(s.razzo.x); n(s.razzo.y); }
  for (int i = 0; i < s.quante; ++i) { const Inseguitrice& a = s.formiche[u(i)]; for (const int v : {a.x, a.y, a.meta_x, a.meta_y, a.posa, static_cast<int>(a.aggancio)}) n(v); }
  return o;
}

}  // namespace nucleo
