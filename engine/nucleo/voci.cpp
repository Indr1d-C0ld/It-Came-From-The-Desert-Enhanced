// Le storie che corrono sotto il paese: la pista personale di ognuno dei trentotto (034), gli incendi di quartiere (035) e il passaparola (036),
// dove i fatti non cambiano mai, ma ogni versione ha una fonte e può essere monca o falsa.
// Traduzione di lives034.js, leads035.js, dispatch035.js e memory036.js, confrontata passo per passo con il JavaScript.
#include <algorithm>

#include "nucleo/campagna.hpp"

namespace nucleo {
namespace {
using Numeri = std::vector<int>;
std::size_t u(int i) { return static_cast<std::size_t>(i); }
bool contiene(const Numeri& v, int x) { return std::find(v.begin(), v.end(), x) != v.end(); }
int entro(int n) { return std::clamp(n, -3, 3); }
constexpr int ELMER = 11, JACKIE = 5, MASSIMO = 6;

// Che cosa pensa del Doc chi crede alla notizia: aiuto, parola, tradimento, biglietto, salvo, perso, domato, soccorso, lite, patto, scomparsa, ritrovato, posta, ricatto, registro, ricordo, confidenza, spia, scandalo
constexpr std::array<int, 19> SEGNO{1, 1, -1, 1, 1, 0, 0, 0, 0, 0, 0, 1, -1, -1, 1, 1, -1, -1, -1};

int fama(Cosa c) {                                 // quali ricordi diventano notizie
  switch (c) {
    case Cosa::mano: return int(Fama::aiuto);
    case Cosa::parola: return int(Fama::parola);
    case Cosa::tradito: return int(Fama::tradimento);
    case Cosa::spedito: return int(Fama::biglietto);
    case Cosa::salvo: return int(Fama::salvo);
    case Cosa::perso: return int(Fama::perso);
    case Cosa::domato: return int(Fama::domato);
    case Cosa::soccorso: return int(Fama::soccorso);
    case Cosa::scontro: return int(Fama::lite);
    case Cosa::patto: return int(Fama::patto);
    default: return -1;
  }
}
}  // namespace

const std::array<Sala, 3>& sale() {
  static constexpr std::array<Sala, 3> S{{{28, 0}, {33, 7}, {26, 4}}};       // radio KBUG di Dusty, Star di Bert, laboratorio di Wells
  return S;
}

// ---- Le piste personali --------------------------------------------------------------------------------------------

void Campagna::assegna_trame() {
  Numeri posti;
  for (int i = 0; i < ABITANTI; ++i) for (const int l : profilo(i).luoghi) if (!contiene(posti, l)) posti.push_back(l);
  for (int i = 0; i < ABITANTI; ++i) {
    Abitante& r = s_.gente[u(i)];
    Numeri altri;
    for (int j = 0; j < ABITANTI; ++j) if (j != i && j != profilo(i).amico && j != profilo(i).rivale) altri.push_back(j);
    // Un rimescolamento reversibile delle sei cifre del seme: ogni pellicola dà a ognuno un profilo diverso
    std::uint32_t x = s_.seme / 1000, y = s_.seme % 1000;
    for (int k = 0; k < 4; ++k) { x = (x + mischia(y, k, i, 81)) % 1000; y = (y + mischia(x, k, i, 82)) % 1000; }
    int codice = static_cast<int>(x * 1000 + y);
    const auto prendi = [&](int n) { const int k = codice % n; codice /= n; return k; };
    Trama& p = r.trama;
    p.compagno = altri[u(prendi(static_cast<int>(altri.size())))];
    p.tema = prendi(8) + 8 * static_cast<int>(sorte(i, 150) % 2);
    p.giorno = p.inizio = 1 + prendi(9);
    p.buona = prendi(2);
    p.audace = 1 + prendi(6);
    p.socievole = 1 + prendi(5);
    p.indizio = posti[u((i * 7 + prendi(7) * 5) % static_cast<int>(posti.size()))];
    r.legami[p.compagno] = p.buona ? 1 : -1;
  }
}

bool Campagna::indizio_trovato(int chi) const { return s_.gente[u(chi)].trama.foto || contiene(s_.contea.visti, s_.gente[u(chi)].trama.indizio); }

void Campagna::segui_trame() {
  Bollettino& q = s_.contea.oggi;
  for (int i = 0; i < ABITANTI; ++i) {
    Abitante& r = s_.gente[u(i)];
    const Trama& p = r.trama;
    const int j = p.compagno;
    if (p.esito != Trama::aperta || s_.giorno < p.giorno || s_.giorno > p.giorno + 2) continue;
    if (r.intento == Intento::riposo || r.intento == Intento::ronda || r.intento == Intento::radio || r.intento == Intento::bloccato || r.intento == Intento::riparo) continue;
    if (i < 5) {
      const int a = tratta(j).da;
      if (contiene(q.luoghi, a) || a == q.chiuso || occupato(a)) continue;
      Tratta& t = s_.contea.tratte[u(i)];
      q.rotte[u(i)][1] = a; t.a = a; t.arriva = t.parte + tragitto(t.da, a);
    }
    const bool bene = simpatia(i, j) + indizio_trovato(i) + (r.confidato >= 0 && !r.tradito) >= 0;
    r.intento = bene ? Intento::visita : Intento::scontro;
    (bene ? r.amico : r.rivale) = j;
  }
}

void Campagna::chiudi_trame(const std::array<int, ABITANTI>& posti) {
  std::vector<std::pair<int, int>> passaggi;
  for (int i = 0; i < ABITANTI; ++i) {
    Abitante& r = s_.gente[u(i)];
    Trama& p = r.trama;
    const int j = p.compagno;
    Abitante& b = s_.gente[u(j)];
    if (s_.giorno < p.giorno || p.esito != Trama::aperta) continue;
    if (posti[u(i)] && posti[u(i)] == posti[u(j)] && !occupato(posti[u(i)])) {
      const bool bene = simpatia(i, j) + indizio_trovato(i) + (r.confidato >= 0 && !r.tradito) + (r.consegnato >= 0) >= 0;
      p.esito = bene ? Trama::patto : Trama::rottura;
      lega(i, j, bene ? 2 : -2); lega(j, i, bene ? 1 : -2);
      if (bene) { ++r.progresso; ++b.progresso; passaggi.emplace_back(i, j); }
      else { r.energia = std::max(0, r.energia - 1); b.umore = entro(b.umore - 2); }
    } else if (s_.giorno >= p.giorno + 2) {
      p.esito = Trama::mancata; lega(i, j, -1); r.umore = entro(r.umore - 1);
    }
    if (p.esito != Trama::aperta) ricorda(i, p.esito == Trama::patto ? Cosa::patto : p.esito == Trama::rottura ? Cosa::rottura : Cosa::mancato, j, posti[u(i)]);
  }
  for (const auto& [i, j] : passaggi) {            // un patto anticipa a domani la pista dell'altro: un solo passaggio per sera
    Trama& p = s_.gente[u(j)].trama;
    if (p.esito != Trama::aperta || p.giorno <= s_.giorno + 1) continue;
    p.giorno = s_.giorno + 1;
    lega(j, p.compagno, 1);
    ricorda(j, Cosa::staffetta, i, posti[u(j)]);
  }
}

void Campagna::dopo_incendio(bool salvo) {         // la stanza di Biff brucia o si salva, e lui e Wells se lo ricordano
  for (const int i : {3, 4}) {
    Abitante& r = s_.gente[u(i)];
    if (salvo) {
      r.umore = entro(r.umore + 1);
      if (r.finito < 0) r.progresso += i == 3 && s_.incendio == QUADERNO_SALVO ? 2 : 1;
    } else { r.energia = 1; r.umore = -2; }
    lega(i, 7 - i, salvo ? 1 : -1);
    ricorda(i, salvo ? Cosa::recupero : Cosa::fuliggine, 7 - i, 24);
  }
}

// ---- Gli incendi di quartiere --------------------------------------------------------------------------------------

void Campagna::prepara_roghi() {
  Numeri stanze{0, 1, 2};
  for (int k = 0; k < 3; ++k) {
    const auto i = static_cast<std::ptrdiff_t>(sorte(k, 140) % stanze.size());
    Rogo a;
    a.sala = stanze[static_cast<std::size_t>(i)];
    stanze.erase(stanze.begin() + i);
    a.giorno = k * 5 + static_cast<int>(sorte(k, 141) % 3);
    a.livello = 2 + static_cast<int>(sorte(k, 142) % 3);
    s_.roghi.push_back(a);
  }
}

const Rogo* Campagna::rogo() const {
  for (const Rogo& a : s_.roghi) if (a.giorno == s_.giorno && a.esito == Rogo::acceso) return &a;
  return nullptr;
}

bool Campagna::inagibile(int luogo) const {
  return std::any_of(s_.roghi.begin(), s_.roghi.end(), [&](const Rogo& a) { return a.chiuso == s_.giorno && sale()[u(a.sala)].luogo == luogo; });
}

std::vector<int> Campagna::mosse_rogo() const {
  Numeri v;
  const Rogo* a = rogo();
  if (!a || !in_valle()) return v;
  const int resta = TEMPO - spesi();
  const bool qui = s_.luogo == sale()[u(a->sala)].luogo;
  if (resta >= 60 && qui) v.insert(v.end(), {ROGO_SPENTO, ROGO_PERSO});
  if (resta >= 30 && !a->avvisati) v.push_back(AVVISA);
  if (resta >= 30 && qui && !a->isolata) v.push_back(ISOLA);
  return v;
}

void Campagna::chiudi_rogo(Rogo& a, int esito, int chi) {
  const auto [luogo, padrone] = sale()[u(a.sala)];
  Abitante& r = s_.gente[u(padrone)];
  a.esito = esito; a.chi = chi;
  const bool bene = esito != Rogo::perso;
  r.umore = entro(r.umore + (bene ? 2 : -2));
  if (r.finito < 0) r.progresso = std::max(0, r.progresso + (bene ? 1 : -2));
  if (chi >= 0) {
    lega(padrone, chi, 2); lega(chi, padrone, 1);
    int& e = s_.gente[u(chi)].energia; e = std::max(0, e - 1);
    ricorda(chi, Cosa::pompiere, padrone, luogo);
  }
  if (esito == Rogo::salvo) ++r.confidenza;
  if (!bene) {
    a.chiuso = s_.giorno + 1;
    for (Rogo& b : s_.roghi) if (b.giorno > s_.giorno) { b.livello = std::min(5, b.livello + 1); break; }
  }
  ricorda(padrone, esito == Rogo::salvo ? Cosa::salvo : bene ? Cosa::domato : Cosa::perso, chi, luogo);
  segna(Fatto::paese, {padrone, static_cast<int>(r.diario.size()) - 1});
}

bool Campagna::agisci_rogo(int id) {
  if (!contiene(mosse_rogo(), id)) return false;
  const int minuti = id < AVVISA ? 60 : 30, fine = adesso() + minuti;
  scorre(fine - 1);
  spendi(minuti);
  s_.registro.push_back(id);
  Rogo& a = const_cast<Rogo&>(*rogo());
  if (id >= AVVISA) segna(Fatto::rogo, {id});
  if (id == AVVISA) a.avvisati = true;
  else if (id == ISOLA) a.isolata = true;
  else chiudi_rogo(a, id == ROGO_SPENTO ? Rogo::salvo : Rogo::perso, -1);
  scorre(fine);
  return true;
}

int Campagna::prontezza(int i) const {               // solo chi è davvero arrivato può intervenire, e il servizio viene prima
  const Rogo* a = rogo();
  if (!a) return -1;
  const Abitante& r = s_.gente[u(i)];
  const int padrone = sale()[u(a->sala)].padrone;
  if (i == padrone || r.energia <= 0 || r.intento == Intento::radio || r.intento == Intento::ronda || r.intento == Intento::bloccato || i == s_.contea.oggi.locale) return -1;
  return std::max(0, r.energia + r.trama.audace + simpatia(i, padrone) + 2 * a->avvisati + 2 * a->isolata);
}

void Campagna::notte_rogo() {
  Rogo* a = const_cast<Rogo*>(rogo());
  if (!a) return;
  const auto [luogo, padrone] = sale()[u(a->sala)];
  int chi = -1;
  for (int i = 0; i < ABITANTI && chi < 0; ++i) if (dove_abitante(i) == luogo && prontezza(i) >= 4 + a->livello) chi = i;
  if (occupato(luogo)) chi = -1;
  chiudi_rogo(*a, chi >= 0 ? Rogo::domato : Rogo::perso, chi);
}

// ---- Il passaparola ------------------------------------------------------------------------------------------------

int Campagna::opinione(int chi) const {
  int n = 0;
  for (const Versione& v : s_.gente[u(chi)].voci) {
    const Notizia& f = s_.notizie[u(v.notizia)];
    const int segno = SEGNO[u(static_cast<int>(f.tipo))];
    if (v.modo == Versione::monca || (!v.certa && s_.giorno - f.giorno > 4)) continue;
    n += v.modo == Versione::falsa ? (segno < 0 ? 1 : -1) : segno;
  }
  return entro(n);
}

void Campagna::pubblica(int chi, Fama tipo, int altro, int luogo) {
  s_.gente[u(chi)].voci.push_back({static_cast<int>(s_.notizie.size()), -1, s_.giorno, Versione::vera, true});
  s_.notizie.push_back({s_.giorno, chi, tipo, altro, luogo});
}

void Campagna::notte_voci() {
  struct Caso { int chi; Fama tipo; int altro, luogo; };
  std::vector<Caso> casi;                          // fra patti, liti e soccorsi se ne racconta uno per sera; quello che fa il Doc, sempre
  for (int i = 0; i < ABITANTI; ++i) for (const Memoria& m : s_.gente[u(i)].diario) {
    const int k = fama(m.cosa);
    if (m.giorno != s_.giorno || k < 0) continue;
    if (m.cosa == Cosa::patto || m.cosa == Cosa::scontro || m.cosa == Cosa::soccorso) casi.push_back({i, static_cast<Fama>(k), m.chi, m.luogo});
    else pubblica(i, static_cast<Fama>(k), m.chi, m.luogo);
  }
  if (!casi.empty()) { const Caso& c = casi[sorte(18, 206) % casi.size()]; pubblica(c.chi, c.tipo, c.altro, c.luogo); }
  if ((episodi_ & NETTUNO) && s_.giorno == 6) {    // Jackie: o ha parlato con il Doc, o manca da casa e chi le vuole bene si preoccupa
    if (s_.nettuno.trovata) pubblica(JACKIE, Fama::ritrovato, -1, dove_abitante(JACKIE));
    else if (jackie_alla_cava()) {
      pubblica(profilo(JACKIE).amico, Fama::scomparsa, JACKIE, 20);
      for (int j = 0; j < ABITANTI; ++j) if (j != JACKIE && simpatia(j, JACKIE) > 0) {
        Abitante& r = s_.gente[u(j)];
        r.umore = entro(r.umore - 2);
        ricorda(j, Cosa::pensiero, JACKIE, dove_abitante(j));
      }
    }
  }
  if (s_.giorno == 8) {                            // Elmer è sul cono: o l'hai trovato, o qualcuno comincia a chiedere
    if (s_.contea.elmer) pubblica(ELMER, Fama::ritrovato, -1, dove_abitante(ELMER));
    else {
      pubblica(profilo(ELMER).amico, Fama::scomparsa, ELMER, 18);
      for (int j = 0; j < ABITANTI; ++j) if (j != ELMER && simpatia(j, ELMER) > 0) {
        Abitante& r = s_.gente[u(j)];
        r.umore = entro(r.umore - 2);
        ricorda(j, Cosa::pensiero, ELMER, dove_abitante(j));
      }
    }
  }
  std::array<int, ABITANTI> posti{};
  for (int i = 0; i < ABITANTI; ++i) posti[u(i)] = dove_abitante(i);
  std::vector<std::pair<int, Versione>> arrivi;
  for (int i = 0; i < ABITANTI; ++i) {
    const Abitante& r = s_.gente[u(i)];
    const int posto = posti[u(i)];
    if (!posto || occupato(posto)) continue;
    int meglio = 0;
    Versione scelta;
    for (int j = 0; j < ABITANTI; ++j) {
      const Abitante& da = s_.gente[u(j)];
      const int credito = simpatia(i, j);
      if (j == i || posti[u(j)] != posto || credito < 0) continue;
      for (const Versione& v : da.voci) {
        const Notizia& f = s_.notizie[u(v.notizia)];
        if (f.trasmessa >= 0 || s_.giorno - f.giorno > 4 || std::any_of(r.voci.begin(), r.voci.end(), [&](const Versione& x) { return x.notizia == v.notizia; })) continue;
        const std::uint32_t dado = sorte(i, 240 + j + 43 * v.notizia);
        const bool copre = f.chi != j && simpatia(j, f.chi) > 0 && (f.tipo == Fama::lite || f.tipo == Fama::perso || f.tipo == Fama::tradimento);   // si risparmia un amico tacendo i nomi
        const bool storce = !v.certa && (simpatia(j, f.chi) < 0 || da.geloso);
        const int modo = copre ? int{Versione::monca} : storce ? int{Versione::falsa} : v.modo ? v.modo : dado % 13 == 0 ? int{Versione::falsa} : dado % 8 == 0 ? int{Versione::monca} : int{Versione::vera};
        const int peso = 1 + credito * 12 + (f.giorno == s_.giorno ? 6 : 0) + da.trama.socievole + static_cast<int>(dado % 6);
        if (peso <= meglio) continue;              // a pari peso vale chi viene prima
        meglio = peso;
        scelta = {v.notizia, j, s_.giorno, modo, false, copre, !copre && storce};
      }
    }
    if (meglio) arrivi.emplace_back(i, scelta);
  }
  for (const auto& [i, v] : arrivi) {
    Abitante& r = s_.gente[u(i)];
    const Notizia& f = s_.notizie[u(v.notizia)];
    r.voci.push_back(v);
    if (f.tipo == Fama::aiuto && simpatia(i, f.chi) < 0 && !v.modo) {
      r.geloso = true; r.umore = entro(r.umore - 1);
      ricorda(i, Cosa::invidia, f.chi, posti[u(i)]);
    }
    if (!v.modo && f.tipo == Fama::tradimento && simpatia(i, f.chi) > 0) r.umore = entro(r.umore - 1);
  }
}

void Campagna::correggi(int notizia, int chi) {
  auto& voci = s_.gente[u(chi)].voci;
  Versione& v = *std::find_if(voci.begin(), voci.end(), [&](const Versione& x) { return x.notizia == notizia; });
  if (v.modo && v.da >= 0) { lega(chi, v.da, -1); ricorda(chi, Cosa::ripensa, v.da, s_.luogo); }
  v.prima = v.modo; v.modo = Versione::vera; v.certa = true;
}

bool Campagna::mezzora() const { return in_valle() && !filo_aperto() && spesi() <= 270; }

bool Campagna::si_puo_dire(int id) const {
  if (!mezzora() || id < VOCE) return false;
  const std::size_t k = static_cast<std::size_t>(id - VOCE) / 100;
  const int op = (id - VOCE) % 100;
  if (k >= s_.notizie.size() || s_.notizie[k].trasmessa >= 0) return false;
  const Notizia& f = s_.notizie[k];
  if (op == VERIFICA) return f.verificata < 0 && s_.luogo == f.luogo;
  if (op == IN_ONDA) return f.verificata >= 0 && s_.luogo == 28 && !inagibile(28) && s_.contea.oggi.chiuso != 28 && !occupato(28);
  const int i = op % 40;
  if (op > IN_ONDA || i >= ABITANTI) return false;
  const auto& voci = s_.gente[u(i)].voci;
  const auto v = std::find_if(voci.begin(), voci.end(), [&](const Versione& x) { return x.notizia == static_cast<int>(k); });
  if (v == voci.end() || !si_ferma(i, 30)) return false;
  return op < CHIARISCI ? v->chiesta < 0 : f.verificata >= 0 && !v->certa && v->modo;
}

std::vector<int> Campagna::mosse_voci() const {
  Numeri v;
  if (!mezzora()) return v;
  for (int i = 0; i < static_cast<int>(s_.gente.size()); ++i) if (riscuotibile(i)) v.push_back(RISCUOTI + i);
  for (int k = 0; k < static_cast<int>(s_.notizie.size()); ++k) for (int op = 0; op <= IN_ONDA; ++op) if (si_puo_dire(VOCE + 100 * k + op)) v.push_back(VOCE + 100 * k + op);
  return v;
}

bool Campagna::riferisci(int id) {
  if (!si_puo_dire(id)) return false;
  const int k = (id - VOCE) / 100, op = (id - VOCE) % 100, fine = adesso() + 30, qui = s_.luogo;
  scorre(fine - 1);
  spendi(30);
  s_.registro.push_back(id);
  Notizia& f = s_.notizie[u(k)];
  const auto sua = [&](int i) { auto& w = s_.gente[u(i)].voci; return std::find_if(w.begin(), w.end(), [&](const Versione& x) { return x.notizia == k; }); };
  const auto scrivi = [&](int i) { segna(Fatto::voce, {-1, i, static_cast<int>(s_.gente[u(i)].diario.size()) - 1}); };
  if (op == VERIFICA) { f.verificata = s_.giorno; segna(Fatto::voce, {k}); }
  else if (op == IN_ONDA) {
    f.trasmessa = s_.giorno;
    for (int j = 0; j < ABITANTI; ++j) {
      const auto v = sua(j);
      if (v == s_.gente[u(j)].voci.end()) s_.gente[u(j)].voci.push_back({k, -2, s_.giorno, Versione::vera, true});
      else if (!v->certa) correggi(k, j);
    }
    ricorda(0, Cosa::trasmesso, f.chi, 28);
    scrivi(0);
  } else if (const int i = op % 40; op < CHIARISCI) {
    const auto v = sua(i);
    v->chiesta = s_.giorno;
    if (v->da == -1) f.verificata = s_.giorno;
    ricorda(i, Cosa::fonte, v->da >= 0 ? v->da : -1, qui);
    scrivi(i);
  } else {
    correggi(k, i);
    ++s_.gente[u(i)].confidenza; s_.gente[u(i)].geloso = false;
    ricorda(i, Cosa::chiarito, f.chi, qui);
    scrivi(i);
  }
  scorre(fine);
  return true;
}

bool Campagna::riscuotibile(int i) const {
  const Abitante& r = s_.gente[u(i)];
  return r.favori && !r.tradito && r.energia >= 2 && mezzora() && si_ferma(i, 30) && s_.contea.ricambi < MASSIMO;
}

bool Campagna::riscuoti(int i) {
  if (i >= static_cast<int>(s_.gente.size()) || !riscuotibile(i)) return false;
  const int fine = adesso() + 30, qui = s_.luogo;
  scorre(fine - 1);
  spendi(30);
  ++s_.contea.ricambi;
  s_.registro.push_back(RISCUOTI + i);
  Abitante& r = s_.gente[u(i)];
  --r.favori; --r.energia;
  ricorda(i, Cosa::ricambia, -1, qui);
  segna(Fatto::voce, {-1, i, static_cast<int>(r.diario.size()) - 1});
  scorre(fine);
  return true;
}

}  // namespace nucleo
