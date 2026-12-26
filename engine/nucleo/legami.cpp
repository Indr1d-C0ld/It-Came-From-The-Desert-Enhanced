// I cinque contatti fra loro: chi si fida di chi, chi deve un favore, i tre nastri contesi e le chiamate che ne nascono.
// Traduzione di ties.js, secrets.js e echoes.js, confrontata passo per passo con il JavaScript.
#include <algorithm>

#include "nucleo/campagna.hpp"

namespace nucleo {
namespace {
using Numeri = std::vector<int>;
std::size_t u(int i) { return static_cast<std::size_t>(i); }
bool contiene(const Numeri& v, int x) { return std::find(v.begin(), v.end(), x) != v.end(); }
constexpr std::uint32_t KNUTH = 2654435761u, AUREO = 0x9e3779b1u;
}  // namespace

// ---- Le coppie -----------------------------------------------------------------------------------------------------

void Campagna::prepara_legami() {
  for (int a = 0; a < 5; ++a) for (int b = a + 1; b < 5; ++b) s_.coppie.push_back({a, b});
  const std::uint32_t r = (s_.seme + 103) * KNUTH;
  s_.coppie[r % 10].intesa = 1;
  s_.coppie[(r % 10 + 1 + (r >> 8) % 9) % 10].intesa = -1;
}

const Coppia& Campagna::coppia(int a, int b) const {
  return *std::find_if(s_.coppie.begin(), s_.coppie.end(), [&](const Coppia& p) { return p.a == std::min(a, b) && p.b == std::max(a, b); });
}

int Campagna::costo_riserva(int chi) const {
  if (!(episodi_ & LEGAMI)) return 2;
  const Coppia& p = coppia(chi, s_.contea.oggi.squadra);
  return p.debitore == chi ? 0 : std::clamp(2 - p.intesa, 1, 3);
}

void Campagna::annota(int chi, int con, Patto cosa, int luogo, int minuto) {
  Coppia& p = legame(chi, con);
  if (cosa == Patto::persa) p.intesa = std::max(-2, p.intesa - 1);
  else if (cosa != Patto::cambio) p.intesa = std::min(2, p.intesa + 1);
  if (cosa == Patto::coperta || cosa == Patto::pagata) ++p.insieme;
  s_.note.push_back({s_.giorno, chi, con, cosa, luogo});
  s_.eventi.push_back({s_.giorno, minuto, Fatto::legame, {static_cast<int>(s_.note.size()) - 1}});
}

std::vector<int> Campagna::mosse_legami() const {
  Numeri v;
  if (!(episodi_ & LEGAMI) || !in_valle()) return v;
  const Bollettino& b = s_.contea.oggi;
  const int ora = adesso(), resta = TEMPO - spesi();
  if (b.finito || b.luoghi.size() != 2 || std::find(b.esiti.begin(), b.esiti.end(), Esito::tu) != b.esiti.end()) return v;
  if (!b.cambiata && !b.parlato && resta >= 30 && ora + 30 <= b.arrivo * 60) {
    const Ronda* r = ronda();
    for (int i = 0; i < 5; ++i) if (i != b.squadra && i != b.riserva && (!r || i != r->chi || r->esito == ANNULLATA)) v.push_back(CAMBIA_RISERVA + i);
  }
  const Coppia& p = coppia(b.squadra, b.riserva);
  if (!b.parlato && p.intesa < 2 && p.parlato != s_.atto() && resta >= 60 && ora + 60 <= b.scadenza * 60) v.push_back(PARLATENE);
  return v;
}

// Alla scadenza: chi ha coperto chi. E chi ieri si è ritirato ricorda chi è tornato a prenderlo
void Campagna::bilancio() {
  Bollettino& q = s_.contea.oggi;
  const int a = q.squadra, b = q.riserva, minuto = q.scadenza * 60;
  const auto cerca = [&](auto f) { const auto i = std::find_if(q.esiti.begin(), q.esiti.end(), f); return i == q.esiti.end() ? -1 : static_cast<int>(i - q.esiti.begin()); };
  const int i = cerca([](Esito e) { return e == Esito::riserva || e == Esito::perso; }), mio = cerca([](Esito e) { return e == Esito::tu; });
  if (i >= 0) {
    Patto cosa = q.esiti[u(i)] == Esito::perso ? Patto::persa : Patto::coperta;
    if (cosa == Patto::coperta && q.saldato) { cosa = Patto::pagata; ++s_.favori; legame(a, b).debitore = -1; }
    annota(b, a, cosa, q.luoghi[u(i)], minuto);
  } else if (q.luoghi.size() == 2 && mio >= 0) annota(b, a, Patto::tuo, q.luoghi[u(mio)], minuto);

  const auto& ronde = s_.contea.ronde;
  const auto prima = std::find_if(ronde.begin(), ronde.end(), [&](const Ronda& r) { return r.giorno == s_.giorno - 1 && r.esito == CEDE; });
  if (prima == ronde.end() || prima->luogo != q.luoghi[0]) return;
  const int chi = prima->chi, salvo = q.esiti[0] == Esito::squadra ? a : q.esiti[0] == Esito::riserva ? b : -1;
  if (salvo < 0 || salvo == chi) return;
  const auto c_e = [&](Esito e) { return std::find(q.esiti.begin(), q.esiti.end(), e) != q.esiti.end(); };
  if ((chi == b && c_e(Esito::riserva)) || (chi == a && c_e(Esito::squadra))) return;
  Coppia& p = legame(salvo, chi);
  if (p.debitore >= 0) return;
  p.debitore = chi;
  annota(chi, salvo, Patto::debito, prima->luogo, minuto);
}

// ---- I nastri ------------------------------------------------------------------------------------------------------

void Campagna::nuovo_nastro() {
  const int atto = s_.atto();
  if (s_.giorno % 5 == 0) {
    const std::uint32_t n = (s_.seme + 211u * static_cast<std::uint32_t>(atto) + 83) * KNUTH;
    const int tipo = atto == 1 ? 1 : static_cast<int>((s_.seme % 2) ^ (atto == 2 ? 1u : 0u)) * 2, a = std::array{1, 0, 4}[u(tipo)];
    const Coppia* p = nullptr;                     // la seconda voce è quella con cui va meno d'accordo
    const auto ordine = [&](const Coppia& q) { return (static_cast<std::uint64_t>(n) + u(q.a + q.b)) % 5; };
    for (const Coppia& q : s_.coppie) if ((q.a == a || q.b == a) && (!p || q.intesa < p->intesa || (q.intesa == p->intesa && ordine(q) < ordine(*p)))) p = &q;
    static constexpr int POSTI[3][3] = {{21, 31, 12}, {20, 27, 24}, {13, 14, 15}};
    s_.nastri.push_back({tipo, a, p->a == a ? p->b : p->a, POSTI[tipo][(n >> 10) % 3], tipo == 1 ? -1 : static_cast<int>((n >> 22) % 2), s_.giorno + 3});
  }
  if (s_.giorno == 6) s_.nastri[1].vero = (((s_.seme + 191) * AUREO) >> 16) % 5000 < 2500 ? 0 : 1;
}

std::vector<int> Campagna::mosse_nastri() const {
  Numeri v;
  if (s_.nastri.empty() || !in_valle()) return v;
  const Nastro& f = s_.nastri.back();
  const int resta = TEMPO - spesi();
  if (f.modo || f.vero < 0) return v;
  if (resta >= 30) {
    v.push_back(DA_RAGIONE); v.push_back(DA_RAGIONE + 1);
    if (!f.prova && f.tipo == 1 && s_.nettuno.trovata) v.push_back(CHIEDI_JACKIE);
  }
  if (resta >= 60) {
    if (f.prova) v.push_back(RIUNISCILI);
    else if (s_.luogo == f.luogo) v.push_back(CERCA_PROVA);
  }
  return v;
}

void Campagna::chiudi_nastro(Nastro& f, int modo, int scelta) {
  Coppia& p = legame(f.a, f.b);
  const bool giusta = scelta == f.vero, in_onda = modo == DA_RAGIONE || modo == DA_RAGIONE + 1;
  const int prima = p.intesa;
  p.intesa = std::clamp(p.intesa + (in_onda || !giusta ? -1 : 1), -2, 2);
  if (in_onda) { int& q = s_.fiducia[u(scelta ? f.b : f.a)]; q = std::min(4, q + 1); }
  if (giusta && f.tipo == 1) spendi(0);
  int& scorta = f.tipo == 0 ? s_.cariche : f.tipo == 1 ? s_.contea.ricambi : s_.distretti[2];
  const int avevi = scorta;
  if (giusta) scorta = f.tipo == 1 ? std::min(6, scorta + 2) : std::min(4, scorta + 1);
  f.modo = modo; f.scelta = scelta; f.giusta = giusta; f.giorno = s_.giorno; f.guadagno = scorta - avevi; f.intesa = p.intesa - prima;
  segna(Fatto::nastro, {s_.atto(), modo});
}

void Campagna::notte_nastri() {
  Nastro& f = s_.nastri.back();
  if (f.modo || f.vero < 0) return;
  if (s_.giorno == f.scadenza - 1 && !f.prova && coppia(f.a, f.b).intesa > 0 && !occupato(f.luogo)) {
    f.prova = INDAGINE_LORO;
    segna(Fatto::nastro, {s_.atto(), INDAGINE_LORO});
  }
  if (s_.giorno != f.scadenza) return;
  const auto voto = [&](int i) {
    const auto& r = s_.contea.ronde;
    return s_.fiducia[u(i)] + static_cast<int>(std::count_if(r.begin(), r.end(), [&](const Ronda& w) { return w.chi == i && w.esito == TIENE; }));
  };
  chiudi_nastro(f, DECIDONO, f.prova ? f.vero : voto(f.b) > voto(f.a));
}

// ---- La scia -------------------------------------------------------------------------------------------------------

// Quattro miniere e due pozzi, mescolati dal seme
std::array<int, 6> Campagna::bocche() const {
  std::array<int, 6> o{};
  std::uint32_t x = (s_.seme + 193) * AUREO;
  std::size_t k = 0;
  for (Numeri v : {Numeri{1, 2, 3, 4, 5}, Numeri{17, 18, 19}}) {
    for (std::size_t i = v.size() - 1; i > 0; --i) {
      x = x * 1664525u + 1013904223u;
      std::swap(v[i], v[static_cast<std::size_t>((static_cast<std::uint64_t>(x) * (i + 1)) >> 32)]);
    }
    for (std::size_t i = 1; i < v.size(); ++i) o[k++] = v[i];
  }
  return o;
}

int Campagna::bocca_vicina(int luogo) const {
  const auto posti = bocche();
  int j = -1;
  for (int i = 0; i < 6; ++i) if (!s_.gallerie[u(i)] && (j < 0 || orari_->minuti[u(luogo)][u(posti[u(i)])] < orari_->minuti[u(luogo)][u(posti[u(j)])])) j = i;
  return j;
}

// Il materiale recuperato serve al nastro successivo, oppure al radar; se il nido è già tutto coperto, a chi ha testimoniato
void Campagna::spendi_eco(int i, int minuto) {
  Nastro& f = s_.nastri[u(i)];
  Eco& e = f.eco;
  Nastro* poi = u(i) + 1 < s_.nastri.size() ? &s_.nastri[u(i) + 1] : nullptr;
  if (!e.pronto || e.uso || (!e.radar && (!poi || poi->vero < 0))) return;
  if (!e.radar && !poi->modo && !poi->prova) { poi->prova = PROVA_NASTRO; e.uso = Eco::prova; }
  else if (const int j = bocca_vicina(e.luogo); j < 0) {
    e.uso = Eco::fiducia;
    int& q = s_.fiducia[u(f.scelta ? f.b : f.a)];
    const int prima = q;
    q = std::min(4, q + 1);
    e.guadagno = q - prima;
  } else { s_.gallerie[u(j)] = true; e.uso = Eco::galleria; e.bocca = j; }
  e.speso = s_.giorno;
  s_.eventi.push_back({s_.giorno, minuto, Fatto::scia, {i, 2}});
}

void Campagna::ascolta_eco(int minuto) {
  const Bollettino& b = s_.contea.oggi;
  if (b.eco < 0 || b.esiti[1] == Esito::attesa) return;
  Eco& e = s_.nastri[u(b.eco)].eco;
  if (e.esito != Esito::attesa) return;
  e.esito = b.esiti[1];
  e.pronto = e.esito != Esito::perso;
  s_.eventi.push_back({s_.giorno, minuto, Fatto::scia, {b.eco, e.pronto}});
  spendi_eco(b.eco, minuto);
}

std::vector<int> Campagna::mosse_scia() const {
  Numeri v;
  if (!(episodi_ & SCIA) || !in_valle()) return v;
  for (int i = 0; i < static_cast<int>(s_.nastri.size()); ++i) {
    const Eco& e = s_.nastri[u(i)].eco;
    if (e.giorno < 0 || e.uso) continue;
    if (e.esito == Esito::perso && !e.pronto) { if (s_.luogo == e.luogo && spesi() <= 210) v.push_back(RECUPERA + i); }
    else if (i != 2 && !e.radar) v.push_back(AL_RADAR + i);
  }
  return v;
}

// ---- Le mosse ------------------------------------------------------------------------------------------------------

std::vector<int> Campagna::gesti() const {
  if (s_.visita) {                                 // in casa si guardano le cose, e basta
    Numeri v;
    const Visita& w = *s_.visita;
    const Casa& casa = s_.gente[u(w.chi)].casa;
    if (w.viste.size() + w.ancora < 2) {
      for (int k = 0; k < 3; ++k) if (!contiene(w.viste, k) && !contiene(casa.viste, k)) v.push_back(GUARDA + k);
      if ((episodi_ & CLIMA) && casa.giorno >= 0 && !w.ancora) v.push_back(ANCORA);
    }
    if (episodi_ & NOTTURNE) v.push_back(ESCI);
    return v;
  }
  if (s_.notte) return {};
  Numeri v = mosse_legami();
  const auto metti = [&](const Numeri& q) { v.insert(v.end(), q.begin(), q.end()); };
  metti(mosse_nastri());
  metti(mosse_scia());
  for (int i = 0; i < static_cast<int>(s_.gente.size()); ++i) metti(mosse_gente(i));
  metti(mosse_rogo());
  metti(mosse_voci());
  if (episodi_ & VISITE) for (int i = 0; i < static_cast<int>(s_.gente.size()); ++i) if (invitabile(i)) v.push_back(INVITA + i);
  if (episodi_ & REPERTI) for (int i = 0; i < static_cast<int>(s_.gente.size()); ++i) metti(mosse_fascicolo(i));
  for (int j = 0; j < static_cast<int>(s_.ombre.size()); ++j) metti(mosse_ombra(j));
  for (int k = 0; k < static_cast<int>(s_.lasciti.size()); ++k) metti(mosse_lascito(k));
  if ((episodi_ & NOTTURNE) && in_valle()) v.push_back(ESCI);
  return v;
}

bool Campagna::agisci_legami(int id) {
  Bollettino& b = s_.contea.oggi;
  if (id <= PARLATENE) {
    if (!contiene(mosse_legami(), id)) return false;
    const int minuti = id == PARLATENE ? 60 : 30;
    spendi(0);
    scorre(adesso() + minuti - 1);
    spendi(minuti);
    s_.registro.push_back(id);
    if (id == PARLATENE) { b.parlato = true; legame(b.squadra, b.riserva).parlato = s_.atto(); }
    else { b.cambiata = true; b.riserva = id - CAMBIA_RISERVA; }
    annota(b.riserva, b.squadra, id == PARLATENE ? Patto::parlato : Patto::cambio, 0, adesso());
    scorre(adesso());
    return true;
  }
  if (id < AL_RADAR) {
    if (!contiene(mosse_nastri(), id)) return false;
    const int minuti = id == CERCA_PROVA || id == RIUNISCILI ? 60 : 30;
    spendi(0);
    scorre(adesso() + minuti - 1);
    spendi(minuti);
    s_.registro.push_back(id);
    Nastro& f = s_.nastri.back();
    if (id == CERCA_PROVA || id == CHIEDI_JACKIE) { f.prova = id; segna(Fatto::nastro, {s_.atto(), id}); }
    else chiudi_nastro(f, id, id == RIUNISCILI ? f.vero : id - DA_RAGIONE);
    scorre(adesso());
    return true;
  }
  if (!contiene(mosse_scia(), id)) return false;
  const int i = id % 10;
  Eco& e = s_.nastri[u(i)].eco;
  s_.registro.push_back(id);
  if (id >= RECUPERA) {
    spendi(0);
    scorre(adesso() + 89);
    spendi(90);
    e.pronto = true; e.recuperato = s_.giorno;
    segna(Fatto::scia, {i, 3});
    spendi_eco(i, adesso());
    scorre(adesso());
  } else {
    e.radar = true;
    segna(Fatto::scia, {i, 4});
    spendi_eco(i, adesso());
  }
  return true;
}

}  // namespace nucleo
