// La valle libera: fra un appuntamento e l'altro il Doc ha cinque ore per turno, da spendere a minuti. Intanto KBUG manda squadre, i contatti
// viaggiano, una ronda prova a tenere la posizione e la colonia avanza. Traduzione di valley.js, kbug-core.js, journey.js, fuel.js, ronda.js
// e colony.js, confrontata passo per passo con il JavaScript.
#include <algorithm>
#include <iterator>
#include <cmath>

#include "nucleo/campagna.hpp"

namespace nucleo {
namespace {

using Numeri = std::vector<int>;
constexpr std::uint32_t AUREO = 0x9e3779b1u;
std::size_t u(int i) { return static_cast<std::size_t>(i); }
bool contiene(const Numeri& v, int x) { return std::find(v.begin(), v.end(), x) != v.end(); }
template <class F> Numeri filtra(const Numeri& v, F f) { Numeri o; std::copy_if(v.begin(), v.end(), std::back_inserter(o), f); return o; }

struct Sorte {
  std::uint32_t x;
  int scegli(const Numeri& v) {
    x = x * 1664525u + 1013904223u;
    return v[static_cast<std::size_t>((static_cast<std::uint64_t>(x) * v.size()) >> 32)];
  }
};

// Come Math.hypot di V8, che somma con la correzione di Kahan: sul bordo della zona rossa anche l'ultima cifra conta
double ipotenusa(double a, double b) {
  a = std::fabs(a); b = std::fabs(b);
  const double m = std::max(a, b);
  if (m == 0) return 0;
  double somma = 0, resto = 0;
  for (const double v : {a, b}) {
    const double q = v / m, d = q * q - resto, prima = somma + d;
    resto = (prima - somma) - d;
    somma = prima;
  }
  return std::sqrt(somma) * m;
}
int arrotonda(double v) { return static_cast<int>(std::floor(v + .5)); }       // come Math.round

// Gli obiettivi del calendario Amiga: luogo e livello, giorno per giorno
const std::array<std::vector<std::array<int, 2>>, GIORNI>& minacce() {
  static const std::array<std::vector<std::array<int, 2>>, GIORNI> M{{
      {{18, 10}, {7, 10}}, {{1, 10}, {18, 10}}, {{1, 15}, {6, 15}}, {{1, 25}}, {{1, 25}, {16, 15}},
      {{1, 25}, {6, 25}, {18, 25}}, {}, {}, {{1, 25}, {2, 15}, {6, 25}, {18, 25}, {20, 10}}, {{1, 25}, {2, 25}, {7, 15}, {20, 15}, {22, 25}},
      {{18, 25}}, {{1, 35}, {2, 35}, {8, 25}, {16, 25}, {12, 40}, {21, 25}}, {{1, 40}, {2, 40}, {14, 25}, {23, 25}, {24, 25}, {26, 25}},
      {{1, 40}, {2, 40}, {12, 40}, {14, 25}, {25, 25}}, {{1, 40}, {2, 40}, {28, 40}, {35, 75}}}};
  return M;
}

constexpr std::array<int, LUOGHI> LAVORI{-1, 0, 3, 4, 3, 4, 0, 0, 0, -1, -1, -1, 3, 2, 2, 2, 4, 4, 4, 4, 3, 6, 3, 4, 8, 2, 9, 1, 5, 4, 1, 3, 7, 4, 1, 1, 1, 1, 1, 4};

}  // namespace

int Campagna::lavoro(int luogo) const { return LAVORI[u(luogo)]; }

std::array<int, 2> Campagna::finestra_taniche(int giorno) {
  switch (giorno + 1) {
    case 10: case 11: return {10, 19};
    case 12: return {9, 19};
    case 14: return {11, 17};
    default: return {0, 0};
  }
}

int Campagna::spesi() const { return s_.contea.turno == s_.giorno * 24 + s_.ora ? s_.contea.spesi : 0; }
bool Campagna::in_valle() const { return (episodi_ & VALLE) && s_.fase == Fase::giornata && !s_.visita && !s_.notte && !ricoverato() && !interruzione(); }
bool Campagna::occupato(int luogo) const { return contiene(s_.contea.occupati, luogo); }
const Ronda* Campagna::ronda() const { return s_.contea.ronde.empty() || s_.contea.ronde.back().giorno != s_.giorno ? nullptr : &s_.contea.ronde.back(); }
const Colonna* Campagna::colonna() const { return s_.contea.colonne.empty() ? nullptr : &s_.contea.colonne.back(); }
bool Campagna::elmer_aperto() const { return s_.giorno != 3 && s_.giorno != 8 && s_.giorno != 12 && (s_.giorno < 8 || s_.contea.elmer); }

bool Campagna::aperto(int luogo, int minuto) const {
  const auto& p = orari_->posti[u(luogo)];
  const int da = p.apre * 60, a = p.chiude * 60;
  return da > a ? minuto >= da || minuto < a : minuto >= da && minuto < a;
}

std::array<int, 3> Campagna::depositi() const {
  const std::uint32_t x = (s_.seme + 71u * static_cast<std::uint32_t>(s_.atto() + 1)) * AUREO;
  std::array<int, 3> o{};
  for (std::size_t j = 0; j < 3; ++j) o[j] = visibili_[j * 12 + ((x >> (j * 8)) & 255) % 12];
  return o;
}

// ---- Un nuovo giorno -----------------------------------------------------------------------------------------------

void Campagna::giornata_valle() {
  Contea& c = s_.contea;
  const Bollettino prima = std::move(c.oggi);
  const bool primo = prima.squadra < 0;
  Bollettino b;
  b.chiuso = prima.perso;
  std::uint32_t x = s_.seme + 1 + static_cast<std::uint32_t>(s_.giorno + 17) * 2654435761u + static_cast<std::uint32_t>(c.aiuti * 311 + c.perse * 619);
  x = (x ^ (x >> 16)) * 0x7feb352du;
  x = (x ^ (x >> 15)) * 0x846ca68bu;
  Sorte d{x ^ (x >> 16)};

  Numeri turno;                                    // chi ha lavorato di più ha meno probabilità di partire
  for (int i = 0; i < 5; ++i) if (i != prima.squadra) turno.insert(turno.end(), u(std::max(1, 6 - c.uscite[u(i)])), i);
  b.squadra = d.scegli(turno);
  b.riserva = d.scegli(filtra({0, 1, 2, 3, 4}, [&](int i) { return i != b.squadra; }));
  for (const Coppia& q : s_.coppie) if (q.debitore >= 0 && q.debitore != b.squadra && (q.a == b.squadra || q.b == b.squadra)) { b.riserva = q.debitore; break; }   // chi deve un favore si offre
  Numeri zona;
  switch (s_.giorno) {
    case 3: zona = {1, 12, 16, 20}; break;
    case 7: zona = {13, 14, 15, 17, 18, 19}; break;
    case 9: zona = {7, 22}; break;
    case 11: zona = {21, 12, 8}; break;
    default: zona = {1, 2, 3, 4, 5, 6, 7, 8, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 25, 27, 28, 30, 31, 32, 35, 36, 37, 38, 39};
  }
  b.crisi = zona.size() < 10;
  zona = filtra(zona, [&](int i) { return i != b.chiuso; });
  const bool falla = !primo && !c.ronde.empty() && c.ronde.back().esito == CEDE;       // dove ieri ha ceduto la ronda, oggi c'è la prima chiamata
  b.luoghi.push_back(falla ? c.ronde.back().luogo : d.scegli(zona));
  if (zona.size() > 1 && (b.crisi || d.scegli({0, 1, 1}))) b.luoghi.push_back(d.scegli(filtra(zona, [&](int i) { return i != b.luoghi[0]; })));
  if (episodi_ & SCIA) for (std::size_t i = 0; i < s_.nastri.size(); ++i) {      // il nastro deciso ieri ha un seguito: è la seconda chiamata
    Nastro& f = s_.nastri[i];
    if (!f.modo || f.giorno != s_.giorno - 1) continue;
    static const std::array<Numeri, 3> SEGUITI{{{21, 31, 12, 22}, {27, 20, 28, 33}, {13, 14, 15, 25}}};
    int k = f.scelta + 2 * !f.giusta;
    while (SEGUITI[u(f.tipo)][u(k)] == b.luoghi[0] || SEGUITI[u(f.tipo)][u(k)] == b.chiuso) k = (k + 1) % 4;
    b.luoghi.resize(2);
    b.luoghi[1] = f.eco.luogo = SEGUITI[u(f.tipo)][u(k)];
    f.eco.giorno = s_.giorno;
    f.eco.radar = i == 2;
    b.eco = static_cast<int>(i);
    break;
  }
  b.arrivo = d.scegli({16, 17, 18});
  b.scadenza = d.scegli({19, 20});
  b.esiti.assign(b.luoghi.size(), Esito::attesa);

  Numeri recenti;                                  // fra le storie adatte al posto si preferisce quella sentita da più tempo
  for (const auto& g : c.storia) recenti.insert(recenti.end(), g.storie.begin(), g.storie.end());
  const auto ultima = [&](int n) { for (std::size_t i = recenti.size(); i--;) if (recenti[i] == n) return static_cast<int>(i); return -1; };
  for (const int i : b.luoghi) {
    const Numeri adatte = i <= 5 || i == 12 || i == 16 || i == 20 ? Numeri{0, 1, 2, 13, 14, 15, 16, 17} : i <= 8 ? Numeri{3, 4, 5, 18, 19, 20, 21, 22}
                          : (i >= 13 && i <= 19) || i == 25 ? Numeri{6, 7, 8, 23, 24, 25, 26, 27} : Numeri{9, 10, 11, 12, 28, 29, 30, 31, 32, 33, 34, 35};
    const Numeri libere = filtra(adatte, [&](int n) { return !contiene(b.storie, n); });
    int vecchia = ultima(libere[0]);
    for (const int n : libere) vecchia = std::min(vecchia, ultima(n));
    b.storie.push_back(d.scegli(filtra(libere, [&](int n) { return ultima(n) == vecchia; })));
    b.distretti.push_back(contiene({6, 7, 8, 17, 18, 19, 20}, i) ? 0 : contiene({13, 14, 15, 25}, i) ? 2 : 1);
  }
  static const std::array<Numeri, 5> TAPPE{{{28, 33, 32, 35, 26}, {21, 12, 31, 20, 22}, {32, 22, 35, 36, 37, 38}, {24, 27, 6, 7, 8}, {26, 30, 13, 14, 15}}};
  for (std::size_t chi = 0; chi < 5; ++chi) {
    const Numeri libere = filtra(TAPPE[chi], [&](int i) { return i != b.chiuso && !contiene(b.luoghi, i); });
    const Numeri nuove = filtra(libere, [&](int i) { return primo || i != prima.rotte[chi][1]; });
    b.rotte[chi][0] = d.scegli(nuove.empty() ? libere : nuove);
    b.rotte[chi][1] = libere.size() == 1 ? b.rotte[chi][0] : d.scegli(filtra(libere, [&](int i) { return i != b.rotte[chi][0]; }));
  }
  c.oggi = std::move(b);
  if (episodi_ & MARCIA) { nuova_colonna(); nuova_ronda(); }
  prepara_strade();
  if (episodi_ & PAESE) giornata_paese();
  if (episodi_ & OMBRE) giornata_ombre();
  if (episodi_ & EREDITA) giornata_lasciti();
  if (episodi_ & CLIMA) giornata_clima();
  if (episodi_ & NOTTURNE) risveglio();
  if (episodi_ & NASTRI) nuovo_nastro();
  if (episodi_ & SCIA) for (int i = 0; i < static_cast<int>(s_.nastri.size()); ++i) if (s_.nastri[u(i)].eco.giorno >= 0) spendi_eco(i, 540);
}

// Ogni mattina una colonna parte dalla tana o da un luogo occupato
void Campagna::nuova_colonna() {
  Contea& c = s_.contea;
  if (!c.tana) c.tana = bocche()[s_.seme % 4];
  Numeri basi{c.tana};
  basi.insert(basi.end(), c.occupati.begin(), c.occupati.end());
  const int g = s_.giorno, presi = static_cast<int>(c.occupati.size());
  const auto piano = static_cast<int>((s_.seme + u(g / 3) + c.occupati.size()) % 3);
  static const std::array<Numeri, 3> MIRE{{{1, 2, 3, 4, 5, 12, 16, 20, 22}, {6, 7, 8, 13, 14, 15, 25}, {21, 26, 28, 30, 31, 32, 35, 36, 37, 38}}};
  Colonna meglio, esca;
  int punti = 0, stimolo = 0, stimolo_esca = 0;
  for (const int p : visibili_) {
    if (contiene(basi, p) || c.oggi.chiuso == p || contiene(c.oggi.luoghi, p) || c.sicuro[u(p)] > g) continue;
    int da = basi[0];
    for (const int b : basi) if (orari_->minuti[u(b)][u(p)] < orari_->minuti[u(da)][u(p)]) da = b;
    const int minuti = orari_->minuti[u(da)][u(p)];
    int spinta = 0;
    for (const auto& [l, n] : minacce()[u(g)]) if (l == p) { spinta = n; break; }
    const int rumore = static_cast<int>(((s_.seme + 17u * static_cast<std::uint32_t>(g) + 103u * static_cast<std::uint32_t>(p)) * AUREO >> 24) % 46);
    const int voto = rumore - minuti + (spinta ? 65 : 0) + (contiene(MIRE[u(piano)], p) ? 55 : 0) + (da != c.tana ? 25 : 0);
    const Colonna w{g, da, p, minuti, 0, piano};
    if (!meglio.a || voto > punti) { meglio = w; punti = voto; stimolo = spinta; }
    if (p == c.esca) { esca = w; stimolo_esca = spinta; }
  }
  const bool attirata = esca.a, sperata = c.esca;
  if (attirata) { meglio = esca; stimolo = stimolo_esca; }
  meglio.livello = std::min(40, (stimolo ? stimolo : 10 + s_.atto() * 5) + std::min(15, 5 * presi));
  meglio.esca = attirata;
  meglio.mancata = sperata && !attirata;
  c.esca = 0;
  c.colonne.push_back(meglio);
}

// Chi è libero e gode di più fiducia cambia il pomeriggio per difendere il bersaglio
void Campagna::nuova_ronda() {
  Contea& c = s_.contea;
  const Colonna& w = c.colonne.back();
  const auto vinte = [&](int i) { return static_cast<int>(std::count_if(c.ronde.begin(), c.ronde.end(), [&](const Ronda& r) { return r.chi == i && r.esito == TIENE; })); };
  const auto voto = [&](int i) { return s_.fiducia[u(i)] + vinte(i) - (!c.ronde.empty() && c.ronde.back().chi == i ? 5 : 0); };
  const std::uint64_t r = (s_.seme + 73u * static_cast<std::uint32_t>(s_.giorno) + 1) * 2654435761u;
  int chi = -1;
  for (int i = 0; i < 5; ++i) {
    if (i == c.oggi.squadra || i == c.oggi.riserva || i == s_.turno().contatto) continue;
    if (chi < 0 || voto(i) > voto(chi) || (voto(i) == voto(chi) && (r + u(i)) % 5 < (r + u(chi)) % 5)) chi = i;
  }
  auto& rotta = c.oggi.rotte[u(chi)];
  const int sconto = s_.giorno < 5 ? w.livello / 2 : s_.giorno < 10 ? w.livello / 3 : 0;
  const int forza = 4 + static_cast<int>((r >> 9) % 6) + 2 * s_.fiducia[u(chi)] + std::min(6, vinte(chi) * 2);
  c.ronde.push_back({s_.giorno, chi, w.a, w.livello, w.livello - sconto, forza, rotta[1]});
  rotta[1] = w.a;
}

void Campagna::prepara_strade() {
  Contea& c = s_.contea;
  const Bollettino& b = c.oggi;
  int luogo = b.chiuso;
  if (!luogo) for (const int i : b.luoghi) if (i < 23 || i == 39) { luogo = i; break; }
  if (!luogo) luogo = std::array{6, 12, 15, 21, 22}[u(b.squadra)];
  const auto &p = orari_->posti[u(luogo)], &casa = orari_->posti[24];
  const std::uint32_t r = (s_.seme + 47u * static_cast<std::uint32_t>(s_.giorno) + static_cast<std::uint32_t>(b.squadra) + 1) * 2654435761u;
  const double f = .45 + ((r >> 12) % 4) / 10.;
  c.intralcio = {arrotonda(casa.x + (p.x - casa.x) * f), arrotonda(casa.y + (p.y - casa.y) * f), 24 + static_cast<int>(r % 13),
                 b.chiuso ? 3 : s_.giorno == 7 ? 2 : static_cast<int>((r >> 8) % 3), b.chiuso ? 60 : 30 + static_cast<int>(r % 3) * 10, luogo};
  ricalcola();
  for (int i = 0; i < 5; ++i) {
    const auto& [da, a] = b.rotte[u(i)];
    const int parte = 660 + 5 * static_cast<int>((r >> (i * 5)) % 25);
    c.tratte[u(i)] = {da, a, parte, parte + tragitto(da, a)};
  }
}

// Le strade di oggi: da 25 minuti in su, chi attraversa la zona rossa perde tempo
void Campagna::ricalcola() {
  const Intralcio& w = s_.contea.intralcio;
  for (const int a : visibili_) for (const int b : visibili_) {
    int t = a == b ? 0 : orari_->minuti[u(a)][u(b)];
    if (t >= 25) {
      const auto &p = orari_->posti[u(a)], &q = orari_->posti[u(b)];
      const double dx = q.x - p.x, dy = q.y - p.y, lungo = dx * dx + dy * dy;
      const double r = std::clamp(((w.x - p.x) * dx + (w.y - p.y) * dy) / (lungo != 0 ? lungo : 1), 0., 1.);
      if (ipotenusa(w.x - p.x - r * dx, w.y - p.y - r * dy) <= w.raggio) t += w.ritardo;
    }
    tempi_[u(a)][u(b)] = t;
  }
}

Percorso Campagna::percorso(int a) const {
  const int da = s_.luogo;
  Percorso p{tragitto(da, a), tragitto(da, a), 0};
  for (const int k : visibili_) {
    if (k == da || k == a || k == s_.contea.oggi.chiuso) continue;
    if (const int t = tragitto(da, k) + tragitto(k, a); t < p.minuti) { p.minuti = t; p.via = k; }
  }
  return p;
}

int Campagna::dove(int chi) const {
  const Bollettino& b = s_.contea.oggi;
  if (b.arrivata) for (std::size_t i = 0; i < b.esiti.size(); ++i)
    if ((chi == b.squadra && b.esiti[i] == Esito::squadra) || (chi == b.riserva && b.esiti[i] == Esito::riserva)) return b.luoghi[i];
  const Tratta& t = s_.contea.tratte[u(chi)];
  return adesso() < t.parte ? t.da : adesso() >= t.arriva ? t.a : 0;
}

// ---- Che cosa si può fare ------------------------------------------------------------------------------------------

std::vector<int> Campagna::azioni() const {
  Numeri v;
  if (!in_valle()) return v;
  const Contea& c = s_.contea;
  const Bollettino& b = c.oggi;
  const int qui = s_.luogo, resta = TEMPO - spesi(), ora = adesso(), atto = s_.atto();
  const bool una = b.precedenza ? b.esiti.back() != Esito::attesa : b.esiti[0] != Esito::attesa;
  const int prima = una ? 1 - b.precedenza : b.precedenza;                         // dove va la squadra
  const bool devia = !b.finito && !b.arrivata && !b.precedenza && b.luoghi.size() == 2 && std::all_of(b.esiti.begin(), b.esiti.end(), [](Esito e) { return e == Esito::attesa; }) && ora < b.arrivo * 60;
  if (resta > 0) {
    for (const int l : visibili_) if (l != qui && tragitto(qui, l) <= resta) v.push_back(VAI + l);
    if (resta < 60) { if (devia) v.push_back(DEVIA); }
    else {
      if (!occupato(qui) && (qui != 31 || elmer_aperto()) && b.chiuso != qui && !inagibile(qui) && aperto(qui, ora) && !contiene(c.usati, atto * 100 + qui)) {
        const int k = LAVORI[u(qui)];
        if (resta >= 120 && (k < 3 ? s_.distretti[u(k)] < 4 : k == 3 ? s_.cariche < 4 : k == 4 ? !contiene(s_.indizi[u(atto)], s_.turno().indizio) : s_.fiducia[u(k - 5)] < 4)) v.push_back(LAVORA);
        if (c.ricambi < 6) v.push_back(FRUGA);
      }
      if (c.ricambi >= 2) {
        if (c.base != qui) v.push_back(BASE);
        if (s_.cariche < 4) v.push_back(PREPARA);
        for (int i = 0; i < 3; ++i) if (s_.distretti[u(i)] < 4) v.push_back(RINFORZA + i);
      }
      if (b.incontrato < 0) for (int i = 0; i < 5; ++i) if (dove(i) == qui && s_.fiducia[u(i)] < 4 && aperto(qui, ora)) v.push_back(COLLABORA + i);
      if (devia) v.push_back(DEVIA);
      if (const auto q = std::find(b.luoghi.begin(), b.luoghi.end(), qui); !b.finito && q != b.luoghi.end()) {
        const auto i = static_cast<int>(q - b.luoghi.begin());
        if (b.esiti[u(i)] == Esito::attesa && ora + 60 <= b.scadenza * 60 && (b.arrivata || prima != i || ora + 60 <= b.arrivo * 60)) v.push_back(INTERVIENI);
      }
      v.push_back(ASPETTA_ORA);
    }
  }
  if (resta >= 5) {
    v.push_back(ASPETTA_POCO);
    if (qui == 18 && s_.giorno == 8 && !c.elmer && resta >= 60 && ora <= 1020) v.push_back(SALVA_ELMER);
    if (qui == 31 && elmer_aperto() && !c.intralcio.sgombro && resta >= 30 && (c.elmer || c.ricambi > 0)) v.push_back(SGOMBRA);
    if (b.incontrato < 0) for (int i = 0; i < 5; ++i) {
      const Tratta& t = c.tratte[u(i)];
      if (t.da == qui && t.da != t.a && ora < t.parte && s_.fiducia[u(i)] < 4 && tragitto(t.da, t.a) <= resta) v.push_back(ACCOMPAGNA + i);
    }
  }
  if ((episodi_ & RISERVA) && resta >= 30) {
    const auto [da, a] = finestra_taniche(s_.giorno);
    const auto g = std::find(LUOGO_DISTRETTO.begin(), LUOGO_DISTRETTO.end(), qui);
    if (qui == 31 && c.elmer && a && !contiene(c.ritiri, s_.giorno + 1) && ora >= da * 60 && ora + 30 <= a * 60) v.push_back(TANICA);
    else if (g != LUOGO_DISTRETTO.end() && c.taniche && s_.distretti[static_cast<std::size_t>(g - LUOGO_DISTRETTO.begin())] < 4) v.push_back(GENERATORE + static_cast<int>(g - LUOGO_DISTRETTO.begin()));
  }
  if (const Ronda* r = ronda(); r && !r->esito && ora < 1080) {
    if (!r->carica && s_.cariche && r->forza < r->serve) v.push_back(RONDA_CARICA);
    if (!r->muro && r->forza < r->serve && qui == r->luogo && resta >= 60 && ora <= 1020) v.push_back(RONDA_MURO);
    const Tratta& t = c.tratte[u(r->chi)];
    if (!r->carica && !r->muro && t.da != t.a && ora < t.parte) v.push_back(RONDA_ANNULLA);
  }
  if (const Colonna* w = colonna()) {
    if (occupato(qui)) { if (resta >= 120) v.push_back(LIBERA); }
    else if (s_.giorno != 14 && resta >= 30 && !c.esca && qui != c.tana && qui != w->a && !contiene(b.luoghi, qui) && c.sicuro[u(qui)] <= s_.giorno + 1) v.push_back(ESCA);
  }
  return v;
}

// ---- Il tempo passa per tutti --------------------------------------------------------------------------------------

void Campagna::scorre(int minuto) {
  Contea& c = s_.contea;
  Bollettino& b = c.oggi;
  if (b.finito) return;
  const auto segna_alle = [&](int m, Fatto f, Numeri dati) { s_.eventi.push_back({s_.giorno, m, f, std::move(dati)}); };
  if (minuto >= b.arrivo * 60 && !b.arrivata) {
    b.arrivata = true;
    int i = b.precedenza;
    if (b.esiti[u(i)] != Esito::attesa) {
      const auto q = std::find(b.esiti.begin(), b.esiti.end(), Esito::attesa);
      i = q == b.esiti.end() ? -1 : static_cast<int>(q - b.esiti.begin());
    }
    if (i >= 0) {
      b.esiti[u(i)] = Esito::squadra;
      ++c.uscite[u(b.squadra)];
      segna_alle(b.arrivo * 60, Fatto::radio, {2, b.luoghi[u(i)], b.squadra});
    } else segna_alle(b.arrivo * 60, Fatto::radio, {5, 0, b.squadra});
  }
  if (b.arrivata) ascolta_eco(b.arrivo * 60);
  if (!c.ronde.empty() && c.ronde.back().giorno == s_.giorno && minuto >= 1080) {
    Ronda& r = c.ronde.back();
    Colonna& w = c.colonne.back();
    if (!r.esito) {
      r.esito = (c.tratte[u(r.chi)].arriva <= 1080 ? r.forza : r.muro ? 20 : 0) >= r.serve ? TIENE : CEDE;
      segna_alle(1080, Fatto::ronda, {r.chi, r.luogo, r.esito});
    }
    if (!w.esito) {
      w.esito = r.esito == TIENE ? TIENE : CEDE;
      if (w.esito == TIENE) c.sicuro[u(w.a)] = s_.giorno + 3;
      else c.occupati.push_back(w.a);
      segna_alle(1080, Fatto::colonia, {w.a, w.esito});
    }
  }
  if (minuto < b.scadenza * 60) return;
  b.finito = true;
  for (std::size_t i = 0; i < b.luoghi.size(); ++i) {
    if (b.esiti[i] != Esito::attesa) continue;
    const int costo = costo_riserva(b.riserva);
    if (int& f = s_.fiducia[u(b.riserva)]; f >= costo) {
      b.esiti[i] = Esito::riserva;
      ++c.riserve;
      if (costo) --f; else b.saldato = true;
      if (costo) segna_alle(b.scadenza * 60, Fatto::radio, {3, b.luoghi[i], b.riserva});
    } else if ((episodi_ & PAESE) && (b.locale = volontario(b.luoghi[i])) >= 0) {
      b.esiti[i] = Esito::vicino;
      ++c.riserve;
      segna_alle(b.scadenza * 60, Fatto::vicino, {b.locale, b.luoghi[i]});
    } else {
      b.esiti[i] = Esito::perso;
      b.perso = b.luoghi[i];
      ++c.perse;
      int& zona = s_.distretti[u(b.distretti[i])];
      const int colpo = b.crisi && zona > 0;
      zona -= colpo;
      segna_alle(b.scadenza * 60, Fatto::radio, {4, b.luoghi[i], b.distretti[i], colpo});
    }
  }
  ascolta_eco(b.scadenza * 60);
  if (episodi_ & LEGAMI) bilancio();
  c.storia.push_back({b.luoghi, b.storie, b.esiti, b.squadra});
}

// ---- Le mosse ------------------------------------------------------------------------------------------------------

// Apre lo zaino alla prima mossa, e il turno alla prima mossa del turno
void Campagna::spendi(int minuti) {
  Contea& c = s_.contea;
  if (!c.partito) { c.partito = true; c.visti = {s_.luogo}; }
  if (const int t = s_.giorno * 24 + s_.ora; c.turno != t) { c.turno = t; c.spesi = 0; }
  c.spesi += minuti;
}

bool Campagna::agisci(int id) {
  Contea& c = s_.contea;
  Bollettino& b = c.oggi;
  const int atto = s_.atto(), qui = s_.luogo;
  if (id == RIAGGANCIA) {                          // il filo si chiude qui, senza patto e senza ritorno
    if (ricoverato() || !filo_aperto()) return false;
    Filo& q = s_.fili[u(atto)];
    if (q.via < 0) q.via = 2;
    q.risposta = 2;
    segna(Fatto::valle, {id, q.chi});
    s_.registro.push_back(id);
    return true;
  }
  if (id == SPEGNI) {
    if (ricoverato() || !interruzione()) return false;
    s_.tagli.push_back({bobina(), 2});
    s_.giorni[u(atto * 5 + 3)].delta = 0;
    segna(Fatto::valle, {id});
    s_.registro.push_back(id);
    return true;
  }
  if (!in_valle() || id == VAI_VIA) return false;
  if (id < VAI_VIA && !contiene(azioni(), id)) return false;

  if (id == DEVIA) {
    b.precedenza = 1;
    s_.registro.push_back(id);
    segna(Fatto::radio, {0, b.luoghi[1], b.squadra});
    return true;
  }
  const auto visto = [&](int l) { if (!contiene(c.visti, l)) c.visti.push_back(l); };

  // le strade
  if (id == ASPETTA_POCO || (id >= ACCOMPAGNA && id <= SGOMBRA) || id > VAI_VIA) {
    int meta = qui, via = 0, minuti = id == SALVA_ELMER ? 60 : id == SGOMBRA ? 30 : 5;
    const bool insieme = id >= ACCOMPAGNA && id < ACCOMPAGNA + 5;
    if (id > VAI_VIA) {
      meta = id - VAI_VIA;
      if (!orari_->posti[u(meta)].visibile) return false;
      const Percorso p = percorso(meta);
      if (!p.via || p.minuti > TEMPO - spesi()) return false;
      via = p.via; minuti = p.minuti;
    } else if (insieme) { meta = c.tratte[u(id - ACCOMPAGNA)].a; minuti = tragitto(qui, meta); }
    const int parte = adesso(), arriva = parte + minuti;
    spendi(0);
    if (insieme) {
      Tratta& t = c.tratte[u(id - ACCOMPAGNA)];
      t.parte = parte; t.arriva = arriva;
      b.incontrato = id - ACCOMPAGNA;
    }
    scorre(arriva - 1);
    s_.luogo = meta;
    if (via) visto(via);
    visto(meta);
    spendi(minuti);
    s_.registro.push_back(id);
    if (id == SALVA_ELMER) c.elmer = true;
    if (id == SGOMBRA) {
      if (!c.elmer) --c.ricambi;
      c.intralcio.ritardo = 0; c.intralcio.sgombro = true;
      ricalcola();
      for (Tratta& t : c.tratte) if (t.parte >= adesso()) t.arriva = t.parte + tragitto(t.da, t.a);
    }
    if (insieme) ++s_.fiducia[u(id - ACCOMPAGNA)];
    segna(Fatto::strada, {id, meta, via, minuti});
    scorre(arriva);
    return true;
  }

  // la ronda e la colonia
  if (id == RONDA_CARICA || id == RONDA_ANNULLA || id == RONDA_MURO) {
    Ronda& r = c.ronde.back();
    s_.registro.push_back(id);
    if (id == RONDA_CARICA) { --s_.cariche; r.carica = true; r.forza += 15; }
    else if (id == RONDA_MURO) { scorre(adesso() + 59); spendi(60); r.muro = true; r.forza += 20; }
    else {
      Tratta& t = c.tratte[u(r.chi)];
      t.a = b.rotte[u(r.chi)][1] = r.prima;
      t.arriva = t.parte + tragitto(t.da, t.a);
      r.esito = ANNULLATA;
    }
    segna(Fatto::ronda, {r.chi, r.luogo, id});
    scorre(adesso());
    return true;
  }
  if (id == LIBERA || id == ESCA) {
    const int minuti = id == LIBERA ? 120 : 30;
    scorre(adesso() + minuti - 1);
    spendi(minuti);
    if (id == LIBERA) {
      c.occupati.erase(std::find(c.occupati.begin(), c.occupati.end(), qui));
      c.sicuro[u(qui)] = s_.giorno + 3;
      if (Colonna& w = c.colonne.back(); qui == w.da && !w.esito) {               // tagliati i rifornimenti
        w.tagliata = true;
        c.ronde.back().serve = std::max(1, c.ronde.back().serve - 5);
      }
    } else c.esca = qui;
    s_.registro.push_back(id);
    segna(Fatto::colonia, {qui, id});
    scorre(adesso());
    return true;
  }

  // Elmer e i generatori
  if (id >= TANICA && id < GENERATORE + 3) {
    scorre(adesso() + 29);
    int quanto = 50;
    if (id == TANICA) { c.ritiri.push_back(s_.giorno + 1); ++c.taniche; }
    else { int& zona = s_.distretti[u(id - GENERATORE)]; quanto = std::min(2, 4 - zona); zona += quanto; --c.taniche; }
    s_.registro.push_back(id);
    spendi(30);
    segna(Fatto::benzina, {id, quanto});
    scorre(adesso());
    return true;
  }

  // il lavoro sul posto
  const int minuti = id < LAVORA ? tragitto(qui, id - VAI) : id == LAVORA ? 120 : 60;
  spendi(0);
  scorre(adesso() + minuti - 1);
  int quanto = 0;
  if (id < LAVORA) { s_.luogo = id - VAI; visto(s_.luogo); }
  else if (id == FRUGA) {
    c.usati.push_back(atto * 100 + qui);
    const auto d = depositi();
    quanto = std::min(6 - c.ricambi, std::find(d.begin(), d.end(), qui) != d.end() ? 2 : 1);
    c.ricambi += quanto;
  } else if (id == LAVORA) {
    c.usati.push_back(atto * 100 + qui);
    const int k = LAVORI[u(qui)];
    if (k < 3) ++s_.distretti[u(k)];
    else if (k == 3) ++s_.cariche;
    else if (k == 4) { quanto = s_.turno().indizio; s_.indizi[u(atto)].push_back(quanto); }
    else ++s_.fiducia[u(k - 5)];
  } else if (id >= BASE && id < RINFORZA + 3) {
    c.ricambi -= 2;
    if (id == BASE) c.base = qui;
    else if (id == PREPARA) ++s_.cariche;
    else ++s_.distretti[u(id - RINFORZA)];
  }
  spendi(minuti);
  s_.registro.push_back(id);
  if (id >= COLLABORA && id < COLLABORA + 5) {
    const int chi = id - COLLABORA;
    b.incontrato = chi;
    ++s_.fiducia[u(chi)];
    segna(Fatto::radio, {6, qui, chi});
  } else if (id == INTERVIENI) {
    b.esiti[static_cast<std::size_t>(std::find(b.luoghi.begin(), b.luoghi.end(), qui) - b.luoghi.begin())] = Esito::tu;
    ++c.aiuti;
    int& f = s_.fiducia[u(b.squadra)];
    const int guadagno = f < 4;
    f += guadagno;
    segna(Fatto::radio, {1, qui, b.squadra, guadagno});
    ascolta_eco(adesso());
  } else segna(Fatto::valle, {id, s_.luogo, quanto, atto});
  scorre(adesso());
  return true;
}

}  // namespace nucleo
