// Quello che resta e quello che non si vede: i tre del turno di notte e chi li aspetta (040), il tempo che cambia le partenze e pesa sulle
// persone (041), le uscite dopo il coprifuoco fra le finestre di Main Street (042).
// Traduzione di legacy040.js, climate041.js e after042.js, confrontata passo per passo con il JavaScript.
#include <algorithm>

#include "nucleo/campagna.hpp"

namespace nucleo {
namespace {
using Numeri = std::vector<int>;
std::size_t u(int i) { return static_cast<std::size_t>(i); }
bool contiene(const Numeri& v, int x) { return std::find(v.begin(), v.end(), x) != v.end(); }
int entro(int n) { return std::clamp(n, -3, 3); }
constexpr int ELMER = 11, STAR = 33;
bool in_giro(Intento k) { return k != Intento::bloccato && k != Intento::riparo && k != Intento::ronda && k != Intento::radio; }
}  // namespace

// ---- Il turno di notte ---------------------------------------------------------------------------------------------

void Campagna::giornata_lasciti() {
  if (s_.lasciti.empty()) {
    Numeri vicini;
    for (int i = 6; i < ABITANTI; ++i) if (i != ELMER) vicini.push_back(i);
    for (int k = 0; k < 3; ++k) {
      const auto [luogo, padrone] = sale()[u(k)];
      Numeri amici;
      for (const int i : vicini) if (i != padrone) amici.push_back(i);
      Lascito f;
      f.erede = amici[sorte(k, 740) % amici.size()];
      vicini.erase(std::find(vicini.begin(), vicini.end(), f.erede));
      f.rivale = profilo(f.erede).rivale;
      Numeri case_;
      for (const int p : profilo(f.erede).luoghi) if (p != luogo && p != 18 && p != 20) case_.push_back(p);
      f.casa = case_.empty() ? 24 : case_[sorte(k, 741) % case_.size()];
      s_.lasciti.push_back(f);
    }
  }
  for (Lascito& f : s_.lasciti) {
    Abitante& r = s_.gente[u(f.erede)];
    if (f.stato == Lascito::disperso && accessibile(f.casa) && r.energia >= 2 && r.intento != Intento::riparo) {      // un amico può partire anche senza il Doc
      devia(f.erede, f.casa, Intento::soccorre);
      f.viaggio = s_.giorno;
    }
    if (f.stato != Lascito::morto || f.fine) continue;
    const int giorni = s_.giorno - f.saputo;
    if (giorni <= 3) r.umore = entro(r.umore - 1);
    if (giorni == 4 && f.rancore < 0) {
      f.ripreso = s_.giorno;
      r.progresso += r.finito < 0;
      r.umore = entro(r.umore + 1);
      ricorda_lascito(f, Cosa::ripreso);
    }
    if (giorni == 2 && f.conforto < 0 && r.trama.audace >= 4) {
      f.rancore = s_.giorno;
      lega(f.erede, f.rivale, -2);
      if (const int a = tratta(f.rivale).a; accessibile(a) && r.energia > 1 && r.intento != Intento::riparo) {
        r.rivale = f.rivale;
        devia(f.erede, a, Intento::scontro);
      }
      ricorda_lascito(f, Cosa::rancore);
    }
  }
}

void Campagna::ricorda_lascito(const Lascito& f, Cosa cosa) {
  ricorda(f.erede, cosa, f.rivale, f.casa);
  segna(Fatto::paese, {f.erede, static_cast<int>(s_.gente[u(f.erede)].diario.size()) - 1});
}

void Campagna::salva_lascito(Lascito& f, Lascito::Come come) {
  f.stato = Lascito::salvo; f.come = come; f.saputo = s_.giorno;
  Abitante& r = s_.gente[u(f.erede)];
  r.umore = entro(r.umore + 2);
  r.confidenza += come == Lascito::doc || come == Lascito::squadra;
  ricorda_lascito(f, Cosa::vivo);
}

void Campagna::notte_lasciti() {
  for (int k = 0; k < 3; ++k) {
    Lascito& f = s_.lasciti[u(k)];
    Abitante& r = s_.gente[u(f.erede)];
    const Rogo& a = *std::find_if(s_.roghi.begin(), s_.roghi.end(), [&](const Rogo& q) { return q.sala == k; });
    if (f.stato == Lascito::lavora && a.giorno == s_.giorno) {
      if (a.esito != Rogo::perso || a.avvisati) { salva_lascito(f, a.avvisati ? Lascito::avviso : Lascito::fuoco); continue; }
      f.stato = Lascito::disperso; f.termine = s_.giorno + 1;
      r.umore = entro(r.umore - 2);
      ricorda_lascito(f, Cosa::disperso);
    } else if (f.stato == Lascito::disperso && s_.giorno >= f.termine) {
      if (dove_abitante(f.erede) == f.casa && accessibile(f.casa) && r.energia + r.trama.audace >= 5) {
        r.energia = std::max(0, r.energia - 1);
        salva_lascito(f, Lascito::amico);
      } else {
        f.stato = Lascito::morto; f.saputo = s_.giorno;
        r.umore = -3;
        if (r.finito < 0) r.progresso = std::max(0, r.progresso - 1);
        ricorda_lascito(f, Cosa::lutto);
      }
    }
  }
}

std::vector<int> Campagna::mosse_lascito(int k) const {
  Numeri v;
  if (k < 0 || k >= static_cast<int>(s_.lasciti.size())) return v;
  const Lascito& f = s_.lasciti[u(k)];
  const int resta = TEMPO - spesi();
  if (f.stato == Lascito::lavora || f.fine || !in_valle() || resta < 30) return v;
  const auto metti = [&](int n) { v.push_back(LASCITO + 10 * k + n); };
  const bool qui = s_.luogo == f.casa && accessibile(f.casa);
  if (f.stato == Lascito::disperso) {
    if (qui && resta >= 60) metti(CERCA_IN_CASA);
    if (s_.contea.ricambi > 0) metti(MANDA_SQUADRA);
    return v;
  }
  if (f.preso < 0 && qui) metti(RACCOGLI);
  if (si_ferma(f.erede, 30)) {
    if (f.stato == Lascito::morto && f.conforto < 0) metti(CONFORTA);
    if (f.preso >= 0) metti(MANTIENI);
  }
  if (f.preso >= 0 && s_.luogo == STAR && accessibile(STAR)) metti(STAMPA);
  return v;
}

bool Campagna::onora(int id) {
  const int k = (id - LASCITO) / 10, n = (id - LASCITO) % 10;
  if (!contiene(mosse_lascito(k), id)) return false;
  Lascito& f = s_.lasciti[u(k)];
  Abitante& r = s_.gente[u(f.erede)];
  const int minuti = n == CERCA_IN_CASA ? 60 : 30, fine = adesso() + minuti;
  scorre(fine - 1);
  spendi(minuti);
  s_.registro.push_back(id);
  if (n <= MANDA_SQUADRA) {
    s_.contea.ricambi -= n == MANDA_SQUADRA;
    salva_lascito(f, n == MANDA_SQUADRA ? Lascito::squadra : Lascito::doc);
  } else {
    if (n == RACCOGLI) f.preso = s_.giorno;
    if (n == CONFORTA) {
      f.conforto = s_.giorno;
      r.umore = entro(r.umore + 2); ++r.confidenza;
      if (f.rancore >= 0) lega(f.erede, f.rivale, 1);
    }
    if (n == MANTIENI) {
      f.fine = n; f.finito = s_.giorno;
      r.umore = entro(r.umore + 2); r.confidenza += 2;
      if (r.finito < 0) r.progresso += 2;
      lega(f.erede, f.rivale, 2);
      pubblica(f.erede, Fama::ricordo, f.rivale, s_.luogo);
    }
    if (n == STAMPA) {
      f.fine = n; f.finito = s_.giorno;
      f.compenso = s_.contea.ricambi < 6;
      s_.contea.ricambi += f.compenso;
      r.confidenza = 0; r.umore = -3;
      lega(f.erede, f.rivale, -2); lega(f.rivale, f.erede, -1);
      pubblica(f.erede, Fama::confidenza, f.rivale, s_.luogo);
    }
    ricorda_lascito(f, n == RACCOGLI ? Cosa::ricordo : n == CONFORTA ? Cosa::rimorso : n == MANTIENI ? Cosa::promessa : Cosa::confidenza);
  }
  scorre(fine);
  return true;
}

// ---- Il tempo ------------------------------------------------------------------------------------------------------

Cielo Campagna::cielo(int ora) const {
  const std::uint32_t fascia = ora < 15 ? 0 : ora < 21 ? 1 : 2, n = sorte(7, 844);
  if (s_.turno().tempesta) {
    if (fascia == n % 3) return n % 5 == 0 ? Cielo::polvere : Cielo::temporale;
    return (n >> (5 + fascia)) % 3 ? Cielo::vento : Cielo::polvere;
  }
  return (n >> (4 + fascia * 3)) % 5 == 0 ? Cielo::vento : Cielo::sereno;
}

void Campagna::giornata_clima() {
  const Cielo pomeriggio = cielo(15);
  for (int i = 0; i < ABITANTI; ++i) {
    Abitante& r = s_.gente[u(i)];
    if (!r.animo.coraggio) r.animo = {0, r.trama.audace, r.trama.socievole};
    if (i < 6 || i == ELMER || r.intento != Intento::lavoro || r.tratta.a == r.tratta.da) continue;      // soccorsi e ronde non aspettano il bel tempo
    if (r.animo.tensione >= 3 && r.animo.coraggio <= 3 && accessibile(r.tratta.da)) {
      devia(i, r.tratta.da, Intento::riposo);
      ricorda(i, Cosa::rinuncia, -1, r.tratta.da);
    } else if (pomeriggio >= Cielo::polvere) {
      const int ritardo = pomeriggio == Cielo::temporale ? 25 : 15;
      r.tratta.parte += ritardo; r.tratta.arriva += ritardo;
      ricorda(i, Cosa::rinvio, -1, r.tratta.da);
    }
  }
}

void Campagna::notte_clima() {
  const bool brutto = cielo(15) >= Cielo::polvere;
  for (int i = 0; i < ABITANTI; ++i) {
    Abitante& r = s_.gente[u(i)];
    Animo& p = r.animo;
    const auto oggi = [&](std::initializer_list<Cosa> cose) {
      return std::any_of(r.diario.begin(), r.diario.end(), [&](const Memoria& m) { return m.giorno == s_.giorno && std::find(cose.begin(), cose.end(), m.cosa) != cose.end(); });
    };
    const bool colpo = oggi({Cosa::fuga, Cosa::lutto, Cosa::perso, Cosa::tradito, Cosa::disperso});
    const bool aiuta = oggi({Cosa::aiuta, Cosa::soccorso, Cosa::telefonata, Cosa::pompiere, Cosa::vivo});
    const bool sostegno = oggi({Cosa::aiutato, Cosa::conforto, Cosa::mano, Cosa::rimorso, Cosa::promessa, Cosa::riposo});
    const bool litigi = oggi({Cosa::scontro, Cosa::rottura}), fatica = brutto && tratta(i).a != tratta(i).da && r.intento != Intento::riparo;
    p.tensione = std::clamp(p.tensione + 2 * colpo + fatica + litigi - 2 * sostegno - (!colpo && !fatica && !litigi && s_.giorno % 2 == 0), 0, 6);
    const bool cresce = oggi({Cosa::pompiere, Cosa::soccorso, Cosa::salvo}) || (aiuta && p.tensione >= 3);
    p.coraggio = std::clamp(p.coraggio + cresce - (colpo && p.tensione >= 4), 1, 6);
    p.cuore = std::clamp(p.cuore + (oggi({Cosa::telefonata, Cosa::pompiere, Cosa::soccorso}) || (oggi({Cosa::aiutato}) && oggi({Cosa::aiuta}))) - oggi({Cosa::rottura, Cosa::tradito, Cosa::scontro}), 1, 5);
    r.trama.audace = p.coraggio; r.trama.socievole = p.cuore;
    if (p.tensione >= 4) r.umore = entro(r.umore - 1);
  }
}

// ---- Dopo il coprifuoco --------------------------------------------------------------------------------------------

int Campagna::strada_notturna(int da, int a) const { return orari_->minuti[u(FINESTRE[u(da)])][u(FINESTRE[u(a)])]; }

std::vector<Convegno> Campagna::convegni() const {
  Numeri aperti;
  for (int k = 0; k < 4; ++k) if (accessibile(FINESTRE[u(k)])) aperti.push_back(k);
  std::array<bool, ABITANTI> libero{};
  struct Candidato { int a, b, tipo; };
  std::vector<Candidato> candidati;
  const auto pesca = [&](int j, int k) { return sorte(j, 1800 + k); };
  for (int i = 0; i < ABITANTI; ++i) {
    const Abitante& r = s_.gente[u(i)];
    libero[u(i)] = dove_abitante(i) && r.energia > 0 && in_giro(r.intento) && std::none_of(r.diario.begin(), r.diario.end(), [&](const Memoria& m) {
      return m.giorno == s_.giorno && (m.cosa == Cosa::fuga || m.cosa == Cosa::serata || m.cosa == Cosa::congedo || m.cosa == Cosa::ospite || m.cosa == Cosa::lutto || m.cosa == Cosa::perso);
    });
    candidati.push_back({i, r.trama.compagno, 1});
  }
  std::stable_sort(candidati.begin(), candidati.end(), [&](const Candidato& x, const Candidato& y) { return pesca(x.a, 1) < pesca(y.a, 1); });
  if (pesca(0, 7) % 3) { const Numeri f = cerchi(2).front(); candidati.insert(candidati.begin(), {f[0], f[1], 0}); }
  std::vector<Convegno> v;
  const auto estrai = [&](std::uint32_t n) { const auto i = static_cast<std::ptrdiff_t>(n % aperti.size()); const int k = aperti[u(static_cast<int>(i))]; aperti.erase(aperti.begin() + i); return k; };
  for (const auto& [a, b, tipo] : candidati) {
    if (aperti.size() < 2 || (!v.empty() && pesca(0, 12) % 4 == 0)) break;
    if (!libero[u(a)] || !libero[u(b)]) continue;
    Convegno p;
    p.a = a; p.b = b; p.tipo = tipo;
    p.da = estrai(pesca(a, 2)); p.verso = estrai(pesca(b, 3));
    p.parte = 50 + 5 * static_cast<int>(pesca(a, 4) % 6); p.arriva = p.parte + strada_notturna(p.da, p.verso);
    p.fino = p.arriva + 45 + 5 * static_cast<int>(pesca(b, 5) % 5);
    v.push_back(p);
    libero[u(a)] = libero[u(b)] = false;
  }
  return v;
}

void Campagna::comincia_notte(int ritardo) {
  if (!(episodi_ & NOTTURNE)) { chiudi_giornata(); return; }
  auto incontri = convegni();
  if (!s_.uscita) { chiudi_convegni(incontri); chiudi_giornata(); return; }
  s_.uscita = false;
  Notte n;
  n.giorno = s_.giorno; n.ora = ritardo; n.convegni = std::move(incontri);
  for (int k = 3; k >= 0; --k) if (accessibile(FINESTRE[u(k)])) n.dove = k;
  n.agguato = static_cast<int>(sorte(8, 1920) % 4);
  s_.notte = std::move(n);
}

void Campagna::chiudi_convegni(const std::vector<Convegno>& v) {
  for (const Convegno& p : v) {
    if (p.scoperto || p.avvisato) continue;
    if (p.scelta == CUSTODISCI) { lega(p.a, p.b, 1); lega(p.b, p.a, 1); }
    else if (p.scelta != RIVELA && simpatia(p.a, p.b) > 0) { int& m = s_.gente[u(p.b)].umore; m = entro(m + 1); }
    if (p.ascoltato) ricorda(p.a, Cosa::convegno, p.b, FINESTRE[u(p.verso)]);
    if (p.seguito || p.ascoltato) { int& e = s_.gente[u(p.a)].energia; e = std::max(0, e - 1); }
  }
}

int Notte::stanchezza() const { return std::min(120, (ora >= 150 ? 60 : ora >= 100 ? 30 : 0) + fatica); }

void Campagna::risveglio() {
  if (s_.notti.empty() || s_.notti.back().giorno != s_.giorno - 1) return;
  Notte& n = s_.notti.back();
  if (ronda() && std::any_of(n.convegni.begin(), n.convegni.end(), [](const Convegno& p) { return p.scelta == RIVELA; })) { s_.contea.ronde.back().forza += 2; n.soffiata = true; }
  if (const int t = n.stanchezza()) spendi(t);
}

std::vector<Passo> Campagna::passi_notturni() const {
  std::vector<Passo> v;
  if (!s_.notte) return v;
  const Notte& n = *s_.notte;
  v.push_back({RIENTRA});
  const auto metti = [&](int id, int minuti, int quale = -1, int benzina = 0) { if (n.ora + minuti <= 180 && benzina <= s_.serbatoio) v.push_back({id, minuti, quale, benzina}); };
  for (int j = 0; j < 4; ++j) if (j != n.dove && accessibile(FINESTRE[u(j)])) {
    const int t = strada_notturna(n.dove, j);
    metti(IN_AUTO + j, t, -1, (t + 9) / 10);
    metti(A_PIEDI + j, t * 2 + (cielo(21) >= Cielo::polvere ? 10 : 0));
  }
  metti(ATTENDI, 10);
  if (!n.chiamato && std::any_of(n.convegni.begin(), n.convegni.end(), [&](const Convegno& p) { return n.ora + 10 < p.fino; })) metti(CENTRALINO, 10);
  for (int j = 0; j < static_cast<int>(n.convegni.size()); ++j) {
    const Convegno& p = n.convegni[u(j)];
    if (p.avvisato) continue;
    if (n.chiamato && n.ora + 10 <= p.parte) metti(METTI_IN_GUARDIA + j, 10, j);
    if (n.dove == p.da && n.ora <= p.parte && !p.seguito) metti(PEDINA, p.arriva - n.ora, j, (strada_notturna(p.da, p.verso) + 9) / 10);
    if (n.dove == p.verso && n.ora >= p.arriva && n.ora + 15 <= p.fino && !p.ascoltato && !p.scoperto) metti(ORIGLIA, 15, j);
    if (p.ascoltato && !p.scelta) {
      metti(CUSTODISCI + j, 5, j);
      if (n.dove == 1 && accessibile(STAR)) metti(RIVELA + j, 10, j);
    }
  }
  if (s_.serbatoio < 8 && (s_.contea.taniche || s_.contea.ricambi)) metti(FAI_IL_PIENO, 10);
  return v;
}

bool Campagna::esci(int id) {
  if (id == ESCI && !s_.notte) {
    if (s_.fase != Fase::giornata || (!s_.visita && !in_valle())) return false;
    s_.uscita = !s_.uscita;
    s_.registro.push_back(id);
    return true;
  }
  const auto passi = passi_notturni();
  const auto o = std::find_if(passi.begin(), passi.end(), [&](const Passo& p) { return p.id == id; });
  if (o == passi.end()) return false;
  Notte& n = *s_.notte;
  s_.registro.push_back(id);
  if (id == RIENTRA) {
    chiudi_convegni(n.convegni);
    s_.notti.push_back(std::move(n));
    s_.notte.reset();
    chiudi_giornata();
    return true;
  }
  n.ora += o->minuti;
  s_.serbatoio -= o->benzina;
  Riga riga{id, n.ora, o->quale};
  if (id >= IN_AUTO && id < A_PIEDI + 4) {
    n.dove = (id - IN_AUTO) % 4;
    if (id >= A_PIEDI && n.dove == n.agguato && !n.morso) { n.morso = riga.formiche = true; n.fatica += 30; }
  }
  if (id == CENTRALINO) n.chiamato = true;
  if (id == FAI_IL_PIENO) {
    if (s_.contea.taniche) { --s_.contea.taniche; s_.serbatoio = 8; }
    else { spendi(0); --s_.contea.ricambi; s_.serbatoio = std::min(8, s_.serbatoio + 3); }
  }
  if (o->quale >= 0) {
    Convegno& p = n.convegni[u(o->quale)];
    Abitante& r = s_.gente[u(p.a)];
    if (id == METTI_IN_GUARDIA || id == METTI_IN_GUARDIA + 1) {
      p.avvisato = true;
      ++r.confidenza; r.animo.tensione = std::max(0, r.animo.tensione - 1);
      lega(p.b, p.a, -1);
      ricorda(p.a, Cosa::avvertito, p.b, FINESTRE[u(p.da)]);
    } else if (id == PEDINA) { p.seguito = true; n.dove = p.verso; }
    else if (id == ORIGLIA) {
      if (!p.seguito && sorte(p.a, 1981) % 4 == 0) {
        p.scoperto = true;
        r.confidenza = std::max(0, r.confidenza - 1); r.umore = entro(r.umore - 1);
        n.fatica += 15;
        ricorda(p.a, Cosa::sorpreso, p.b, FINESTRE[u(p.verso)]);
        pubblica(p.a, Fama::spia, p.b, FINESTRE[u(p.verso)]);
      } else p.ascoltato = true;
    } else if (id < RIVELA) {
      p.scelta = CUSTODISCI;
      ++r.confidenza; r.animo.tensione = std::max(0, r.animo.tensione - 1);
      ricorda(p.a, Cosa::taciuto, p.b, FINESTRE[u(p.verso)]);
    } else {
      p.scelta = RIVELA;
      r.confidenza = 0; s_.gente[u(p.b)].umore = -3;
      lega(p.a, p.b, -2); lega(p.b, p.a, -1);
      pubblica(p.a, Fama::scandalo, p.b, STAR);
      ricorda(p.a, Cosa::rivelato, p.b, STAR);
    }
  }
  n.righe.push_back(riga);
  return true;
}

}  // namespace nucleo
