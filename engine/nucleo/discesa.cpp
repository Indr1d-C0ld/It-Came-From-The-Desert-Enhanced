#include "nucleo/discesa.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace nucleo {
namespace {
std::size_t u(int i) { return static_cast<std::size_t>(i); }
bool libera(const Grotta& g, int da, int a) { return a >= 0 && a < GN && g.aperto[u(a)] && std::abs(a % GW - da % GW) <= 1; }
int verso(int a, int b) {
  for (int i = 0; i < 4; ++i) if (PASSI[u(i)] == b - a) return i;
  return -1;
}
}  // namespace

double lontano(int a, int b) { return std::hypot(gx(a) - gx(b), gy(a) - gy(b)); }

std::vector<int> campo(const Grotta& g, int da, int limite) {
  std::vector<int> d(GN, -1), q;
  q.reserve(4096);
  q.push_back(da);
  d[u(da)] = 0;
  for (std::size_t r = 0; r < q.size(); ++r) {
    const int i = q[r];
    if (d[u(i)] >= limite) break;
    for (const int p : PASSI) if (const int j = i + p; libera(g, i, j) && d[u(j)] < 0) { q.push_back(j); d[u(j)] = d[u(i)] + 1; }
  }
  return d;
}

std::vector<int> strada(const Grotta& g, int da, int a) {
  if (da < 0 || a < 0 || da >= GN || a >= GN || !g.aperto[u(da)] || !g.aperto[u(a)]) return {};
  const auto d = campo(g, a);
  std::vector<int> v;
  const auto vale = [&](int i) { return i >= 0 && i < GN ? d[u(i)] : -9; };
  for (int i = da, p = 0; d[u(i)] > 0;) {
    if (!p || vale(i + p) != d[u(i)] - 1) for (const int k : PASSI) if (vale(i + k) == d[u(i)] - 1 && std::abs((i + k) % GW - i % GW) <= 1) { p = k; break; }
    i += p;
    v.push_back(i);
  }
  return v;
}

void Nidi::prepara() {
  for (Grotta& g : grotte) {
    const auto primo = campo(g, g.punti[0]), ultimo = campo(g, g.punti[1]);
    g.siti.clear();
    for (const int b : g.buchi) {
      const int centro = b % 50 * 8 + 4 + (b / 50 * 9 + 4) * GW;
      int pos = g.aperto[u(centro)] ? centro : -1;
      for (const int p : PASSI) if (pos < 0 && g.aperto[u(centro + p)]) pos = centro + p;
      if (pos < 0) throw std::runtime_error("formicaio senza accesso a un cunicolo");
      if (const int c = primo[u(pos)] + ultimo[u(pos)] - primo[u(g.punti[1])]; c >= 20) g.siti.push_back({pos, c});
    }
    if (g.siti.empty()) throw std::runtime_error("formicaio senza deviazioni");
  }
}

Discesa::Discesa(const Nidi& n, std::uint32_t seme, int bonus, int aiuti, int taniche, bool dosato) : n_(&n) {
  s_.seme = seme; s_.caso = seme + 51; s_.bonus = bonus; s_.aiuti = aiuti;
  s_.vita = 4 + bonus;
  s_.fuoco = 2 * (dosato ? 8 + bonus * 2 + taniche : 10 + bonus * 2);
  entra(0);
}

int Discesa::caso(int n) {
  s_.caso = s_.caso * 1664525u + 1013904223u;
  return static_cast<int>(static_cast<double>(n) * s_.caso / 4294967296.0);
}

void Discesa::entra(int piano) {
  s_.piano = piano;
  s_.grotta = static_cast<int>(piano ? 4 + s_.seme / 4 % 2 : s_.seme % 4);
  const Grotta& g = grotta();
  s_.pos = g.punti[0]; s_.dir = 2; s_.pista.clear(); s_.traccia = {s_.pos}; s_.fotogrammi = s_.muove = 0;
  s_.spara = s_.attesa = s_.immune = 0; s_.formiche.clear(); s_.kit.clear(); s_.armata = false; s_.conto = 0;
  const auto via = strada(g, s_.pos, g.punti[1]);
  const int quante = 5 + piano * 3;
  const auto lunga = static_cast<double>(via.size());
  for (int i = 1; i <= quante; ++i) s_.formiche.push_back({via[static_cast<std::size_t>((i - .33 + caso(25) / 100.0) * lunga / (quante + 1))], 3, false, -1, ++id_});
  for (const double k : {.34, .72}) s_.kit.push_back(via[static_cast<std::size_t>(k * lunga)]);
  const Sito& q = g.siti[(s_.seme / 8 + static_cast<std::uint32_t>(s_.aiuti)) % g.siti.size()];
  s_.segnale = q.pos; s_.giro = q.costo; s_.devia = false;
  s_.guardia = Nascita{q.pos};
  s_.avviso = Avviso::inizio;
}

int Discesa::meta() const { return s_.devia ? s_.segnale : grotta().punti[s_.armata ? 0 : 1]; }

int Discesa::cella(int x, int y) const {
  const auto& g = grotta();
  int meglio = 1 << 30, j = -1;
  for (int v = std::max(0, y / 3 - 16); v < std::min(GH, y / 3 + 17); ++v) for (int k = std::max(0, x / 4 - 12); k < std::min(GW, x / 4 + 13); ++k) {
    const int i = v * GW + k, e = (gx(i) - x) * (gx(i) - x) + (gy(i) - y) * (gy(i) - y);
    if (g.aperto[u(i)] && e < meglio) { meglio = e; j = i; }
  }
  return j;
}

bool Discesa::nota(char tipo, int dato) {
  if (s_.esito) return false;
  mosse_.push_back({tempo_, tipo, dato});
  return true;
}

void Discesa::incammina(int dest) {
  s_.pista = strada(grotta(), s_.pos, dest);
  s_.avviso = s_.pista.empty() ? Avviso::fermo : Avviso::cammina;
}
void Discesa::segui() { if (nota('g')) incammina(meta()); }
void Discesa::vai(int c) { if (c >= 0 && c < GN && nota('v', c)) incammina(c); }
void Discesa::ferma() { if (nota('f')) { s_.pista.clear(); s_.avviso = Avviso::fermo; } }
void Discesa::getto(bool breve) { if (breve != s_.breve && nota('b', breve)) s_.breve = breve; }
void Discesa::cambia_meta() {
  if (!segnale_attivo() || !nota('r')) return;
  s_.devia = !s_.devia;
  incammina(meta());
}

void Discesa::spara() {
  if (s_.attesa || !nota('s')) return;
  if (!s_.fuoco) { s_.avviso = Avviso::vuoto; return; }
  const bool breve = s_.breve || s_.fuoco == 1;
  s_.attesa = breve ? 6 : 9; s_.spara = breve ? 4 : 7; s_.fuoco -= breve ? 1 : 2; s_.ultimo_breve = breve;
  ++b_.getti;
  const auto d = campo(grotta(), s_.pos);
  const auto preso = [&](const Formica& f) { return d[u(f.pos)] >= 0 && d[u(f.pos)] <= (breve ? 10 : 19); };
  const Formica* prima = nullptr;
  int quante = 0;
  for (const Formica& f : s_.formiche) if (preso(f)) { ++quante; if (!prima || d[u(f.pos)] < d[u(prima->pos)]) prima = &f; }
  if (!prima) { s_.avviso = Avviso::mancato; s_.colpo = -1; return; }
  const auto via = strada(grotta(), s_.pos, prima->pos);
  if (!via.empty()) s_.dir = verso(s_.pos, via[0]);
  s_.colpo = prima->pos;
  std::erase_if(s_.formiche, preso);
  s_.uccise += quante;
  s_.avviso = Avviso::libero;
}

void Discesa::soccorri() {
  s_.soccorsi |= 1 << s_.piano; s_.devia = false; s_.pista.clear();
  if (s_.piano) { s_.avviso = Avviso::radio; return; }
  s_.vita = std::min(4 + s_.bonus, s_.vita + 1);
  s_.fuoco += 2 * (2 + s_.aiuti);
  s_.avviso = Avviso::salvo;
}

void Discesa::usa() {
  if (!vicino() || !nota('e')) return;
  if (s_.devia) { soccorri(); return; }
  if (!s_.piano) { entra(1); return; }
  if (s_.armata) { s_.esito = 1; s_.pista.clear(); return; }
  s_.armata = true; s_.conto = 2400 + s_.bonus * 150; s_.pista.clear(); s_.avviso = Avviso::fuga;
  const auto via = strada(grotta(), s_.pos, meta());
  for (int i = 1; i <= 4; i += s_.soccorsi & 2 ? 2 : 1) s_.formiche.push_back({via[u(i) * via.size() / 5], 0, false, -1, ++id_});
}

void Discesa::schiudi() {
  if (!s_.guardia || s_.armata) return;
  Nascita& a = *s_.guardia;
  if (a.fase == -1) {
    if (lontano(a.pos, s_.pos) > 124 || campo(grotta(), s_.pos, 30)[u(a.pos)] < 0) return;      // più di 30 passi
    a.fase = 0;
  }
  const std::size_t k = u(a.fase++) * 24;
  a.figura = n_->nascita.at(k + 1);
  if (n_->nascita[k] == 2) {
    s_.formiche.push_back({a.pos, 2, false, 14, ++id_});
    s_.guardia.reset();
  }
}

void Discesa::passo(int dir) {
  if (s_.esito) return;
  if (dir != mano_) { nota('m', dir); mano_ = dir; }
  ++tempo_;
  const Grotta& g = grotta();
  ++s_.fotogrammi;
  schiudi();
  for (int* k : {&s_.spara, &s_.attesa, &s_.immune, &s_.muove}) if (*k) --*k;
  if (s_.armata && --s_.conto <= 0) { s_.esito = -2; return; }
  if (dir >= 0) {
    s_.pista.clear(); s_.dir = dir;
    if (const int p = s_.pos + PASSI[u(dir)]; libera(g, s_.pos, p)) s_.pista = {p};
  }
  if (!s_.pista.empty()) {
    const int dopo = s_.pista.front();
    s_.pista.erase(s_.pista.begin());
    s_.dir = verso(s_.pos, dopo); s_.pos = dopo; s_.muove = 3;
    ++b_.passi;
    if (lontano(s_.pos, s_.traccia.back()) >= 12) s_.traccia.push_back(s_.pos);
    if (const auto k = std::find_if(s_.kit.begin(), s_.kit.end(), [&](int i) { return lontano(i, s_.pos) < 15; }); k != s_.kit.end()) {
      s_.kit.erase(k); s_.fuoco += 8; s_.vita = std::min(4 + s_.bonus, s_.vita + 1); s_.avviso = Avviso::kit;
      ++b_.kit;
    }
    if (s_.pista.empty()) s_.avviso = vicino() ? Avviso::pronto : Avviso::fermo;
  }
  if (s_.fotogrammi % 3) return;
  std::vector<int> d;
  const auto vale = [&](int i) { return i >= 0 && i < GN ? d[u(i)] : -9; };
  for (Formica& a : s_.formiche) {
    if (lontano(a.pos, s_.pos) > 105) continue;
    if (d.empty()) d = campo(g, s_.pos, 32);
    const int k = d[u(a.pos)];
    if (k < 0 || k > 32) continue;
    if (!a.sveglia && k <= 19) { a.sveglia = true; s_.avviso = Avviso::allarme; s_.pista.clear(); }
    if (k <= 3 && !s_.immune) {
      --s_.vita; s_.immune = 37; s_.avviso = Avviso::morso; a.morta = true;
      ++b_.morsi;
      if (!s_.vita) { s_.esito = -1; return; }
    } else if (k > 2) {
      int j = 0;
      while (j < 4 && vale(a.pos + PASSI[u(j)]) != k - 1) ++j;
      if (j == 4) continue;
      if (a.angolo >= 0) { a.angolo = n_->svolte.at(u(a.angolo * 16 + j * 4)); a.dir = (a.angolo + 2) / 4 % 4; }
      else a.dir = j;
      a.pos += PASSI[u(j)];
    }
  }
  std::erase_if(s_.formiche, [](const Formica& a) { return a.morta; });
}

bool Discesa::ripeti(const std::vector<Mossa>& m, int tempo) {
  int mano = -1;
  if (tempo < 0 || tempo > 1000000) return false;
  for (const Mossa& q : m) {
    if (q.tempo < tempo_ || q.tempo > tempo || s_.esito) return false;
    while (tempo_ < q.tempo && !s_.esito) passo(mano);
    switch (q.tipo) {
      case 'm': if (q.dato < -1 || q.dato > 3) return false; mano = q.dato; break;
      case 'g': segui(); break;
      case 'v': if (q.dato < 0 || q.dato >= GN) return false; vai(q.dato); break;
      case 'f': ferma(); break;
      case 'b': getto(q.dato); break;
      case 'r': cambia_meta(); break;
      case 's': spara(); break;
      case 'e': usa(); break;
      default: return false;
    }
  }
  while (tempo_ < tempo && !s_.esito) passo(mano);
  return tempo_ == tempo;
}

std::string impronta(const Discesa& d) {
  const Spedizione& s = d.stato();
  std::string o;
  const auto n = [&](long v) { o += std::to_string(v); o += ','; };
  for (const int v : {s.piano, s.grotta, s.pos, s.dir, s.fotogrammi, s.muove, s.spara, s.attesa, s.immune, s.vita, s.fuoco, s.esito, static_cast<int>(s.armata), s.conto, s.uccise,
                      static_cast<int>(s.avviso), static_cast<int>(s.devia), s.segnale, s.giro, s.soccorsi, s.colpo, static_cast<int>(s.ultimo_breve), static_cast<int>(s.traccia.size()),
                      static_cast<int>(s.pista.size()), s.pista.empty() ? -1 : s.pista.front(), s.pista.empty() ? -1 : s.pista.back(), d.meta(), static_cast<int>(d.vicino())}) n(v);
  o += ';';
  for (const int k : s.kit) n(k);
  for (const auto& f : s.formiche) { n(f.pos); n(f.dir); n(f.sveglia); n(f.angolo); }
  if (s.guardia) { n(s.guardia->pos); n(s.guardia->fase); n(s.guardia->figura); }
  return o;
}

}  // namespace nucleo
