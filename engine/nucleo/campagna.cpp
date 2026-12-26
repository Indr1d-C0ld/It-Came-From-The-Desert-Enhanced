#include "nucleo/campagna.hpp"

#include <algorithm>

namespace nucleo {
namespace {

std::uint32_t mescola(std::uint32_t x, std::uint32_t piu = 0) { return x * 1664525u + 1013904223u + piu; }
// floor(x * n / 2^32), come il JavaScript
int porzione(std::uint32_t x, std::size_t n) { return static_cast<int>((static_cast<std::uint64_t>(x) * n) >> 32); }

struct Dado {
  std::uint32_t x;
  int tira(std::size_t n) { x = mescola(x); return porzione(x, n); }
  template <class V> void rimescola(V& a) {
    for (std::size_t i = a.size() - 1; i > 0; --i) std::swap(a[i], a[static_cast<std::size_t>(tira(i + 1))]);
  }
};

bool contiene(const std::vector<int>& v, int x) { return std::find(v.begin(), v.end(), x) != v.end(); }
std::size_t u(int i) { return static_cast<std::size_t>(i); }

}  // namespace

const char* nome(Fatto f) {
  static constexpr const char* n[] = {"clue", "guard", "shot", "aid", "ammo", "repair", "battery", "wait", "silence", "night", "verdict", "finish", "pact", "reply", "cut", "ward", "road", "blade", "fire", "flight", "front", "breach", "overrun", "evac", "valley", "kbug", "road", "fuel", "watch", "colony", "ties", "case", "echo", "town", "neighbor", "alarm", "rumor", "home", "neptune", "report"};
  return n[static_cast<int>(f)];
}

Campagna::Campagna(const Orari& orari, std::uint32_t seme, unsigned episodi) : orari_(&orari), episodi_(episodi) {
  s_.seme = seme;
  Dado d{seme + 17};
  for (int i = 0; i < 6; ++i) d.tira(3);
  for (std::size_t a = 0; a < 3; ++a) {
    std::vector<int> ordine{0, 1, 2, 3, 4}, voci{0, 1, 2, 3, 4}, pericoli{1, 1, 1, 2, 2};
    d.rimescola(ordine);
    s_.risposte[a] = ordine.back();
    ordine.pop_back();
    d.rimescola(voci);
    d.rimescola(pericoli);
    for (std::size_t i = 0; i < 5; ++i) {
      const std::size_t g = a * 5 + i;
      std::vector<int> aperti;
      for (int l = 0; l < LUOGHI; ++l) if (orari[g][u(l)][0] != ASSENTE) aperti.push_back(l);
      Turno t{};
      t.luogo = aperti[u(d.tira(aperti.size()))];
      t.contatto = voci[i];
      t.danno = pericoli[i];
      t.zona = d.tira(3);
      t.scadenza = d.tira(3) == 0 ? 15 : 21;
      t.indizio = ordine[i % 4];
      t.tempesta = d.tira(2);
      s_.giorni[g] = t;
    }
  }
  // Tre fili, uno per atto: la promessa del primo giorno matura due giorni dopo
  std::vector<int> liberi{0, 1, 2, 3, 4};
  std::uint32_t z = seme + 103;
  for (std::size_t a = 0; a < 3; ++a) {
    for (int j = 0; j < 4; ++j) z = mescola(z);
    const auto i = z % liberi.size();
    const int chi = liberi[i];
    liberi.erase(liberi.begin() + static_cast<std::ptrdiff_t>(i));
    const std::size_t g = a * 5;
    for (std::size_t k = g; k < g + 5; ++k) if (s_.giorni[k].contatto == chi) { std::swap(s_.giorni[k].contatto, s_.giorni[g].contatto); break; }
    s_.fili.push_back({chi});
  }
  for (int l = 0; l < LUOGHI; ++l) if (orari.posti[u(l)].visibile) visibili_.push_back(l);
  if (episodi_ & LEGAMI) prepara_legami();
  if (episodi_ & VALLE) giornata_valle();
}

const Filo* Campagna::filo_aperto() const {
  if (s_.fase != Fase::giornata || s_.ora != 9) return nullptr;
  const Filo& q = s_.fili[u(s_.atto())];
  if (s_.giorno % 5 == 0 && q.via < 0) return &q;
  if (s_.giorno % 5 == 2 && q.risposta < 0) return &q;
  return nullptr;
}

// Il quarto giorno, se una delle prime tre notti ha fatto danni; o dopo uno schianto
bool Campagna::ricoverato() const {
  return s_.incidente || s_.ferito || s_.intossicato || ((episodi_ & MELVILLE) && s_.fase == Fase::giornata && s_.giorno == 3 && s_.ora == 9 && s_.ricovero < 0 && s_.notti_salve < 3);
}

// Sei mattine su quindici il territorio di Ice taglia la strada: la sfida c'è solo se il viaggio ne attraversa il confine
std::optional<Viaggio> Campagna::viaggio() const {
  static const std::array<std::vector<int>, GIORNI> ZONE{{{}, {}, {}, {}, {}, {6, 22, 27, 39}, {}, {}, {6}, {21, 22}, {20, 7}, {6, 22, 27, 39}, {}, {12, 16, 17, 18, 19, 20, 7}, {}}};
  const auto& zona = ZONE[u(s_.giorno)];
  if (!(episodi_ & ICE) || zona.empty() || s_.lama || s_.ora != 9 || s_.fase != Fase::giornata || s_.incidente || s_.intossicato || filo_aperto() || (!s_.duelli.empty() && s_.duelli.back().giorno == s_.giorno)) return std::nullopt;
  static const std::vector<int> CASA{24, 28, 32};
  const auto& mete = contiene(zona, s_.luogo) ? CASA : zona;
  return Viaggio{s_.luogo, mete[(s_.seme + u(s_.giorno) + u(s_.notti_salve)) % mete.size()]};
}

// Dopo una sfida in auto, dalla mattina seguente, una volta sola: e chiude i conti anche sulla strada
bool Campagna::duello() const {
  return (episodi_ & LAMA) && s_.fase == Fase::giornata && s_.ora == 9 && !s_.lama && !ricoverato() && !filo_aperto() && !s_.duelli.empty() && s_.duelli.back().giorno < s_.giorno;
}

// Dal secondo giorno, una volta sola, se c'è posto per una carica in più
bool Campagna::incendio() const {
  return (episodi_ & FUOCO) && s_.giorno >= 1 && s_.fase == Fase::giornata && s_.ora == 9 && !s_.incendio && s_.cariche < 4 && !ricoverato() && !filo_aperto();
}

// Una volta per atto, mattina o pomeriggio, finché il raid di stasera è ancora da fermare. Non consuma tempo
bool Campagna::volo() const {
  return (episodi_ & VOLO) && da_difendere() && std::none_of(s_.voli.begin(), s_.voli.end(), [&](const Ricognizione& v) { return v.atto == s_.atto(); });
}

// Una volta per atto anche i carri. Costano un turno
bool Campagna::convoglio() const { return (episodi_ & FRONTE) && da_difendere(); }

bool Campagna::da_difendere() const {
  return s_.fase == Fase::giornata && !(s_.fatto_oggi & 34) && s_.turno().danno > 0 && !filo_aperto() && !ricoverato() && !interruzione() &&
         std::none_of(s_.fronti.begin(), s_.fronti.end(), [&](const Battaglia& b) { return b.atto == s_.atto(); });
}

int Campagna::jet() const { return 2 + std::any_of(s_.voli.begin(), s_.voli.end(), [&](const Ricognizione& v) { return v.atto == s_.atto() && v.esito == VOLO_RIUSCITO; }); }

const Breccia* Campagna::incursione() const {
  const auto b = std::find_if(s_.brecce.begin(), s_.brecce.end(), [&](const Breccia& q) { return q.giorno == s_.giorno; });
  return b == s_.brecce.end() ? nullptr : &*b;
}

// Una volta sola, mattina o pomeriggio. Non consuma tempo
bool Campagna::soccorso() const {
  const Breccia* b = incursione();
  return b && !b->esito && s_.fase == Fase::giornata && !filo_aperto() && !interruzione() && !ricoverato();
}

// La sera: l'incursione di oggi, se nessuno l'ha fermata; poi un raid che ha fatto danni, o una colonia in forza, può aprirne una per domani
void Campagna::dilaga(int colpo) {
  if (!(episodi_ & SOCCORSO)) return;
  if (const Breccia* b = incursione(); b && b->esito != SOCCORSO_RIUSCITO) {
    int& zona = s_.distretti[u(b->zona)];
    zona = std::max(0, zona - 1);
    segna(Fatto::invasa, {b->zona, b->chi});
  }
  if ((!colpo && s_.colonia < 1) || s_.giorno == GIORNI - 1 || std::any_of(s_.brecce.begin(), s_.brecce.end(), [&](const Breccia& q) { return q.atto == s_.atto(); })) return;
  const int da = s_.turno().zona;
  const Turno& domani = s_.giorni[u(s_.giorno + 1)];
  int zona = -1;
  for (int i = 0; i < 3; ++i) if (i != da && i != domani.zona && (zona < 0 || s_.distretti[u(i)] > s_.distretti[u(zona)])) zona = i;
  if (zona < 0 || !s_.distretti[u(zona)]) return;
  s_.brecce.push_back({s_.atto(), s_.giorno + 1, zona, domani.contatto});
  segna(Fatto::breccia, {da, zona, domani.contatto});
}

int Campagna::foto() const {
  for (auto v = s_.voli.rbegin(); v != s_.voli.rend(); ++v) if (v->esito == VOLO_RIUSCITO) return v->giorno;
  return -1;
}

int Campagna::diagnosi() const {
  if (s_.intossicato) return 6;
  if (s_.ferito) return 2;
  if (s_.incidente) return 3;
  if (!s_.tagli.empty() && !s_.tagli[0].scelta) return 12;                                                          // l'anomalia inseguita nel deserto
  if (std::any_of(s_.eventi.begin(), s_.eventi.end(), [](const Evento& e) { return e.fatto == Fatto::centro; })) return 13;   // la linea di tiro
  if (!s_.distretti[1]) return 15;                                                                                 // la battaglia nelle strade
  return s_.notti_salve < 3 ? 1 : 0;
}

bool Campagna::interruzione() const {
  return s_.fase == Fase::giornata && s_.giorno % 5 == 1 && s_.ora == 15 && static_cast<int>(s_.tagli.size()) == s_.atto();
}

int Campagna::bobina() const {
  const int a = s_.atto();
  const Filo& f = s_.fili[u(a)];
  std::vector<int> restano;
  for (int i = 0; i < 6; ++i)
    if (std::none_of(s_.tagli.begin(), s_.tagli.end(), [&](const Taglio& t) { return t.bobina == i; })) restano.push_back(i);
  std::uint32_t r = s_.seme + 17;
  const auto giro = [&](int n) { r = mescola(r, static_cast<std::uint32_t>(n) * 971u); };
  giro(a); giro(std::max(0, f.via)); giro(f.aiutato); giro(s_.notti_salve);
  for (const Taglio& t : s_.tagli) giro(t.scelta);
  for (int i = 0; i < 3; ++i) r = mescola(r);
  return restano[u(porzione(r, restano.size()))];
}

int Campagna::distretto_debole() const { return static_cast<int>(std::min_element(s_.distretti.begin(), s_.distretti.end()) - s_.distretti.begin()); }

bool Campagna::pista_aperta() const {
  return (*orari_)[u(s_.giorno)][u(s_.turno().luogo)][s_.ora == 9 ? 0 : 1] >= 0;
}

int Campagna::danno_previsto() const {
  if (s_.fatto_oggi & 32) return 0;
  const bool ritirata = std::any_of(s_.fronti.begin(), s_.fronti.end(), [&](const Battaglia& b) { return b.giorno == s_.giorno && b.esito == CONVOGLIO_PERSO; });
  const bool ronda_tiene = ronda() && ronda()->esito == TIENE;
  return std::max(0, s_.turno().danno - ronda_tiene - ((s_.fatto_oggi & 2) && !ritirata ? 1 : 0));
}

std::vector<int> Campagna::scelte() const {
  if (s_.fase == Fase::conclusa) return {};
  if (s_.notte) {
    std::vector<int> v;
    for (const Passo& p : passi_notturni()) v.push_back(p.id);
    return v;
  }
  if (s_.visita) return {SALUTA};
  if (ricoverato()) return {RESTA, EVASO, EVASO_KIT};
  if (interruzione()) return {REGISTRA, CONTIENI};
  if (const Filo* q = filo_aperto()) {
    if (q->via < 0) return {PATTO, PATTO + 1};
    if (q->aiutato || s_.cariche) return {RITORNO, RITORNO + 1};
    return {RITORNO + 1};
  }
  if (s_.fase == Fase::finale) return {NIDO, PONTE_AEREO, BARRICATE};
  const auto& noti = s_.indizi[u(s_.atto())];
  std::vector<int> v;
  if (s_.fase == Fase::prova) {
    for (int i = 0; i < 5; ++i) if (!contiene(noti, i)) v.push_back(RISPOSTA + i);
    return v;
  }
  const Turno& d = s_.turno();
  const int m = s_.fatto_oggi;
  const bool nuovo = !contiene(noti, d.indizio);
  if (!(m & 1) && pista_aperta() && nuovo) v.push_back(INDAGA);
  if (!(m & 34)) { v.push_back(PRESIDIA); v.push_back(MIRA); }
  if (!(m & 4) && s_.ora < d.scadenza) v.push_back(AIUTA);
  if (!(m & 8) && s_.cariche < 4) v.push_back(RIFORNISCI);
  if (!(m & 16) && std::any_of(s_.distretti.begin(), s_.distretti.end(), [](int n) { return n < 4; })) v.push_back(RIPARA);
  if (s_.cariche > 0 && !(m & 34)) v.push_back(MINA);
  if (!(m & 64) && s_.fiducia[u(d.contatto)] >= 1 && nuovo) v.push_back(TELEFONA);
  v.push_back(ASPETTA);
  if (const auto q = mosse_nettuno(); !q.empty()) v.insert(v.end(), q.begin(), q.end());
  if (incendio()) v.insert(v.end(), {FUOCO_SPENTO, FUOCO_PERSO, QUADERNO_SALVO, QUADERNO_PERSO});
  if (soccorso()) v.insert(v.end(), {SOCCORSO_RIUSCITO, SOCCORSO_PERSO});
  if (volo()) v.insert(v.end(), {VOLO_RIUSCITO, VOLO_PERSO});
  if (convoglio()) v.insert(v.end(), {CONVOGLIO_SALVO, CONVOGLIO_FERITO, CONVOGLIO_PERSO});
  if (duello()) v.insert(v.end(), {LAMA_VINTA, LAMA_PERSA, LAMA_PARI});
  if (viaggio()) v.insert(v.end(), {ICE_STERZA, HAI_CEDUTO, IMPATTO});
  return v;
}

void Campagna::segna(Fatto f, std::vector<int> dati) { s_.eventi.push_back({s_.giorno, adesso(), f, std::move(dati)}); }

void Campagna::avanza() {
  if (s_.giorno == GIORNI - 1) { s_.fase = Fase::finale; s_.luogo = 16; return; }
  ++s_.giorno;
  s_.ora = 9;
  s_.fatto_oggi = 0;
  s_.fase = Fase::giornata;
  if ((episodi_ & EQUILIBRIO) && s_.giorno % 5 == 0) adatta_colonia();
  if (episodi_ & REFERTO) referto();
  s_.luogo = pista_aperta() ? s_.turno().luogo : 24;
  if (s_.contea.base) s_.luogo = s_.contea.base;
  if (episodi_ & VALLE) giornata_valle();
}

// Una città quasi intatta attira raid più forti, una città in ginocchio li attira meno. Si decide una volta per atto, così le previsioni valgono
void Campagna::adatta_colonia() {
  constexpr int FORTE = 9, DEBOLE = 4;             // su 12 punti di distretto; misurati con engine/strumenti/equilibrio.cpp
  const int salute = s_.distretti[0] + s_.distretti[1] + s_.distretti[2];
  s_.colonia = salute >= FORTE ? 1 : salute <= DEBOLE ? -1 : 0;
  for (int g = s_.giorno; g < s_.giorno + 5; ++g) { int& danno = s_.giorni[u(g)].danno; danno = std::clamp(danno + s_.colonia, 1, 3); }
}

void Campagna::incontro(int id) {
  const int a = s_.atto();
  Filo& q = s_.fili[u(a)];
  Turno& oggi = s_.giorni[u(s_.giorno)];
  Turno& domani = s_.giorni[u(s_.giorno + 1)];
  int& fiducia = s_.fiducia[u(q.chi)];
  if (id < RITORNO) {
    q.via = id - PATTO;
    if (q.via == 0) {                              // il convoglio attira altrove il raid di domani
      domani.zona = (domani.zona + 1) % 3;
      domani.danno = 1;
    } else {
      s_.cariche = std::min(4, s_.cariche + 1);
      domani.danno = 2;
    }
    segna(Fatto::patto, {a, q.via});
  } else {
    q.risposta = id - RITORNO;
    if (q.risposta == 0) {
      if (!q.aiutato) --s_.cariche;
      ++fiducia;
      oggi.danno = 1;
    } else {
      int& debole = s_.distretti[u(distretto_debole())];
      debole = std::min(4, debole + 1);
      auto& noti = s_.indizi[u(a)];
      if (!contiene(noti, oggi.indizio)) noti.push_back(oggi.indizio);
      fiducia = std::max(0, fiducia - 1);
      if (q.via == 0) domani.zona = oggi.zona;
      else domani.danno = 2 + domani.delta;
    }
    segna(Fatto::ritorno, {a, q.risposta});
  }
  s_.luogo = LUOGO_CONTATTO[u(q.chi)];
}

void Campagna::taglia(int scelta) {
  const int id = bobina();
  Turno& raid = s_.giorni[u(s_.atto() * 5 + 3)];
  raid.delta = scelta ? -1 : 1;
  raid.danno += raid.delta;
  s_.tagli.push_back({id, scelta});
  s_.luogo = LUOGO_BOBINA[u(id)];
  segna(Fatto::bobina, {id, scelta});
}

bool Campagna::scegli(int id) {
  if (s_.notte || id == ESCI) return (episodi_ & NOTTURNE) && esci(id);
  if (s_.visita) return serata(id);
  if (id >= LASCITO && id < LASCITO + 30) return (episodi_ & EREDITA) && onora(id);
  if (id >= INCHIESTA && id < INCHIESTA + 30) return (episodi_ & OMBRE) && insegui(id);
  if (id >= FASCICOLO && id < FASCICOLO + 10 * ABITANTI) return (episodi_ & REPERTI) && indaga(id);
  if (id >= INVITA && id < INVITA + ABITANTI) return (episodi_ & VISITE) && invita(id - INVITA);
  if (id >= VOCE) return (episodi_ & VOCI) && riferisci(id);
  if (id >= RISCUOTI) return (episodi_ & VOCI) && id < RISCUOTI + ABITANTI && riscuoti(id - RISCUOTI);
  if (id >= ROGO_SPENTO) return (episodi_ & ROGHI) && id <= ISOLA && agisci_rogo(id);
  if (id >= CAMBIA_RISERVA && id < CONSEGNA + 50) return (episodi_ & LEGAMI) && (id < ASCOLTA ? agisci_legami(id) : gesto(id));
  if (id >= VAI && id < VAI_VIA + LUOGHI) return (episodi_ & VALLE) && agisci(id);
  const bool discesa = s_.fase == Fase::finale && id >= NIDO_VINTO && id <= 27;
  if (!discesa) {
    const auto possibili = scelte();
    if (!contiene(possibili, id)) return false;
  }
  s_.registro.push_back(id);
  if (id >= CHIAVE && id <= JACKIE_PARLA) { nettuno(id); return true; }
  if (id == REGISTRA || id == CONTIENI) { taglia(id - REGISTRA); return true; }
  if (id >= PATTO && id < REGISTRA) { incontro(id); return true; }
  if (id >= RESTA && id <= EVASO_KIT) {
    s_.ricovero = id;
    s_.incidente = s_.ferito = s_.intossicato = false;
    s_.luogo = LUOGO_OSPEDALE;
    if (id == RESTA) s_.ora = 15;
    if (id == EVASO_KIT) { int& debole = s_.distretti[u(distretto_debole())]; debole = std::min(4, debole + 1); }
    segna(Fatto::ricovero, {id});
    return true;
  }

  if (id >= ICE_STERZA && id <= IMPATTO) {
    const Viaggio v = *viaggio();
    s_.duelli.push_back({s_.giorno, v.da, v.a, id});
    s_.luogo = v.a;
    if (id == ICE_STERZA) {
      s_.cariche = std::min(4, s_.cariche + 1);
      int& danno = s_.giorni[u(s_.giorno)].danno;
      danno = std::max(0, danno - 1);
    } else if (id == HAI_CEDUTO) s_.ora = 15;
    else s_.incidente = true;
    segna(Fatto::sfida, {id, v.da, v.a});
    return true;
  }

  if (id >= LAMA_VINTA && id <= LAMA_PARI) {
    s_.lama = id;
    s_.luogo = LUOGO_DRIVE_IN;
    if (id == LAMA_VINTA) {
      ++s_.fiducia[2];                             // Ken ha visto tutto
      s_.giorni[u(s_.giorno)].danno = 0;
    } else if (id == LAMA_PERSA) s_.ferito = true;
    else s_.ora = 15;
    segna(Fatto::lama, {id});
    return true;
  }

  if (id == SOCCORSO_RIUSCITO || id == SOCCORSO_PERSO) {
    Breccia& b = *std::find_if(s_.brecce.begin(), s_.brecce.end(), [&](const Breccia& q) { return q.giorno == s_.giorno; });
    b.esito = id;
    if (id == SOCCORSO_RIUSCITO) {
      ++s_.fiducia[u(b.chi)];
      s_.fatto_oggi |= 4;                            // vale come l'aiuto di oggi
      if (s_.giorno % 5 == 0) s_.fili[u(s_.atto())].aiutato = true;
    }
    segna(Fatto::soccorso, {b.chi, id});
    return true;
  }

  if (id == VOLO_RIUSCITO || id == VOLO_PERSO) {
    s_.voli.push_back({s_.atto(), id, s_.giorno});
    segna(Fatto::volo, {id});
    return true;
  }

  if (id >= FUOCO_SPENTO && id <= QUADERNO_PERSO) {  // non consuma la mattina, se va bene
    s_.incendio = id;
    if (id == FUOCO_SPENTO || id == QUADERNO_SALVO) {
      ++s_.cariche;
      if (id == QUADERNO_SALVO) ++s_.fiducia[3];
    } else s_.intossicato = true;
    if (episodi_ & PISTE) dopo_incendio(!s_.intossicato);
    segna(Fatto::incendio, {id});
    return true;
  }

  const Turno d = s_.turno();
  const int a = s_.atto(), chi = d.contatto;
  int& zona = s_.distretti[u(d.zona)];
  if (s_.fase == Fase::prova) {
    const bool giusta = s_.risposte[u(a)] == id - RISPOSTA;
    s_.prove.push_back(giusta);
    segna(Fatto::verdetto, {a, id - RISPOSTA, giusta});
    if (giusta) s_.cariche = std::min(4, s_.cariche + 1);
    else zona = std::max(0, zona - 2);
    avanza();
    return true;
  }
  if (s_.fase == Fase::finale) {
    if (discesa) s_.spedizione = id == NIDO_PERSO ? -1 : 1;
    if (id > NIDO_PERSO) s_.soccorsi = id - NIDO_PERSO;
    s_.via_finale = discesa ? 0 : id - NIDO;
    s_.fase = Fase::conclusa;
    s_.luogo = std::array{16, 21, 38}[u(s_.via_finale)];
    segna(Fatto::fine, {finale()});
    return true;
  }
  if (id < CONVOGLIO_SALVO) s_.fatto_oggi |= 1 << id;
  int& fiducia = s_.fiducia[u(chi)];
  switch (id) {
    case CONVOGLIO_SALVO: case CONVOGLIO_FERITO: case CONVOGLIO_PERSO:
      s_.fronti.push_back({a, s_.giorno, d.zona, id});
      s_.fatto_oggi |= id == CONVOGLIO_SALVO ? 34 : 2;
      s_.luogo = LUOGO_DISTRETTO[u(d.zona)];
      segna(Fatto::fronte, {id, d.zona});
      break;
    case INDAGA:
    case TELEFONA:
      s_.indizi[u(a)].push_back(d.indizio);
      s_.luogo = id == TELEFONA ? 28 : d.luogo;
      segna(Fatto::indizio, {a, d.indizio, id == TELEFONA ? chi : -1, d.luogo});
      if (id == TELEFONA) --fiducia;
      break;
    case MIRA:
      s_.fatto_oggi |= 34;
      segna(Fatto::centro);
      [[fallthrough]];
    case PRESIDIA:
      s_.luogo = LUOGO_DISTRETTO[u(d.zona)];
      segna(Fatto::presidio, {d.zona});
      break;
    case AIUTA:
      s_.luogo = LUOGO_CONTATTO[u(chi)];
      ++fiducia;
      if (s_.giorno % 5 == 0) s_.fili[u(a)].aiutato = true;
      segna(Fatto::aiuto, {chi, fiducia});
      break;
    case RIFORNISCI:
      ++s_.cariche;
      s_.luogo = 22;
      segna(Fatto::cariche, {s_.cariche});
      break;
    case RIPARA: {
      const int j = distretto_debole();
      ++s_.distretti[u(j)];
      s_.luogo = LUOGO_DISTRETTO[u(j)];
      segna(Fatto::riparazione, {j});
      break;
    }
    case MINA:
      --s_.cariche;
      s_.luogo = 22;
      segna(Fatto::mine, {d.zona});
      break;
    default:
      segna(Fatto::attesa);
      s_.luogo = 24;
  }
  if (id == MINA || id == TELEFONA) return true;   // costano risorse, non tempo
  if (s_.ora == 9) { s_.ora = 15; return true; }

  if (episodi_ & VALLE) scorre(20 * 60);
  s_.ora = 21;
  if (episodi_ & PAESE) notte_paese();
  if (episodi_ & ROGHI) notte_rogo();
  if (episodi_ & VOCI) notte_voci();
  if (episodi_ & VISITE) notte_cerchi();
  if (episodi_ & OMBRE) notte_ombre();
  if (episodi_ & EREDITA) notte_lasciti();
  if (episodi_ & CLIMA) notte_clima();
  if (episodi_ & NASTRI) notte_nastri();
  if (!(s_.fatto_oggi & 4) && fiducia > 0) { --fiducia; segna(Fatto::silenzio, {chi}); }
  const int colpo = danno_previsto();
  zona = std::max(0, zona - colpo);
  if (const Breccia* b = incursione(); !colpo && (!b || b->esito == SOCCORSO_RIUSCITO)) ++s_.notti_salve;
  segna(Fatto::notte, {d.zona, colpo});
  dilaga(colpo);
  if (!s_.invito || !apri_visita()) comincia_notte(0);
  return true;
}

void Campagna::chiudi_giornata() {
  if (s_.giorno % 5 == 4) { s_.fase = Fase::prova; s_.luogo = std::array{1, 28, 16}[u(s_.atto())]; }
  else avanza();
}

int Campagna::finale() const {
  const auto quanti = [](const auto& v) { return std::count_if(v.begin(), v.end(), [](int n) { return n > 0; }); };
  const auto interi = quanti(s_.distretti), alleati = quanti(s_.fiducia);
  const auto risolte = std::count(s_.prove.begin(), s_.prove.end(), true);
  if (s_.spedizione == -1) return 2;
  if (s_.spedizione == 1 && risolte < 3) return 1;
  if (s_.via_finale == 0) return risolte == 3 ? (interi == 3 && alleati >= 3 ? 0 : 1) : 2;
  if (s_.via_finale == 1) return alleati >= 2 ? 3 : 4;
  return interi >= 2 && s_.cariche >= 2 ? 5 : 6;
}

int Campagna::nastri() const { return static_cast<int>(std::count_if(s_.tagli.begin(), s_.tagli.end(), [](const Taglio& t) { return !t.scelta; })); }
bool Campagna::segreto() const { return nastri() == 3 && s_.spedizione == 1 && s_.soccorsi == 3; }

std::optional<Campagna> Campagna::riprendi(const Orari& orari, std::uint32_t seme, const std::vector<int>& registro, unsigned episodi) {
  if (seme > 999999) return std::nullopt;
  Campagna c(orari, seme, episodi);
  for (const int id : registro) if (!c.scegli(id)) return std::nullopt;
  return c;
}

std::string impronta(const Campagna& c) {
  const Stato& s = c.stato();
  std::string o;
  const auto n = [&](long v) { o += std::to_string(v); o += ','; };
  const auto lista = [&](const auto& v) { for (const auto x : v) n(x); o += ';'; };
  n(s.seme); n(s.giorno); n(s.ora); n(static_cast<int>(s.fase)); n(s.fatto_oggi); n(s.notti_salve); n(s.cariche); n(s.luogo);
  n(s.via_finale); n(s.spedizione); n(s.soccorsi); n(s.ricovero); n(s.incidente); n(s.lama); n(s.ferito); n(s.incendio); n(s.intossicato);
  o += ';';
  lista(s.registro); lista(s.risposte); lista(s.fiducia); lista(s.distretti); lista(s.prove);
  for (const auto& i : s.indizi) lista(i);
  for (const auto& t : s.giorni) lista(std::array{t.luogo, t.contatto, t.danno, t.zona, t.scadenza, t.indizio, t.tempesta, t.delta});
  for (const auto& f : s.fili) lista(std::array{f.chi, f.via, f.risposta, static_cast<int>(f.aiutato)});
  for (const auto& t : s.tagli) lista(std::array{t.bobina, t.scelta});
  for (const auto& d : s.duelli) lista(std::array{d.giorno, d.da, d.a, d.esito});
  for (const auto& v : s.voli) lista(std::array{v.atto, v.esito});
  for (const auto& b : s.fronti) lista(std::array{b.atto, b.giorno, b.zona, b.esito});
  for (const auto& b : s.brecce) lista(std::array{b.atto, b.giorno, b.zona, b.chi, b.esito});
  for (const auto& e : s.eventi) if (e.fatto != Fatto::rogo && e.fatto != Fatto::voce && e.fatto != Fatto::casa) { n(e.giorno); n(e.minuto); o += nome(e.fatto); o += ':'; lista(e.dati); }
  if (c.episodi() & NETTUNO) lista(std::array{s.nettuno.via, s.nettuno.duello, static_cast<int>(s.nettuno.trovata)});
  lista(c.scelte());
  if (c.episodi() & VALLE) {
    const Contea& k = s.contea;
    const Bollettino& b = k.oggi;
    lista(std::array{b.squadra, b.riserva, b.chiuso, b.arrivo, b.scadenza, b.precedenza, b.perso, b.incontrato, static_cast<int>(b.crisi), static_cast<int>(b.arrivata), static_cast<int>(b.finito)});
    for (const auto& r : b.rotte) lista(r);
    lista(b.luoghi); lista(b.storie); lista(b.distretti);
    for (const Esito e : b.esiti) n(static_cast<int>(e));
    lista(std::array{k.intralcio.x, k.intralcio.y, k.intralcio.raggio, k.intralcio.tipo, k.intralcio.ritardo, k.intralcio.luogo, static_cast<int>(k.intralcio.sgombro)});
    for (const Tratta& t : k.tratte) lista(std::array{t.da, t.a, t.parte, t.arriva});
    lista(k.uscite); n(k.aiuti); n(k.perse); n(k.riserve); n(static_cast<long>(k.storia.size()));
    n(k.ricambi); n(k.base); n(c.spesi()); lista(k.usati); lista(k.visti); n(k.elmer); n(k.taniche); lista(k.ritiri);
    if (const Ronda* r = c.ronda()) lista(std::array{r->giorno, r->chi, r->luogo, r->livello, r->serve, r->forza, r->prima, r->esito, static_cast<int>(r->carica), static_cast<int>(r->muro)});
    if (const Colonna* w = c.colonna()) {
      lista(std::array{w->giorno, w->da, w->a, w->minuti, w->livello, w->piano, static_cast<int>(w->esca), static_cast<int>(w->mancata), static_cast<int>(w->tagliata), w->esito});
      n(k.tana); n(k.esca); lista(k.occupati);
      for (const int l : c.visibili()) n(k.sicuro[static_cast<std::size_t>(l)]);
    }
    lista(c.azioni());
    const Percorso p = c.percorso(c.visibili()[s.registro.size() % c.visibili().size()]);
    lista(std::array{p.diretto, p.minuti, p.via});
    for (int i = 0; i < 5; ++i) n(c.dove(i));
    if (c.episodi() & LEGAMI) {
      for (const Coppia& q : s.coppie) lista(std::array{q.a, q.b, q.intesa, q.insieme, q.debitore, q.parlato});
      for (const Nota& q : s.note) lista(std::array{q.giorno, q.chi, q.con, static_cast<int>(q.cosa), q.luogo});
      n(s.favori); n(b.cambiata); n(b.parlato); n(b.saldato);
      lista(c.gesti());
    }
    for (const Nastro& f : s.nastri) {
      lista(std::array{f.tipo, f.a, f.b, f.luogo, f.vero, f.scadenza, f.prova, f.modo, f.scelta, static_cast<int>(f.giusta), f.giorno, f.guadagno, f.intesa});
      const Eco& e = f.eco;
      if (e.giorno >= 0) lista(std::array{e.giorno, e.luogo, static_cast<int>(e.radar), static_cast<int>(e.pronto), static_cast<int>(e.esito), static_cast<int>(e.uso), e.guadagno, e.bocca, e.speso, e.recuperato});
    }
    if (c.episodi() & LEGAMI) lista(s.gallerie);
    for (int i = 0; i < static_cast<int>(s.gente.size()); ++i) {
      const Abitante& r = s.gente[u(i)];
      const Tratta& t = c.tratta(i);
      for (const auto& [j, v] : r.legami) { n(j); n(v); }
      lista(std::array{r.umore, r.energia, r.progresso, r.meta, r.confidenza, t.da, t.a, t.parte, t.arriva, static_cast<int>(r.intento), r.amico, r.rivale, c.dove_abitante(i)});
      lista(std::array{r.ascoltato, r.aiutato, r.scritto, r.consegnato, r.confidato, r.conflitto, r.mantenuto, r.finito, r.dono, static_cast<int>(r.tradito), static_cast<int>(r.diario.size())});
      for (std::size_t g = r.diario.size() > 3 ? r.diario.size() - 3 : 0; g < r.diario.size(); ++g) { const Memoria& m = r.diario[g]; lista(std::array{m.giorno, static_cast<int>(m.cosa), m.chi, m.luogo}); }
      if (const Trama& q = r.trama; q.compagno >= 0) lista(std::array{q.compagno, q.tema, q.giorno, q.inizio, q.buona, q.audace, q.socievole, q.indizio, static_cast<int>(q.esito)});
      if (c.episodi() & VOCI) {
        lista(std::array{r.favori, static_cast<int>(r.geloso), c.opinione(i)});
        for (const Versione& v : r.voci) lista(std::array{v.notizia, v.da, v.giorno, v.modo, static_cast<int>(v.certa), static_cast<int>(v.coperta), static_cast<int>(v.storta), v.chiesta, v.prima});
      }
    }
    if (c.episodi() & VISITE) for (int i = 0; i < ABITANTI; ++i) {
      const Abitante& r = s.gente[u(i)];
      lista(std::array{r.scosso, static_cast<int>(r.trama.foto), r.casa.giorno, static_cast<int>(r.casa.ospite)});
      lista(r.casa.viste);
      if (const Fascicolo& f = r.fascicolo; f.aperto) {
        const Tragitto t = c.strada_breve(r.trama.indizio, f.a);
        lista(std::array{f.a, f.partenza, f.arrivo, f.foto, f.lettera, f.tentativi, static_cast<int>(f.risolto), f.preso_il, f.chiuso, f.finito, f.meta, f.aiuto, f.dopo, static_cast<int>(c.alibi_regge(i)), t.minuti});
        lista(t.via);
      }
    }
    if (s.invito) lista(std::array{s.invito->chi, s.invito->luogo});
    if (s.visita) { lista(std::array{s.visita->chi, s.visita->luogo, static_cast<int>(s.visita->ospite)}); lista(s.visita->viste); }
    for (const Ombra& f : s.ombre) lista(std::array{f.giorno, f.legame, f.testimone, f.protetto, f.accusato, f.segugio, f.luogo, static_cast<int>(f.mente), f.merce, f.targa, f.domande, static_cast<int>(f.tregua), f.rifugio,
                                                    f.registro_da, f.registro_il, f.copia_da, f.copia_il, f.chiusa, f.chiusa_il, f.chiusa_da, f.resa, c.scadenza_ombra(f)});
    for (const Lascito& f : s.lasciti) lista(std::array{f.erede, f.rivale, f.casa, static_cast<int>(f.stato), static_cast<int>(f.come), f.viaggio, f.termine, f.saputo, f.ripreso, f.rancore, f.preso, f.conforto, f.fine, f.finito, f.compenso});
    if (c.episodi() & CLIMA) {
      lista(std::array{static_cast<int>(c.cielo(9)), static_cast<int>(c.cielo(15)), static_cast<int>(c.cielo(21)), s.visita ? static_cast<int>(s.visita->ancora) : 0});
      for (const Abitante& r : s.gente) lista(std::array{r.animo.tensione, r.animo.coraggio, r.animo.cuore, r.trama.audace, r.trama.socievole, r.casa.visite, r.casa.ultima});
    }
    if (c.episodi() & NOTTURNE) {
      n(s.uscita); n(s.serbatoio);
      const auto notte = [&](const Notte& q) {
        lista(std::array{q.giorno, q.ora, q.dove, q.fatica, q.agguato, static_cast<int>(q.chiamato), static_cast<int>(q.morso), static_cast<int>(q.soffiata), q.stanchezza()});
        for (const Convegno& w : q.convegni) lista(std::array{w.a, w.b, w.tipo, w.da, w.verso, w.parte, w.arriva, w.fino, static_cast<int>(w.avvisato), static_cast<int>(w.seguito), static_cast<int>(w.ascoltato), static_cast<int>(w.scoperto), w.scelta == CUSTODISCI ? 1 : w.scelta ? 2 : 0});
        for (const Riga& r : q.righe) lista(std::array{r.id, r.ora, r.quale, static_cast<int>(r.formiche)});
      };
      if (s.notte) { notte(*s.notte); for (const Passo& w : c.passi_notturni()) lista(std::array{w.id, w.minuti, w.quale, w.benzina}); }
      for (const Notte& q : s.notti) notte(q);
    }
    for (const Rogo& a : s.roghi) lista(std::array{a.sala, a.giorno, a.livello, a.esito, a.chi, a.chiuso, static_cast<int>(a.avvisati), static_cast<int>(a.isolata)});
    for (const Notizia& f : s.notizie) lista(std::array{f.giorno, f.chi, static_cast<int>(f.tipo), f.altro, f.luogo, f.verificata, f.trasmessa});
  }
  if (s.fase == Fase::giornata) n(c.danno_previsto());
  if (c.ricoverato()) n(c.diagnosi());
  if (s.fase == Fase::conclusa) { n(c.finale()); n(c.segreto()); }
  return o;
}

}  // namespace nucleo
