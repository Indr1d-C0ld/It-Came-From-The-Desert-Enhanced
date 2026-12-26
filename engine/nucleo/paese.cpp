// I trentotto di Lizard Breath: ognuno ha un progetto, un amico, un rivale, energie e umore. Decidono da soli dove andare, si aiutano,
// litigano, si evitano; il Doc può ascoltarli, dar loro una mano, custodire o tradire un segreto, portare un biglietto.
// Traduzione di town-core.js, confrontata passo per passo con il JavaScript.
#include <algorithm>

#include "nucleo/campagna.hpp"

namespace nucleo {
namespace {
using Numeri = std::vector<int>;
std::size_t u(int i) { return static_cast<std::size_t>(i); }
bool contiene(const Numeri& v, int x) { return std::find(v.begin(), v.end(), x) != v.end(); }
int entro(int n) { return std::clamp(n, -3, 3); }
constexpr int JACKIE = 5, ELMER = 11;

constexpr std::array<Profilo, ABITANTI> GENTE{{
    {{28, 33, 29}, 8, 7, 5, 2},   // 0 Dusty
    {{21, 31, 12}, 11, 21, 3, 4},   // 1 Louie
    {{32, 35, 22}, 18, 14, 2, 4},   // 2 Ken
    {{24, 26, 39}, 4, 12, 4, 2},   // 3 Biff
    {{26, 30, 13}, 3, 17, 1, 3},   // 4 Wells
    {{24, 20, 27}, 18, 6, 3, 2},   // 5 Jackie
    {{27, 25, 34}, 17, 7, 5, 1},   // 6 Billy Bob
    {{33, 20, 29}, 12, 0, 5, 2},   // 7 Bert Lamont
    {{33, 34, 28}, 0, 7, 3, 3},   // 8 Norma
    {{23, 18, 25}, 10, 4, 2, 1},   // 9 Ida
    {{29, 6, 24}, 9, 19, 4, 3},   // 10 Geez
    {{31, 21, 29}, 1, 14, 1, 3},   // 11 Elmer
    {{20, 29, 33}, 7, 3, 4, 1},   // 12 Buck
    {{20, 31, 7}, 12, 7, 2, 3},   // 13 Wilbur
    {{39, 31, 35}, 15, 2, 5, 4},   // 14 Ice
    {{39, 31, 32}, 14, 16, 2, 2},   // 15 Nick
    {{39, 29, 21}, 1, 14, 3, 2},   // 16 Eddie
    {{34, 35, 33}, 30, 7, 5, 1},   // 17 Festus Bartlett
    {{30, 26, 24}, 5, 17, 4, 4},   // 18 Judy
    {{25, 13, 34}, 26, 10, 2, 3},   // 19 Mac
    {{12, 1, 16}, 32, 17, 3, 4},   // 20 Henry
    {{22, 32, 21}, 2, 1, 2, 4},   // 21 Sgt. Price
    {{6, 7, 20}, 10, 19, 2, 4},   // 22 Clay Cook
    {{7, 6, 29}, 22, 24, 3, 2},   // 23 J.D.
    {{8, 30, 7}, 18, 23, 4, 3},   // 24 Ray McWilliams
    {{13, 14, 26}, 4, 26, 1, 2},   // 25 Cal Reed
    {{14, 15, 25}, 19, 27, 3, 1},   // 26 Roy Reed
    {{15, 13, 33}, 8, 25, 2, 3},   // 27 Lee Reed
    {{29, 31, 35}, 10, 29, 5, 2},   // 28 Pat O’Riordan
    {{29, 33, 39}, 7, 28, 5, 1},   // 29 Elroy
    {{34, 33, 32}, 8, 17, 2, 2},   // 30 Vera Cole
    {{1, 16, 12}, 20, 32, 1, 3},   // 31 Hank Moss
    {{2, 3, 12}, 21, 31, 3, 4},   // 32 Al Dixon
    {{4, 5, 16}, 31, 20, 1, 4},   // 33 Sol Vega
    {{24, 26, 6}, 3, 7, 2, 1},   // 34 Ben
    {{37, 24, 31}, 11, 21, 4, 3},   // 35 Dale
    {{39, 28, 33}, 0, 14, 5, 3},   // 36 Beverly
    {{17, 29, 20}, 28, 2, 3, 1},   // 37 Wiley Jeeter
}};
}  // namespace

const Profilo& profilo(int chi) { return GENTE[u(chi)]; }

std::uint32_t Campagna::mischia(std::uint32_t seme, int giorno, int chi, int k) {
  std::uint32_t n = seme + static_cast<std::uint32_t>(chi + 31) * 15731u + static_cast<std::uint32_t>(giorno) * 7919u + static_cast<std::uint32_t>(k) * 1579u;
  n = (n ^ (n >> 16)) * 0x7feb352du;
  n = (n ^ (n >> 15)) * 0x846ca68bu;
  return n ^ (n >> 16);
}

int Campagna::simpatia(int chi, int per) const {
  const auto& l = s_.gente[u(chi)].legami;
  const auto p = l.find(per);
  return entro((p == l.end() ? 0 : p->second) + (chi < 5 && per < 5 ? coppia(chi, per).intesa : 0));
}

void Campagna::lega(int chi, int a, int quanto) { int& v = s_.gente[u(chi)].legami[a]; v = entro(v + quanto); }
void Campagna::ricorda(int chi, Cosa cosa, int altro, int luogo) { s_.gente[u(chi)].diario.push_back({s_.giorno, cosa, altro, luogo}); }

// ---- La mattina: ognuno decide dove andare -------------------------------------------------------------------------

void Campagna::giornata_paese() {
  Bollettino& q = s_.contea.oggi;
  auto& gente = s_.gente;
  if ((episodi_ & ROGHI) && s_.roghi.empty()) prepara_roghi();
  if (gente.empty()) {
    gente.resize(ABITANTI);
    for (int i = 0; i < ABITANTI; ++i) {
      Abitante& r = gente[u(i)];
      r.legami = {{GENTE[u(i)].amico, 2}, {GENTE[u(i)].rivale, -2}};
      r.umore = static_cast<int>(sorte(i, 0) % 3) - 1;
      r.energia = 3 + static_cast<int>(sorte(i, 1) % 3);
      r.meta = 8 + static_cast<int>(sorte(i, 2) % 5);
    }
    if (episodi_ & PISTE) assegna_trame();
  }
  const auto pericolo = [&](int p) { return occupato(p) || q.chiuso == p; };
  const int fermo = ronda() ? ronda()->chi : -1;
  std::array<int, ABITANTI> casa{};
  for (int i = 0; i < ABITANTI; ++i) {
    if (i < 5) { casa[u(i)] = q.rotte[u(i)][0]; continue; }
    if (i == ELMER && s_.giorno == 8 && !s_.contea.elmer) { casa[u(i)] = 18; continue; }
    if (i == JACKIE && s_.giorno == 6) { casa[u(i)] = 20; continue; }
    Numeri liberi;
    for (const int p : GENTE[u(i)].luoghi) if (!pericolo(p)) liberi.push_back(p);
    casa[u(i)] = liberi.empty() ? 30 : sorte(i, 3) % 5 ? liberi.front() : liberi.back();
  }
  for (int i = 0; i < ABITANTI; ++i) {
    Abitante& r = gente[u(i)];
    const Profilo& a = GENTE[u(i)];
    const int da = casa[u(i)];
    const std::uint32_t n = sorte(i, 4);
    const int audace = episodi_ & PISTE ? r.trama.audace : a.audace, socievole = episodi_ & PISTE ? r.trama.socievole : a.socievole;
    int amico = -1, rivale = -1;                   // a pari simpatia: l'amico è il primo del registro, il rivale l'ultimo
    for (const auto& [j, v] : r.legami) {
      if (amico < 0 || simpatia(i, j) > simpatia(i, amico)) amico = j;
      if (rivale < 0 || simpatia(i, j) <= simpatia(i, rivale)) rivale = j;
    }
    r.umore += (r.umore < 0) - (r.umore > 0);
    int a_dove = a.luoghi[1 + n % 2];
    Intento intento = Intento::lavoro;
    if (r.energia <= 1) { intento = Intento::riposo; a_dove = da; }
    else if (pericolo(da) || pericolo(a_dove)) { intento = Intento::riparo; a_dove = pericolo(casa[u(amico)]) ? 30 : casa[u(amico)]; }
    else if (simpatia(i, rivale) < 0 && !pericolo(casa[u(rivale)]) && static_cast<int>(n % 11) < audace && r.umore < 2) { intento = Intento::scontro; a_dove = casa[u(rivale)]; }
    else if (simpatia(i, amico) > 0 && (r.umore < 0 || r.finito >= 0 || static_cast<int>(n % 7) < socievole)) { intento = Intento::visita; a_dove = casa[u(amico)]; }
    else if (simpatia(i, rivale) < 0 && a_dove == casa[u(rivale)]) { intento = Intento::evita; a_dove = da; }
    if (i < 5) {                                   // i contatti rispettano prima il servizio
      if (i != fermo && i != q.squadra && i != q.riserva && !contiene(q.luoghi, a_dove) && a_dove != q.chiuso && intento != Intento::lavoro) {
        q.rotte[u(i)][1] = a_dove;
        Tratta& t = s_.contea.tratte[u(i)];
        t.a = a_dove; t.arriva = t.parte + tragitto(t.da, a_dove);
      } else intento = i == fermo ? Intento::ronda : i == q.squadra || i == q.riserva ? Intento::radio : Intento::lavoro;
    }
    if (i == ELMER && s_.giorno == 8) { intento = Intento::bloccato; a_dove = 18; }
    if (i == JACKIE && s_.giorno == 6) { intento = Intento::riparo; a_dove = 20; }
    const int parte = 720 + 5 * static_cast<int>((n >> 10) % 37);
    if (i >= 5) r.tratta = {da, a_dove, parte, parte + tragitto(da, a_dove)};
    r.intento = intento; r.amico = amico; r.rivale = rivale;
  }
  if (episodi_ & PISTE) segui_trame();
  // Si va dove l'altro ha deciso di essere, tutti guardando la stessa fotografia
  std::array<int, ABITANTI> mete{};
  for (int i = 0; i < ABITANTI; ++i) mete[u(i)] = tratta(i).a;
  for (int i = 5; i < ABITANTI; ++i) {
    Abitante& r = gente[u(i)];
    if (r.intento != Intento::visita && r.intento != Intento::scontro) continue;
    const int a = mete[u(r.intento == Intento::visita ? r.amico : r.rivale)];
    if (pericolo(a) || (a == 18 && s_.giorno == 8)) continue;
    r.tratta.a = a; r.tratta.arriva = r.tratta.parte + tragitto(r.tratta.da, a);
  }
}

int Campagna::dove_abitante(int chi) const {
  if (chi < 5) return dove(chi);
  if (chi == ELMER && s_.giorno == 8 && s_.contea.elmer) return 31;
  if (chi == JACKIE && s_.giorno == 6 && s_.nettuno.trovata) return 24;
  const Tratta& t = s_.gente[u(chi)].tratta;
  return adesso() < t.parte ? t.da : adesso() >= t.arriva ? t.a : 0;
}

// Se la seconda chiamata resta scoperta, può muoversi chi è già sul posto
int Campagna::volontario(int luogo) const {
  const Bollettino& q = s_.contea.oggi;
  Numeri v;
  for (int i = 5; i < ABITANTI; ++i) {
    const Abitante& r = s_.gente[u(i)];
    const int meta = i == JACKIE && s_.giorno == 6 && s_.nettuno.trovata ? 24 : r.tratta.a;
    if (meta != luogo || r.tratta.arriva > q.scadenza * 60 || r.energia < 2 || r.intento == Intento::bloccato) continue;
    if (r.umore + r.confidenza + opinione(i) + GENTE[u(i)].audace + simpatia(i, q.squadra) + (r.finito >= 0) >= 4) v.push_back(i);
  }
  return v.empty() ? -1 : v[sorte(luogo, 9) % v.size()];
}

// ---- La sera: chi si trova nello stesso posto ----------------------------------------------------------------------

void Campagna::notte_paese() {
  const Bollettino& q = s_.contea.oggi;
  auto& gente = s_.gente;
  std::array<int, ABITANTI> posti{};
  for (int i = 0; i < ABITANTI; ++i) posti[u(i)] = dove_abitante(i);
  struct Atto { Cosa cosa; int con; };
  std::array<Atto, ABITANTI> atti{};
  for (int i = 0; i < ABITANTI; ++i) {             // prima tutti decidono, poi tutto accade
    const Abitante& r = gente[u(i)];
    const Profilo& a = GENTE[u(i)];
    const int posto = posti[u(i)];
    Atto& o = atti[u(i)];
    Numeri altri;
    for (int j = 0; j < ABITANTI; ++j) if (posto && j != i && posti[u(j)] == posto) altri.push_back(j);
    const int j = contiene(altri, r.rivale) && (r.intento == Intento::scontro || r.umore < 0) ? r.rivale
                  : contiene(altri, r.amico) && r.intento == Intento::visita ? r.amico : altri.empty() ? -1 : altri[sorte(i, 5) % altri.size()];
    const Ronda* w = ronda();
    if (q.locale == i) { o = {Cosa::soccorso, q.squadra}; continue; }
    if (posto && (occupato(posto) || posto == q.perso)) { o = {Cosa::fuga, -1}; continue; }
    if (r.energia <= 1 || r.intento == Intento::riposo) { o = {Cosa::riposo, -1}; continue; }
    if (i < 5 && (q.squadra == i || (w && w->chi == i && w->esito != ANNULLATA))) { o = {Cosa::servizio, -1}; continue; }
    if (j >= 0) {
      const int s = simpatia(i, j);
      if (s < 0) { o = {r.umore <= 0 || r.intento == Intento::scontro ? Cosa::scontro : Cosa::evita, j}; continue; }
      if (gente[u(j)].finito < 0 && (s > 0 || static_cast<int>(sorte(i, 6) % 9) < (episodi_ & CLIMA ? r.animo.cuore : a.socievole))) { o = {Cosa::aiuta, j}; continue; }
    }
    o = {r.finito >= 0 ? Cosa::riposo : Cosa::lavoro, -1};
  }
  for (int i = 0; i < ABITANTI; ++i) {
    Abitante& r = gente[u(i)];
    const auto [cosa, j] = atti[u(i)];
    const int posto = posti[u(i)];
    ricorda(i, cosa, j, posto);
    if (cosa == Cosa::aiuta) {
      Abitante& b = gente[u(j)];
      lega(i, j, 1); lega(j, i, 1);
      ++b.progresso; b.umore = entro(b.umore + 1);
      ricorda(j, Cosa::aiutato, i, posto);
    }
    if (cosa == Cosa::scontro) {
      Abitante& b = gente[u(j)];
      lega(i, j, -1); lega(j, i, -1);
      b.umore = entro(b.umore - 1);
      ricorda(j, Cosa::litigio, i, posto);
    }
    if (cosa == Cosa::soccorso) lega(i, j, 1);
    if (cosa == Cosa::lavoro) r.progresso += posto == GENTE[u(i)].luoghi[0] ? 2 : 1;
    const bool riposo = cosa == Cosa::riposo;
    r.energia = riposo ? 5 : std::max(0, r.energia - (cosa == Cosa::soccorso ? 2 : 1));
    r.umore = entro(r.umore + (cosa == Cosa::scontro || cosa == Cosa::fuga ? -2 : riposo || cosa == Cosa::aiuta || cosa == Cosa::soccorso ? 1 : 0));
  }
  if (episodi_ & PISTE) chiudi_trame(posti);
  for (int i = 0; i < ABITANTI; ++i) {
    Abitante& r = gente[u(i)];
    if (r.confidato >= 0 && !r.tradito && r.mantenuto < 0 && (s_.giorno > r.confidato || s_.giorno == GIORNI - 1)) {
      r.mantenuto = s_.giorno; r.umore = 3; ++r.confidenza;
      spendi(0);
      r.dono = s_.contea.ricambi < 6;
      s_.contea.ricambi += r.dono;
      ricorda(i, Cosa::parola, -1, posti[u(i)]);
      segna(Fatto::paese, {i, static_cast<int>(r.diario.size()) - 1});
    }
    if (r.progresso >= r.meta && r.finito < 0) {
      r.finito = s_.giorno; r.umore = 3;
      ricorda(i, Cosa::finito, -1, posti[u(i)]);
      if (i < 5) { int& f = s_.fiducia[u(i)]; f = std::min(4, f + 1); }
    }
  }
}

// ---- Incontri ------------------------------------------------------------------------------------------------------

bool Campagna::si_ferma(int chi, int minuti) const {
  if (!in_valle() || !s_.luogo || dove_abitante(chi) != s_.luogo || spesi() + minuti > TEMPO) return false;
  const Bollettino& q = s_.contea.oggi;
  const Tratta& t = tratta(chi);
  const int ora = adesso(), fine = ora + minuti;
  if (t.da != t.a && ora < t.parte && fine > t.parte) return false;
  if (chi == q.squadra && !q.arrivata && fine > q.arrivo * 60) return false;
  return !(chi == q.riserva && !q.finito && fine > q.scadenza * 60);
}

bool Campagna::lettera_per(int da) const {
  const Abitante& r = s_.gente[u(da)];
  return r.scritto >= 0 && !r.tradito && r.consegnato < 0 && s_.giorno <= r.scritto + 2;
}

std::vector<int> Campagna::mosse_gente(int i) const {
  Numeri v;
  if (!in_valle()) return v;
  const Abitante& r = s_.gente[u(i)];
  if (!r.tradito && si_ferma(i, 30)) {
    if (r.ascoltato != s_.giorno) v.push_back(ASCOLTA + i);
    if (r.finito < 0 && r.aiutato != s_.giorno && si_ferma(i, 60)) v.push_back(DAGLI_UNA_MANO + i);
    if (const int o = opinione(i); r.confidenza + (o > 0) - (o < 0) >= 2 && r.confidato < 0) v.push_back(SEGRETO + i);
  }
  if (r.confidato >= 0 && r.mantenuto < 0 && !r.tradito && si_ferma(r.conflitto, 30)) v.push_back(TRADISCI + i);
  if (lettera_per(i) && si_ferma(GENTE[u(i)].rivale, 30)) v.push_back(CONSEGNA + i);
  return v;
}

bool Campagna::gesto(int id) {
  const int i = id % 50;
  if (!(episodi_ & PAESE) || i >= ABITANTI || !contiene(mosse_gente(i), id)) return false;
  const int tipo = id - i, qui = s_.luogo, minuti = tipo == DAGLI_UNA_MANO ? 60 : 30;
  Abitante& r = s_.gente[u(i)];
  spendi(0);
  scorre(adesso() + minuti - 1);
  spendi(minuti);
  s_.registro.push_back(id);
  const auto fiducia = [&](int chi, int n) { if (chi < 5) { int& f = s_.fiducia[u(chi)]; f = n > 0 ? std::min(4, f + n) : std::max(0, f + n); } };
  int chi = i;                                     // di chi parla l'evento
  switch (tipo) {
    case ASCOLTA:
      r.ascoltato = s_.giorno;
      if (r.scritto < 0) r.scritto = s_.giorno;
      ++r.confidenza; r.umore = entro(r.umore + 1);
      ricorda(i, Cosa::ascolto, -1, qui);
      break;
    case DAGLI_UNA_MANO:
      if (episodi_ & VOCI) r.favori = std::min(2, r.favori + 1);
      r.aiutato = s_.giorno; r.scosso = -1; r.progresso += 2; ++r.confidenza;
      ricorda(i, Cosa::mano, -1, qui);
      break;
    case SEGRETO:
      r.confidato = s_.giorno; r.conflitto = GENTE[u(i)].rivale;
      fiducia(i, 1);
      ricorda(i, Cosa::segreto, -1, qui);
      break;
    case TRADISCI: {
      const int j = r.conflitto;
      r.tradito = true; r.confidenza = 0; r.umore = -3;
      lega(i, j, -3); lega(j, i, -2);
      s_.gente[u(j)].confidenza += 2;
      fiducia(i, -1); fiducia(j, 1);
      ricorda(j, Cosa::pettegolezzo, i, qui);
      ricorda(i, Cosa::tradito, j, qui);
      break;
    }
    default: {
      const int j = GENTE[u(i)].rivale;
      Abitante& b = s_.gente[u(j)];
      r.consegnato = s_.giorno; r.geloso = false;
      lega(i, j, 3); lega(j, i, 2);
      r.umore = entro(r.umore + 1); b.umore = entro(b.umore + 1);
      ++r.progresso; ++b.progresso;
      if (i < 5 && j < 5) { int& p = legame(i, j).intesa; p = std::min(2, p + 1); }
      ricorda(i, Cosa::spedito, j, qui);
      ricorda(j, Cosa::lettera, i, qui);
      chi = j;
    }
  }
  segna(Fatto::paese, {chi, static_cast<int>(s_.gente[u(chi)].diario.size()) - 1});
  scorre(adesso());
  return true;
}

}  // namespace nucleo
