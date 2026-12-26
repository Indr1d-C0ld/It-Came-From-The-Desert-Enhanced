// Le sere e le carte: si va a trovare qualcuno dopo le 21 (037), da ogni visita nasce un fascicolo con una foto, una lettera e un alibi da
// verificare (038), e tre volte in quindici giorni sparisce il carico della ronda, con un testimone che forse protegge qualcuno (039).
// Traduzione di rooms037.js, case038.js e shadows039.js, confrontata passo per passo con il JavaScript.
#include <algorithm>

#include "nucleo/campagna.hpp"

namespace nucleo {
namespace {
using Numeri = std::vector<int>;
std::size_t u(int i) { return static_cast<std::size_t>(i); }
bool contiene(const Numeri& v, int x) { return std::find(v.begin(), v.end(), x) != v.end(); }
int entro(int n) { return std::clamp(n, -3, 3); }
constexpr int STAR = 33, LABORATORIO = 26, ELMER = 11;

const std::vector<Numeri> FAMIGLIE{{5, 6}, {25, 26, 27}};
const std::vector<Numeri> LAVORO{{0, 29}, {1, 16}, {2, 21}, {3, 4}, {7, 8}, {9, 12}, {10, 37}, {11, 35}, {12, 13}, {14, 15, 16}, {17, 30}, {18, 19}, {20, 25}, {22, 23, 24}, {28, 29}, {31, 32, 33}, {34, 4}, {36, 8}};
constexpr std::array<std::array<int, 2>, 4> FIAMME{{{1, 36}, {7, 30}, {28, 29}, {18, 35}}};
}  // namespace

// ---- I cerchi: famiglie, colleghi, e una vecchia fiamma per pellicola ----------------------------------------------

std::vector<Numeri> Campagna::cerchi(int tipo) const {
  if (tipo == 0) return FAMIGLIE;
  if (tipo == 1) return LAVORO;
  const auto& f = FIAMME[mischia(s_.seme, 0, 0, 924) % 4];
  return {{f[0], f[1]}};
}

std::vector<Vicino> Campagna::cerchia(int chi) const {
  std::vector<Vicino> v;
  for (int k = 0; k < 3; ++k) for (const Numeri& g : cerchi(k)) if (contiene(g, chi)) for (const int j : g) if (j != chi) v.push_back({j, k});
  return v;
}

void Campagna::notte_cerchi() {
  std::array<int, ABITANTI> posti{};
  std::array<bool, ABITANTI> scosso{};
  for (int i = 0; i < ABITANTI; ++i) {
    posti[u(i)] = dove_abitante(i);
    for (const Memoria& m : s_.gente[u(i)].diario) if (m.giorno == s_.giorno && (m.cosa == Cosa::perso || m.cosa == Cosa::fuga || m.cosa == Cosa::fuliggine || m.cosa == Cosa::pensiero)) scosso[u(i)] = true;
  }
  const auto servizio = [&](int i) { const Intento k = s_.gente[u(i)].intento; return k == Intento::radio || k == Intento::ronda; };
  std::vector<std::pair<int, int>> chiamate;
  for (int i = 0; i < ABITANTI; ++i) {
    Abitante& r = s_.gente[u(i)];
    if (scosso[u(i)]) r.scosso = s_.giorno;
    if (r.scosso >= 0 && s_.giorno > r.scosso) r.umore = entro(r.umore - 1);
    if (scosso[u(i)] || r.energia < 2 || servizio(i) || r.intento == Intento::bloccato) continue;
    for (const auto& [j, tipo] : cerchia(i)) if (scosso[u(j)] && simpatia(i, j) >= 0) { chiamate.emplace_back(i, j); break; }
  }
  for (const auto& [i, j] : chiamate) {            // chi sta bene telefona; per vedersi di persona bisogna essere nello stesso posto
    Abitante& b = s_.gente[u(j)];
    --s_.gente[u(i)].energia; b.umore = entro(b.umore + 1);
    lega(j, i, 1);
    ricorda(i, Cosa::telefonata, j, posti[u(i)]);
    ricorda(j, Cosa::conforto, i, posti[u(j)]);
  }
  const Numeri f = cerchi(2).front();
  if (!posti[u(f[0])] || posti[u(f[0])] != posti[u(f[1])]) return;
  for (const int i : f) if (scosso[u(i)] || (s_.invito && s_.invito->chi == i) || s_.gente[u(i)].energia < 1 || servizio(i)) return;
  for (const auto& [i, j] : {std::pair{f[0], f[1]}, std::pair{f[1], f[0]}}) {
    const bool gelo = simpatia(i, j) < 0;
    ricorda(i, gelo ? Cosa::gelo : Cosa::appuntamento, j, posti[u(i)]);
    lega(i, j, gelo ? -1 : 1);
  }
}

// ---- Le visite serali ----------------------------------------------------------------------------------------------

bool Campagna::invitabile(int i) const {
  const Abitante& r = s_.gente[u(i)];
  return !s_.invito && !s_.visita && ((episodi_ & CLIMA) || r.casa.giorno < 0) && !r.tradito && r.confidenza > 0 && si_ferma(i, 30);
}

bool Campagna::invita(int i) {
  if (i >= static_cast<int>(s_.gente.size()) || !invitabile(i)) return false;
  const int fine = adesso() + 30;
  scorre(fine - 1);
  spendi(30);
  s_.invito = Invito{i, s_.luogo};
  s_.registro.push_back(INVITA + i);
  ricorda(i, Cosa::invito, -1, s_.luogo);
  segna(Fatto::casa, {i, static_cast<int>(s_.gente[u(i)].diario.size()) - 1});
  scorre(fine);
  return true;
}

bool Campagna::apri_visita() {
  const auto [i, luogo] = *s_.invito;
  Abitante& r = s_.gente[u(i)];
  s_.invito.reset();
  if (r.tradito || std::any_of(r.diario.begin(), r.diario.end(), [&](const Memoria& m) { return m.giorno == s_.giorno && (m.cosa == Cosa::fuga || m.cosa == Cosa::perso); })) {
    ricorda(i, Cosa::disdetta, -1, luogo);
    segna(Fatto::paese, {i, static_cast<int>(r.diario.size()) - 1});
    return false;
  }
  const int j = r.trama.compagno, qui = dove_abitante(i);
  s_.visita = Visita{i, luogo, {}, qui == dove_abitante(j) && simpatia(i, j) > 0 && simpatia(j, i) >= 0 && s_.gente[u(j)].energia >= 2 && !occupato(qui)};
  return true;
}

bool Campagna::serata(int id) {
  if (id < GUARDA || id > (episodi_ & CLIMA ? ANCORA : SALUTA)) return false;
  Visita& v = *s_.visita;
  if (id == ANCORA) {
    Abitante& r = s_.gente[u(v.chi)];
    if (r.casa.giorno < 0 || v.ancora || v.viste.size() >= 2) return false;
    s_.registro.push_back(id);
    v.ancora = true;
    r.animo.tensione = std::max(0, r.animo.tensione - 2);
    r.umore = entro(r.umore + 1);
    ricorda(v.chi, Cosa::seduto, -1, v.luogo);
    return true;
  }
  const int k = id - GUARDA, i = v.chi, luogo = v.luogo;
  Abitante& r = s_.gente[u(i)];
  const int j = r.trama.compagno;
  if (id != SALUTA && (v.viste.size() + v.ancora >= 2 || contiene(v.viste, k) || contiene(r.casa.viste, k))) return false;
  s_.registro.push_back(id);
  if (id == SALUTA) {
    const bool guardato = !v.viste.empty() || v.ancora;
    const int ritardo = 20 * (static_cast<int>(v.viste.size()) + v.ancora);
    if (r.casa.giorno >= 0) {                      // si torna: i documenti già visti restano visti
      ++r.casa.visite; r.casa.ultima = s_.giorno;
      r.casa.viste.insert(r.casa.viste.end(), v.viste.begin(), v.viste.end());
      if (Fascicolo& f = r.fascicolo; !f.chiuso) {
        if (contiene(v.viste, 1) && !f.foto) f.foto = Fascicolo::a_casa;
        if (contiene(v.viste, 2) && !f.lettera) f.lettera = Fascicolo::a_casa;
      }
    } else if (guardato) {
      r.casa = {s_.giorno, v.viste, v.ospite, 1, s_.giorno};
      if (episodi_ & REPERTI) apri_fascicolo(i);
    }
    ricorda(i, guardato ? Cosa::serata : Cosa::congedo, -1, luogo);
    segna(Fatto::paese, {i, static_cast<int>(r.diario.size()) - 1});
    s_.visita.reset();
    comincia_notte(ritardo);
    return true;
  }
  v.viste.push_back(k);
  if (k == 0) {
    ++r.confidenza; r.scosso = -1; r.umore = entro(r.umore + 1);
    if (r.finito < 0) ++r.progresso;
    r.geloso = false;
  } else if (k == 1) r.trama.foto = true;
  else {
    lega(i, j, 2); lega(j, i, 1);
    if (r.trama.esito == Trama::aperta && r.trama.giorno > s_.giorno + 1) r.trama.giorno = s_.giorno + 1;
    if (v.ospite) { ++s_.gente[u(j)].confidenza; ricorda(j, Cosa::ospite, i, luogo); }
  }
  ricorda(i, k == 0 ? Cosa::pagina : k == 1 ? Cosa::fotografia : Cosa::missiva, k == 2 ? j : -1, luogo);
  segna(Fatto::casa, {i, static_cast<int>(r.diario.size()) - 1});
  return true;
}

// ---- I fascicoli ---------------------------------------------------------------------------------------------------

Tragitto Campagna::strada_breve(int da, int a) const {      // i tempi di prima dell'invasione: senza intralci
  static const Orari* di = nullptr;
  static std::vector<std::vector<Tragitto>> brevi;
  if (di != orari_) {
    di = orari_;
    brevi.assign(LUOGHI, std::vector<Tragitto>(LUOGHI));
    for (const int x : visibili_) for (const int y : visibili_) brevi[u(x)][u(y)].minuti = orari_->minuti[u(x)][u(y)];
    for (const int k : visibili_) for (const int x : visibili_) for (const int y : visibili_) {
      const Tragitto p = brevi[u(x)][u(k)], q = brevi[u(k)][u(y)];
      if (p.minuti + q.minuti >= brevi[u(x)][u(y)].minuti) continue;
      Tragitto t{p.minuti + q.minuti, p.via};
      t.via.push_back(k);
      t.via.insert(t.via.end(), q.via.begin(), q.via.end());
      brevi[u(x)][u(y)] = std::move(t);
    }
  }
  return brevi[u(da)][u(a)];
}

void Campagna::apri_fascicolo(int i) {
  Abitante& r = s_.gente[u(i)];
  const int da = r.trama.indizio;
  Numeri mete;
  for (const int p : visibili_) if (p != da && strada_breve(da, p).minuti >= 15) mete.push_back(p);
  const auto pesca = [&](int k) { return sorte(i, 410 + k); };
  Fascicolo f;
  f.aperto = true;
  f.a = mete[pesca(0) % mete.size()];
  f.partenza = 780 + 5 * static_cast<int>(pesca(1) % 49);
  f.arrivo = f.partenza + strada_breve(da, f.a).minuti + std::array{-15, -10, -5, 0, 5, 15}[pesca(2) % 6];
  f.foto = contiene(r.casa.viste, 1) ? Fascicolo::a_casa : Fascicolo::manca;
  f.lettera = contiene(r.casa.viste, 2) ? Fascicolo::a_casa : Fascicolo::manca;
  r.fascicolo = f;
}

bool Campagna::alibi_regge(int i) const {
  const Abitante& r = s_.gente[u(i)];
  return r.fascicolo.arrivo - r.fascicolo.partenza >= strada_breve(r.trama.indizio, r.fascicolo.a).minuti;
}

bool Campagna::accessibile(int p) const { return p && !occupato(p) && s_.contea.oggi.chiuso != p && !inagibile(p); }

std::vector<int> Campagna::mosse_fascicolo(int i) const {
  Numeri v;
  if (i < 0 || i >= static_cast<int>(s_.gente.size())) return v;
  const Abitante& r = s_.gente[u(i)];
  const Fascicolo& f = r.fascicolo;
  if (!f.aperto || f.chiuso || s_.visita || !mezzora()) return v;
  const auto qui = [&](int p) { return s_.luogo == p && accessibile(p); };
  const auto metti = [&](int k) { v.push_back(FASCICOLO + 10 * i + k); };
  const bool incontro = si_ferma(r.trama.compagno, 30);
  if (!f.foto && qui(STAR)) metti(RISTAMPA);
  if (!f.lettera) {
    if (incontro) metti(CHIEDI_LETTERA);
    if (qui(STAR)) metti(INTERCETTA);
  }
  if (f.foto && !f.preso && qui(r.trama.indizio) && spesi() <= 240) metti(PRENDI);
  if (f.foto && f.lettera && !f.risolto) { metti(REGGE); metti(NON_REGGE); }
  if (f.risolto && f.preso) {
    const Ronda* w = ronda();
    if (qui(LABORATORIO) && w && w->serve > 1 && !w->esito && adesso() + 30 <= 18 * 60) metti(A_WELLS);
    if (si_ferma(i, 30)) metti(RESTITUISCI);
    if (!alibi_regge(i) && incontro && s_.cariche < 4) metti(RICATTA);
  }
  return v;
}

bool Campagna::indaga(int id) {
  const int i = (id - FASCICOLO) / 10, k = (id - FASCICOLO) % 10;
  if (!contiene(mosse_fascicolo(i), id)) return false;
  Abitante& r = s_.gente[u(i)];
  const int p = r.trama.compagno, minuti = k == PRENDI ? 60 : 30, fine = adesso() + minuti, qui = s_.luogo;
  Abitante& b = s_.gente[u(p)];
  Fascicolo& f = r.fascicolo;
  scorre(fine - 1);
  spendi(minuti);
  s_.registro.push_back(id);
  Cosa cosa = Cosa::verifica;
  switch (k) {
    case RISTAMPA: f.foto = Fascicolo::star; r.trama.foto = true; cosa = Cosa::ristampa; break;
    case CHIEDI_LETTERA: f.lettera = Fascicolo::testimone; ++b.confidenza; cosa = Cosa::copia; break;
    case INTERCETTA:
      f.lettera = Fascicolo::star; r.confidenza = std::max(0, r.confidenza - 1); b.umore = entro(b.umore - 1);
      pubblica(i, Fama::posta, p, qui);
      cosa = Cosa::intercettata;
      break;
    case PRENDI: f.preso = true; f.preso_il = s_.giorno; r.progresso += r.finito < 0; cosa = Cosa::reperto; break;
    case REGGE: case NON_REGGE:
      ++f.tentativi;
      f.risolto = (k == REGGE) == alibi_regge(i);
      cosa = f.risolto ? Cosa::verifica : Cosa::errore;
      break;
    default:
      f.chiuso = k; f.finito = s_.giorno;
      if (k == A_WELLS) {
        Ronda& w = s_.contea.ronde.back();
        f.meta = w.luogo; f.aiuto = 12 + (contiene(r.casa.viste, 0) ? 3 : 0);
        w.serve = std::max(1, w.serve - f.aiuto);
        f.dopo = w.serve;
        int& sicuro = s_.contea.sicuro[u(w.luogo)];
        sicuro = std::max(sicuro, s_.giorno + 2);
        cosa = Cosa::laboratorio;
      } else if (k == RESTITUISCI) {
        lega(i, p, 2); lega(p, i, 2);
        r.confidenza += 2; r.geloso = false; ++b.confidenza;
        if (r.finito < 0) r.progresso += 2;
        if (b.finito < 0) ++b.progresso;
        cosa = Cosa::restituito;
      } else {
        ++s_.cariche; b.umore = -3; b.confidenza = 0; r.umore = entro(r.umore - 1);
        lega(p, i, -2); lega(i, p, -1);
        pubblica(p, Fama::ricatto, i, qui);
        cosa = Cosa::ricatto;
      }
  }
  ricorda(i, cosa, p, qui);
  segna(Fatto::paese, {i, static_cast<int>(r.diario.size()) - 1});
  scorre(fine);
  return true;
}

// ---- Le ombre: scorte sparite, un testimone, due carte indipendenti ------------------------------------------------

void Campagna::devia(int i, int a, Intento perche) {
  Tratta& t = s_.gente[u(i)].tratta;
  t.a = a; t.arriva = t.parte + tragitto(t.da, a);
  s_.gente[u(i)].intento = perche;
}

void Campagna::giornata_ombre() {
  for (Ombra& f : s_.ombre) if (f.chiusa && f.chiusa_il == s_.giorno - 1 && ronda()) { s_.contea.ronde.back().forza += 3; f.resa = s_.giorno; }
  const auto pesca = [&](int k) { return mischia(s_.seme, 0, 0, k); };
  const std::array<int, 3> giorni{0, 4 + static_cast<int>(pesca(650) % 2), 8 + static_cast<int>(pesca(651) % 2)};
  for (int n = 0; n < 3; ++n) {
    if (giorni[u(n)] != s_.giorno) continue;
    Ombra f;
    f.giorno = s_.giorno;
    f.legame = static_cast<int>((pesca(652) % 3 + static_cast<std::uint32_t>(n) * (1 + pesca(653) % 2)) % 3);
    const auto gruppi = cerchi(f.legame);
    const Numeri& gruppo = gruppi[sorte(n, 602) % gruppi.size()];
    const int a = f.testimone = gruppo[sorte(n, 603) % gruppo.size()];
    f.protetto = gruppo[0] == a ? gruppo[1] : gruppo[0];
    const auto rango = [&](int j, int k) { return static_cast<int>(sorte(j, k) % 100); };
    Numeri sospetti;
    for (int j = 6; j < ABITANTI; ++j) if (j != ELMER && j != a && j != f.protetto) sospetti.push_back(j);
    std::stable_sort(sospetti.begin(), sospetti.end(), [&](int x, int y) { const int p = simpatia(a, x), q = simpatia(a, y); return p != q ? p < q : rango(x, 604) < rango(y, 604); });
    f.accusato = sospetti.front();
    sospetti.erase(sospetti.begin());
    const auto voto = [&](int j) { return s_.gente[u(j)].trama.audace * 15 + simpatia(j, f.accusato) * 21 + rango(j, 605); };
    std::stable_sort(sospetti.begin(), sospetti.end(), [&](int x, int y) { return voto(x) > voto(y); });
    f.segugio = sospetti.front();
    f.mente = rango(a, 606) < std::max(20, std::min(85, 55 + 10 * simpatia(a, f.protetto) - 6 * simpatia(a, f.accusato)));
    Numeri luoghi;
    for (const int p : visibili_) if (accessibile(p) && p != STAR && p != 18 && p != 20) luoghi.push_back(p);
    f.luogo = luoghi.empty() ? STAR : luoghi[sorte(a, 607) % luoghi.size()];
    f.merce = static_cast<int>(sorte(a, 608) % 4);
    f.targa = 100 + static_cast<int>(sorte(f.protetto, 609) % 900);
    s_.ombre.push_back(f);
    lega(f.accusato, a, -1);
    ricorda(a, Cosa::accusa, f.accusato, f.luogo);
    break;
  }
  for (Ombra& f : s_.ombre) {
    if (f.chiusa) continue;
    Abitante& via = s_.gente[u(f.accusato)];
    if (s_.giorno - f.giorno == 1 && !f.tregua && via.energia > 1 && via.intento != Intento::riparo) {      // il giorno dopo l'accusa si tiene alla larga
      for (const int p : profilo(f.accusato).luoghi) {
        if (p == via.tratta.da || !accessibile(p) || p == f.luogo) continue;
        devia(f.accusato, p, Intento::nascosto);
        f.rifugio = p;
        ricorda(f.accusato, Cosa::latitante, f.testimone, p);
        break;
      }
    }
    const Abitante& r = s_.gente[u(f.segugio)];
    if (!f.registro_da && r.intento != Intento::nascosto && accessibile(f.luogo) && r.energia > 1 && (r.intento == Intento::lavoro || r.intento == Intento::visita || r.intento == Intento::evita || r.intento == Intento::scontro)) devia(f.segugio, f.luogo, Intento::cerca);
  }
}

int Campagna::scadenza_ombra(const Ombra& f) const { return std::max(f.giorno + 3, (f.copia_da ? f.copia_il : f.giorno) + 1) + (f.domande ? 1 : 0); }

void Campagna::notte_ombre() {
  for (Ombra& f : s_.ombre) {
    if (f.chiusa) continue;
    Abitante& r = s_.gente[u(f.segugio)];
    if (!f.registro_da && dove_abitante(f.segugio) == f.luogo && accessibile(f.luogo) && r.intento == Intento::cerca) {
      f.registro_da = f.segugio + 1; f.registro_il = s_.giorno;
      r.energia = std::max(0, r.energia - 1);
      ricorda(f.segugio, Cosa::cancello, f.accusato, f.luogo);
    }
    if (!f.copia_da && f.registro_da && s_.giorno > f.registro_il && accessibile(STAR)) {
      f.copia_da = f.segugio + 1; f.copia_il = s_.giorno;
      ricorda(f.segugio, Cosa::carbone, f.testimone, STAR);
    }
    if (f.registro_da && f.copia_da && s_.giorno >= scadenza_ombra(f)) chiudi_ombra(f, simpatia(f.segugio, f.mente ? f.testimone : f.accusato) <= 0 && r.trama.audace >= 3 ? PUBBLICA : MEDIA, f.segugio);
  }
}

void Campagna::chiudi_ombra(Ombra& f, int come, int chi) {
  const int a = f.testimone, b = f.protetto, t = f.accusato, autore = f.mente ? b : t;
  f.chiusa = come; f.chiusa_il = s_.giorno; f.chiusa_da = chi;
  if (come == PUBBLICA) {
    lega(t, a, f.mente ? -2 : -1);
    if (f.mente) lega(b, a, -2);
    s_.gente[u(autore)].umore = -3;
    if (chi < 0) {
      const int chi_ne_parla = f.mente ? t : a;
      pubblica(chi_ne_parla, Fama::registro, autore, STAR);
      ++s_.gente[u(chi_ne_parla)].confidenza;
      s_.gente[u(autore)].confidenza = 0;
    }
  } else {
    lega(t, a, 2); lega(a, t, 1);
    for (const int i : {t, a}) {
      Abitante& r = s_.gente[u(i)];
      r.confidenza += chi < 0;
      r.progresso += r.finito < 0;
    }
  }
  ricorda(chi < 0 ? t : chi, come == PUBBLICA ? Cosa::stampa : Cosa::accordo, autore, chi < 0 ? s_.luogo : dove_abitante(chi));
}

std::vector<int> Campagna::mosse_ombra(int j) const {
  Numeri v;
  if (j < 0 || j >= static_cast<int>(s_.ombre.size())) return v;
  const Ombra& f = s_.ombre[u(j)];
  if (f.chiusa || s_.visita || !mezzora() || !accessibile(s_.luogo)) return v;
  const auto metti = [&](int k) { v.push_back(INCHIESTA + 10 * j + k); };
  if (!f.registro_da && s_.luogo == f.luogo) metti(CANCELLO);
  if (!f.copia_da && s_.luogo == STAR) metti(CARBONE);
  if (f.domande < 2 && si_ferma(f.testimone, 30)) metti(DOMANDA);
  if (f.registro_da && f.copia_da) {
    if (s_.luogo == STAR) metti(PUBBLICA);
    if (si_ferma(f.accusato, 30)) metti(MEDIA);
  }
  return v;
}

bool Campagna::insegui(int id) {
  const int j = (id - INCHIESTA) / 10, k = (id - INCHIESTA) % 10;
  if (!contiene(mosse_ombra(j), id)) return false;
  Ombra& f = s_.ombre[u(j)];
  const int fine = adesso() + 30;
  scorre(fine - 1);
  spendi(30);
  s_.registro.push_back(id);
  if (k == CANCELLO) { f.registro_da = Ombra::DOC; f.registro_il = s_.giorno; }
  if (k == CARBONE) { f.copia_da = Ombra::DOC; f.copia_il = s_.giorno; }
  if (k == DOMANDA && ++f.domande == 2) { lega(f.testimone, f.accusato, 1); f.tregua = true; }
  if (k >= PUBBLICA) chiudi_ombra(f, k, -1);
  else ricorda(f.testimone, k == CANCELLO ? Cosa::cancello : k == CARBONE ? Cosa::carbone : Cosa::domande, f.accusato, s_.luogo);
  const int i = k >= PUBBLICA ? f.accusato : f.testimone;
  segna(Fatto::paese, {i, static_cast<int>(s_.gente[u(i)].diario.size()) - 1});
  scorre(fine);
  return true;
}

}  // namespace nucleo
