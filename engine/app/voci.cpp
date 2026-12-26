// Le storie sotto la superficie, viste da Gioco: la pista personale nella scheda di ognuno, il passaparola con le sue versioni e il centralino degli incendi.
#include <algorithm>
#include <cmath>

#include "app/gioco.hpp"

using namespace nucleo;
using namespace grafica;

namespace {
std::size_t u(int i) { return static_cast<std::size_t>(i); }
std::string n(long v) { return std::to_string(v); }
std::string segno(int v) { return (v > 0 ? "+" : v < 0 ? "−" : "") + n(std::abs(v)); }
Colore tinta_versione(int modo) { return static_cast<Colore>(modo == Versione::vera ? int{VERDE} : modo == Versione::monca ? int{AMBRA} : int{ROSSO}); }
}  // namespace

std::vector<Gioco::Scheda> Gioco::schede() const {
  std::vector<Scheda> v{Scheda::gente, Scheda::legami, Scheda::nastri};
  if (c_.episodi() & VOCI) v.push_back(Scheda::voci);
  if (c_.episodi() & ROGHI) v.push_back(Scheda::roghi);
  if (c_.episodi() & EREDITA) v.push_back(Scheda::lasciti);
  if (c_.episodi() & REPERTI) v.push_back(Scheda::prove);
  if (c_.episodi() & OMBRE) v.push_back(Scheda::ombre);
  v.push_back(Scheda::giornale);
  return v;
}

std::string Gioco::diceria(const Notizia& f, int modo) const {
  const std::string chi = gente(f.tipo == Fama::scomparsa ? f.altro : f.chi);
  if (modo == Versione::monca) return T("Si dice che ci sia di mezzo ", "They say it involves ") + chi + T(". Il resto è meglio tacerlo.", ". Best leave it at that.");
  std::string s = x("fama." + n(static_cast<int>(f.tipo)) + "." + n(modo));
  const auto metti = [&](char c, const std::string& nome) { if (const auto i = s.find(c); i != std::string::npos) s.replace(i, nome.back() == '.' && i + 2 == s.size() ? 2 : 1, nome); };
  metti('@', chi);
  metti('%', f.altro < 0 ? "" : gente(f.altro));
  return s;
}

// Quello che uno ti risponde dipende dall'ultima cosa che vi lega
std::string Gioco::battuta(int i) const {
  const Abitante& r = c_.stato().gente[u(i)];
  if (!(c_.episodi() & ROGHI)) return gente(i, r.aiutato >= 0 ? 4 : 1);
  const auto m = std::find_if(r.diario.rbegin(), r.diario.rend(), [](const Memoria& q) { return q.cosa == Cosa::ascolto || q.cosa == Cosa::mano || q.cosa == Cosa::salvo || q.cosa == Cosa::domato || q.cosa == Cosa::perso || q.cosa == Cosa::pompiere; });
  if (m == r.diario.rend()) return gente(i, 1);
  const std::string altro = m->chi < 0 ? "" : gente(m->chi);
  switch (m->cosa) {
    case Cosa::ascolto: return gente(i, 7);
    case Cosa::mano: return gente(i, 4);
    case Cosa::pompiere: return T("Se le mie mani tremano ancora, non dirlo a ", "If my hands are still shaking, please don’t tell ") + altro + (altro.back() == '.' ? "" : ".");
    case Cosa::domato: return T("Ho riconosciuto una voce nel fumo. Era ", "I knew that voice in the smoke. It was ") + altro + (altro.back() == '.' ? "" : ".") + T(" A volte sbaglio a giudicare le persone.", " Sometimes I get people wrong.");
    default: break;
  }
  const bool perso = m->cosa == Cosa::perso;
  if (i == 0) return perso ? T("È rimasto il disco. Sul lato B si sente la puntina che salta, sempre nello stesso punto.", "The record survived. On side B the needle skips in the same place every time.") : T("Mi hai salvato la voce di mia madre. Riascoltala con me, se hai un minuto.", "You saved my mother’s voice. Stay a minute and listen with me.");
  if (i == 7) return perso ? T("Oggi scrivo il giornale a mano. Norma fa le copie con la carta carbone.", "Today I write the paper by hand. Norma’s making carbon copies.") : T("Vuoi sapere cosa ho salvato per primo? La prima lettera di Norma.", "Want to know what I saved first? Norma’s first letter.");
  return perso ? T("Ogni provetta aveva un numero. Ora ho solo i numeri.", "Every test tube had a number. Now all I have are numbers.") : T("La teca era assicurata. I quaderni di vent’anni, quelli no. Grazie.", "The case was insured. Twenty years of notebooks weren’t. Thank you.");
}

// ---- La pista personale ----------------------------------------------------------------------------------------------

void Gioco::faccia_pista(Tela& t, int AX, int y, int AW, int fondo) {
  const Stato& s = c_.stato();
  const Abitante& r = s.gente[u(persona_)];
  const Trama& p = r.trama;
  const bool finita = s.fase == Fase::conclusa, trovato = c_.indizio_trovato(persona_), confida = r.confidato >= 0, sai = confida || p.esito != Trama::aperta;
  t.rettangolo(AX, y, AW, 1, BORDO); y += 4;
  y = piccolo_.paragrafo(t, AX, y, AW, x("trama." + n(p.tema) + ".0"), AMBRA, 2) + 3;
  y = piccolo_.paragrafo(t, AX, y, AW, std::string(p.buona ? T("Da recuperare: ", "To recover: ") : T("Da nascondere: ", "To hide: ")) + gente(persona_, 6) + ".", CREMA, 2) + 3;
  if (confida) y = piccolo_.paragrafo(t, AX, y, AW, T("«", "“") + x("trama." + n(p.tema) + ".1") + " " + gente(p.compagno) + (gente(p.compagno).back() == '.' ? "" : ".") + T("»", "”"), VIOLA, 4) + 3;
  // l'indizio, e che cosa rivela
  const bool sopra = mx_ >= AX && mx_ < AX + AW && my_ >= y && my_ < y + 16;
  mappa_.icona(t, AX, y + 3, Carta::pista);
  const int prima = y;
  y = piccolo_.paragrafo(t, AX + 14, y, AW - 14, (trovato ? T("Indizio raccolto: ", "Lead found: ") : T("Indizio da cercare: ", "Lead to look for: ")) + luogo(p.indizio), trovato ? VERDE : sopra ? BIANCO : ACQUA, 2);
  if (!finita) zone_.push_back({AX, prima, AW, y - prima, [this, l = p.indizio] { if (c_.in_valle()) guarda(l); }, -1});
  y += 3;
  piccolo_.scrivi(t, AX, y, T("Con chi", "With whom"), SPENTO);
  if (sai) { piccolo_.scrivi(t, AX + 80, y, gente(p.compagno) + " " + segno(c_.simpatia(persona_, p.compagno)), CREMA); zone_.push_back({AX + 78, y, 170, 16, [this, j = p.compagno] { persona_ = j; scelta_ = 0; messaggio_ = false; }, -1}); }
  else piccolo_.scrivi(t, AX + 80, y, T("lo dirà solo in confidenza", "only told in confidence"), SPENTO);
  y += 17;
  // i quindici giorni, con i tre in cui possono incontrarsi
  piccolo_.scrivi(t, AX, y, T("Quando", "When"), SPENTO);
  for (int g = 0; g < GIORNI; ++g) {
    const bool dentro = (trovato || sai) && g >= p.giorno && g <= p.giorno + 2;
    t.rettangolo(AX + 74 + g * 14, y + 3, 12, 8, dentro ? (p.esito == Trama::patto ? VERDE : p.esito == Trama::aperta ? AMBRA : ROSSO) : g < s.giorno ? TASTO : TASTO_VIVO);
    if (g == s.giorno && !finita) t.cornice(AX + 73 + g * 14, y + 2, 14, 10, BIANCO);
  }
  y += 17;
  std::string come;
  Colore c = SPENTO;
  if (p.esito == Trama::patto) { come = T("Si sono messi d’accordo. Il progetto di tutti e due è andato avanti.", "They struck a pact. Both their projects moved on."); c = VERDE; }
  else if (p.esito == Trama::rottura) { come = T("Si sono affrontati, ed è finita male.", "They had it out, and it ended badly."); c = ROSSO; }
  else if (p.esito == Trama::mancata) { come = T("Non si sono mai incontrati in tempo.", "They never met in time."); c = ROSSO; }
  else if (sai) {
    const int conto = c_.simpatia(persona_, p.compagno) + trovato + (confida && !r.tradito) + (r.consegnato >= 0);
    come = conto >= 0 ? T("Se si incontrassero oggi, troverebbero un accordo.", "If they met today, they would come to terms.") : T("Se si incontrassero oggi, finirebbe male.", "If they met today, it would end badly.");
    c = conto >= 0 ? VERDE : AMBRA;
  } else come = trovato ? T("Adesso sai quando. Con una confidenza saprai anche con chi.", "Now you know when. In confidence you will learn with whom.") : T("L’indizio dice quando, la confidenza con chi. Tutti e due aiutano a farla finire bene.", "The lead tells when, the confidence with whom. Both help it end well.");
  y = piccolo_.paragrafo(t, AX, y, AW, come, c, 3) + 3;
  if (p.inizio != p.giorno) y = piccolo_.paragrafo(t, AX, y, AW, T("Una pista di altri ha anticipato l’incontro.", "Someone else’s lead brought the meeting forward."), AMBRA, 1) + 2;
  if (!(c_.episodi() & VOCI)) return;
  // che cosa pensa di te, da quello che ha sentito
  t.rettangolo(AX, y, AW, 1, BORDO); y += 4;
  const int o = c_.opinione(persona_);
  const Colore co = o > 0 ? VERDE : o < 0 ? ROSSO : SPENTO;
  piccolo_.scrivi(t, AX, y, T("Opinione del Doc", "Opinion of Doc"), SPENTO);
  for (int k = -3; k <= 3; ++k) { const int h = 4 + std::abs(k) * 2; t.rettangolo(AX + 138 + (k + 3) * 6, y + (k < 0 ? 7 : 7 - h), 5, k ? h : 2, k == 0 ? Colore{SPENTO} : (k < 0 ? o <= k : o >= k) ? co : Colore{TASTO_VIVO}); }
  piccolo_.scrivi(t, AX + 190, y, segno(o), co);
  if (r.favori) piccolo_.a_destra(t, AX + AW, y, T("ti deve ", "owes you ") + n(r.favori), VERDE);
  y += 18;
  if (r.geloso) y = piccolo_.paragrafo(t, AX, y, AW, T("Gelosia: prova a fare da tramite con un biglietto.", "Jealous: try carrying a note."), ROSSO, 1) + 2;
  for (auto v = r.voci.rbegin(); v != r.voci.rend(); ++v) {
    const Notizia& f = s.notizie[u(v->notizia)];
    auto righe = piccolo_.righe(diceria(f, v->modo), AW - 26);
    if (y + static_cast<int>(righe.size()) * 14 > fondo) break;
    const int cima = y;
    piccolo_.scrivi(t, AX, y, n(v->giorno + 1), AMBRA);
    const bool qui = mx_ >= AX && mx_ < AX + AW && my_ >= cima && my_ < cima + static_cast<int>(righe.size()) * 14;
    for (const auto& testo : righe) { piccolo_.scrivi(t, AX + 26, y, testo, qui ? CREMA : SPENTO); y += 14; }
    zone_.push_back({AX, cima, AW, y - cima, [this, k = v->notizia] { apri_notizia(k, persona_); }, -1});
    y += 1;
  }
  if (r.voci.empty()) piccolo_.paragrafo(t, AX, y, AW, T("Non ha ancora sentito niente su di te.", "Hasn’t heard anything about you yet."), SPENTO, 2);
}

// ---- Il passaparola --------------------------------------------------------------------------------------------------

const Versione* Gioco::versione(int chi, int k) const {
  const auto& v = c_.stato().gente[u(chi)].voci;
  const auto i = std::find_if(v.begin(), v.end(), [&](const Versione& q) { return q.notizia == k; });
  return i == v.end() ? nullptr : &*i;
}

// Chi la racconta: prima chi c'era, poi rami sotto la fonte che ha confessato, infine chi non ha detto da chi l'ha saputo
std::vector<Gioco::Ramo> Gioco::albero(int k) const {
  std::vector<Ramo> v;
  std::vector<bool> messo(ABITANTI);
  const auto appendi = [&](const auto& io, int i, int livello, bool ignota) -> void {
    messo[u(i)] = true;
    v.push_back({i, livello, ignota});
    for (int j = 0; j < ABITANTI; ++j) if (const Versione* q = versione(j, k); q && !messo[u(j)] && q->da == i && q->chiesta >= 0) io(io, j, livello + 1, false);
  };
  for (int i = 0; i < ABITANTI; ++i) if (const Versione* q = versione(i, k); q && q->da == -1) appendi(appendi, i, 0, false);
  std::vector<int> altri;
  for (int i = 0; i < ABITANTI; ++i) if (const Versione* q = versione(i, k); q && !messo[u(i)] && q->da >= 0 && q->chiesta < 0) altri.push_back(i);
  std::stable_sort(altri.begin(), altri.end(), [&](int a, int b) { return versione(a, k)->giorno < versione(b, k)->giorno; });
  for (const int i : altri) appendi(appendi, i, 0, true);
  return v;
}

void Gioco::apri_notizia(int k, int chi) {
  const auto& v = c_.stato().notizie;
  if (v.empty()) return;
  notizia_ = std::clamp(k, 0, static_cast<int>(v.size()) - 1);
  scheda_ = Scheda::voci; scelta_ = 0; messaggio_ = false; suoni_.push_back("suono/click");
  if (chi >= 0 && versione(chi, notizia_)) { dicitore_ = chi; return; }
  const auto q = albero(notizia_);
  dicitore_ = q.front().chi;
  for (const Ramo& r : q) if (r.chi != v[u(notizia_)].chi) { dicitore_ = r.chi; break; }
  for (const Ramo& r : q) if (c_.dove_abitante(r.chi) == c_.stato().luogo) { dicitore_ = r.chi; break; }
}

// La prima notizia può nascere mentre la pagina è già aperta: allora si sceglie chi la racconta
void Gioco::accorda_voci() {
  const int m = static_cast<int>(c_.stato().notizie.size());
  if (m && (notizia_ >= m || !versione(dicitore_, notizia_))) apri_notizia(notizia_);
}

void Gioco::pagina_voci(Tela& t) {
  const Stato& s = c_.stato();
  const bool finita = s.fase == Fase::conclusa;
  scena_.disegna(t, quadro());
  if (s.notizie.empty()) {
    scena_.velo(t, 380, 160);
    t.rettangolo(0, 380, LARGO, 1, AMBRA);
    grande_.scrivi(t, 16, 390, T("Ancora silenzio", "Quiet so far"), AMBRA);
    medio_.paragrafo(t, 16, 420, 900, T("Aiuta un abitante, consegna un biglietto o aspetta la sera. Le voci viaggiano solo fra persone che si incontrano, e a ogni passaggio possono cambiare.", "Help a resident, deliver a note or wait until night. Word travels only between people who meet, and may change at every step."), CREMA);
    return;
  }
  accorda_voci();
  const Notizia& f = s.notizie[u(notizia_)];
  const Versione& v = *versione(dicitore_, notizia_);
  // a sinistra i fatti, dal più recente
  constexpr int EX = 12, EY = 38, EW = 252, EH = 336, RIGA = 19, RIGHE = 16;
  t.rettangolo(EX, EY, EW, EH, NOTTE); t.cornice(EX, EY, EW, EH, BORDO);
  const int m = static_cast<int>(s.notizie.size()), sel = m - 1 - notizia_, da = std::clamp(sel - RIGHE / 2, 0, std::max(0, m - RIGHE));
  for (int i = da; i < std::min(m, da + RIGHE); ++i) {
    const int k = m - 1 - i, y = EY + 6 + (i - da) * RIGA;
    const Notizia& q = s.notizie[u(k)];
    const bool sopra = mx_ >= EX && mx_ < EX + EW && my_ >= y - 1 && my_ < y + RIGA - 1;
    if (k == notizia_ || sopra) t.rettangolo(EX + 3, y - 1, EW - 6, RIGA - 1, k == notizia_ ? TASTO_VIVO : TASTO);
    t.disco(EX + 13, y + 8, 4, BUIO); t.disco(EX + 13, y + 8, 3, q.trasmessa >= 0 ? VERDE : q.verificata >= 0 ? ACQUA : AMBRA);
    if (q.trasmessa >= 0) for (const int d : {-1, 1}) for (int a = -3; a <= 3; ++a) t.pixel(EX + 13 + d * (7 - std::abs(a) / 2), y + 8 + a, VERDE);       // in onda
    piccolo_.scrivi(t, EX + 26, y, n(q.giorno + 1), AMBRA);
    int sanno = 0;
    for (int j = 0; j < ABITANTI; ++j) sanno += versione(j, k) != nullptr;
    const std::string dove = q.luogo ? luogo(q.luogo) : T("In viaggio", "On the road");
    piccolo_.scrivi(t, EX + 46, y, piccolo_.righe(dove, EW - 84).front(), k == notizia_ ? BIANCO : s.giorno - q.giorno > 4 ? SPENTO : CREMA);
    piccolo_.a_destra(t, EX + EW - 9, y, n(sanno), SPENTO);
    zone_.push_back({EX + 3, y - 1, EW - 6, RIGA - 1, [this, k] { apri_notizia(k); }, -1});
  }
  if (m > RIGHE) { const int h = EH - 34, a = h * RIGHE / m; t.rettangolo(EX + EW - 4, EY + 6, 2, h, TASTO); t.rettangolo(EX + EW - 4, EY + 6 + (h - a) * da / (m - RIGHE), 2, a, AMBRA); }
  t.rettangolo(EX + 6, EY + EH - 23, EW - 12, 1, BORDO);
  int px = EX + 8;
  for (const auto& [c, r] : std::initializer_list<std::pair<Colore, const char*>>{{AMBRA, T("voce", "rumor")}, {ACQUA, T("verificata", "verified")}, {VERDE, T("in onda", "on air")}}) { t.disco(px + 3, EY + EH - 11, 3, c); px = piccolo_.scrivi(t, px + 11, EY + EH - 19, r, SPENTO) + 12; }

  // a destra la catena
  constexpr int SX = 636, SW = 312, PASSO = 15;
  t.rettangolo(SX, EY, SW, EH, NOTTE); t.cornice(SX, EY, SW, EH, BORDO);
  medio_.scrivi(t, SX + 10, EY + 5, T("Chi lo racconta", "Who tells it"), AMBRA);
  const auto rami = albero(notizia_);
  int via_radio = 0, primo_ignoto = -1, scelto = 0;
  for (int j = 0; j < ABITANTI; ++j) if (const Versione* q = versione(j, notizia_)) via_radio += q->da == -2;
  for (std::size_t i = 0; i < rami.size(); ++i) { if (rami[i].ignota && primo_ignoto < 0) primo_ignoto = static_cast<int>(i); if (rami[i].chi == dicitore_) scelto = static_cast<int>(i); }
  const int capienza = 18, cima = std::clamp(scelto - capienza / 2, 0, std::max(0, static_cast<int>(rami.size()) - capienza));
  int y = EY + 27;
  std::array<int, ABITANTI> alla{};                 // a che altezza sta ognuno, per i rami
  for (int i = cima; i < std::min(static_cast<int>(rami.size()), cima + capienza); ++i) {
    const Ramo& q = rami[u(i)];
    const Versione& w = *versione(q.chi, notizia_);
    if (i == primo_ignoto) { piccolo_.scrivi(t, SX + 10, y, T("Non dicono da chi l’hanno saputo:", "They won’t say who told them:"), SPENTO); y += PASSO; }
    const int bx = SX + 12 + std::min(q.livello, 9) * 14;
    const bool qui = c_.dove_abitante(q.chi) == s.luogo && !finita, sopra = mx_ >= SX && mx_ < SX + SW && my_ >= y && my_ < y + PASSO;
    if (q.chi == dicitore_ || sopra) t.rettangolo(SX + 4, y, SW - 8, PASSO, q.chi == dicitore_ ? TASTO_VIVO : TASTO);
    alla[u(q.chi)] = y + 7;
    if (q.livello) { const int su = alla[u(w.da)] ? alla[u(w.da)] + 5 : EY + 26; t.rettangolo(bx - 10, su, 1, y + 8 - su, ACQUA); t.rettangolo(bx - 10, y + 7, 8, 1, ACQUA); }
    const Colore c = f.verificata >= 0 ? tinta_versione(w.modo) : static_cast<Colore>(w.da == -1 ? int{ACQUA} : int{SPENTO});
    t.rettangolo(bx, y + 4, 7, 7, BUIO); t.rettangolo(bx + 1, y + 5, 5, 5, c);
    piccolo_.scrivi(t, bx + 12, y, gente(q.chi), q.chi == dicitore_ ? BIANCO : qui ? VERDE : CREMA);
    piccolo_.a_destra(t, SX + SW - 10, y, qui ? T("qui", "here") : T("g. ", "d. ") + n(w.giorno + 1), qui ? VERDE : SPENTO);
    zone_.push_back({SX + 4, y, SW - 8, PASSO, [this, j = q.chi] { dicitore_ = j; scelta_ = 0; messaggio_ = false; }, -1});
    y += PASSO;
  }
  if (static_cast<int>(rami.size()) > capienza) piccolo_.a_destra(t, SX + SW - 10, EY + 7, n(scelto + 1) + "/" + n(static_cast<long>(rami.size())), SPENTO);
  if (via_radio) piccolo_.scrivi(t, SX + 10, EY + EH - 19, T("Alla radio: altri ", "From the radio: ") + n(via_radio) + T("", " more"), VERDE);
  else if (f.verificata >= 0) { px = SX + 10; for (const auto& [k, r] : std::initializer_list<std::pair<int, const char*>>{{0, T("vera", "true")}, {1, T("monca", "partial")}, {2, T("falsa", "false")}}) { t.rettangolo(px, EY + EH - 15, 7, 7, tinta_versione(k)); px = piccolo_.scrivi(t, px + 12, EY + EH - 19, r, SPENTO) + 14; } }

  // sotto: la sua versione
  scena_.velo(t, 380, 160);
  t.rettangolo(0, 380, LARGO, 1, AMBRA);
  y = 386;
  if (messaggio_) {
    std::string esito;
    for (std::size_t i = visti_; i < s.eventi.size(); ++i) if (const auto testo = riga(s.eventi[i]); !testo.empty()) esito += (esito.empty() ? "" : " ") + testo;
    if (!esito.empty()) y = piccolo_.paragrafo(t, 16, y, 508, esito, ACQUA, 2) + 2;
  }
  const int o = c_.opinione(dicitore_);
  px = medio_.scrivi(t, 16, y, gente(dicitore_), AMBRA);
  piccolo_.scrivi(t, px + 14, y + 1, T("opinione del Doc ", "opinion of Doc ") + segno(o), o > 0 ? VERDE : o < 0 ? ROSSO : SPENTO); y += 20;
  y = medio_.paragrafo(t, 16, y, 508, T("«", "“") + diceria(f, v.modo) + T("»", "”"), CREMA, 3) + 3;
  const auto dici = [&](const std::string& r, Colore c) { if (y <= 524) y = piccolo_.paragrafo(t, 16, y, 508, r, c, std::max(1, (538 - y) / 15)) + 1; };
  if (v.prima > 0) dici(T("Prima diceva: «", "Earlier account: “") + diceria(f, v.prima) + T("»", "”"), SPENTO);
  if (v.chiesta >= 0) dici(v.da >= 0 ? T("L’ha saputo da ", "Heard it from ") + gente(v.da) + (gente(v.da).back() == '.' ? "" : ".") + (v.coperta ? T(" «Mi ha chiesto di non fare nomi.»", " “I was asked to keep names out of this.”") : "") : std::string(T("C’era di persona.", "Was there in person.")), ACQUA);
  if (f.verificata >= 0) {
    dici(T("Riscontro: ", "Verified: ") + diceria(f, Versione::vera), VERDE);
    if (v.storta) dici(T("La versione è stata alterata di proposito.", "The account was deliberately altered."), ROSSO);
  } else if (c_.in_valle() && c_.filo_aperto()) dici(T("Prima rispondi alla chiamata del copione ({M}): finché aspetta, nessuno parla volentieri di voci.", "Answer the story call first ({M}): while it waits, nobody feels like discussing rumors."), AMBRA);
  else dici(T("Per sapere com’è andata: vai sul posto, o chiedi la fonte a chi c’era.", "To learn the truth: visit the place, or ask someone who was there for their source."), SPENTO);
  if (f.trasmessa >= 0) dici(T("Comunicato KBUG del giorno ", "KBUG bulletin, day ") + n(f.trasmessa + 1) + ".", VERDE);
  if (const auto q = voci_paese(); !q.empty()) elenco(t, q);
}

// ---- Il centralino ---------------------------------------------------------------------------------------------------

void Gioco::passo_anteprima() {                     // la stanza che brucia dietro la pagina: le regole stanno ferme, si muovono solo le fiamme
  const Rogo* a = c_.rogo();
  if (vista_ != Vista::paese || scheda_ != Scheda::roghi || !a || !c_.in_valle()) { anteprima_.reset(); return; }
  if (!anteprima_ || anteprima_->stanza() != a->sala + 1 || anteprima_->seme() != seme_sala(*a) || anteprima_->stato().corrente == a->isolata) {
    anteprima_.emplace(seme_sala(*a), a->livello, a->sala + 1, a->isolata);
    stanza_.arreda(a->sala + 1, fondo_pianta(a->sala + 1));
  }
  stanza_.passo(&*anteprima_, 160, 120);
}

void Gioco::pagina_roghi(Tela& t, Tavolozza& p) {
  const Stato& s = c_.stato();
  const Rogo* a = c_.in_valle() ? c_.rogo() : nullptr;
  if (a && !anteprima_) for (int i = 0; i < 12; ++i) passo_anteprima();        // appena aperta la pagina il fuoco c'è già
  if (a) { stanza_.disegna(t, &*anteprima_, false); stanza_.colori(p); }
  else scena_.disegna(t, quadro());
  constexpr int SX = 600, SY = 38, SW = 348;
  const auto velo = [&](int px, int py, int w, int h) { t.rettangolo(px, py, w, h, NOTTE); t.cornice(px, py, w, h, BORDO); };
  if (a) {
    const auto [l, padrone] = sale()[u(a->sala)];
    velo(SX, SY, SW, 332);
    int y = SY + 6;
    grande_.scrivi(t, SX + 12, y, x("sala." + n(a->sala) + ".t"), AMBRA); y += 28;
    piccolo_.scrivi(t, SX + 12, y, luogo(l) + ", " + gente(padrone), CREMA); y += 18;
    y = medio_.paragrafo(t, SX + 12, y, SW - 24, T("«", "“") + x("sala." + n(a->sala) + ".x") + T("»", "”"), ACQUA, 3) + 5;
    piccolo_.scrivi(t, SX + 12, y, T("Focolai", "Fires"), SPENTO);
    for (int k = 0; k < 5; ++k) { const int fx = SX + 82 + k * 14; if (k < a->livello) mappa_.icona(t, fx, y + 2, Carta::fiamma); else t.rettangolo(fx + 3, y + 6, 3, 3, TASTO_VIVO); }
    piccolo_.a_destra(t, SX + SW - 12, y, T("entro le 21", "by 21:00"), AMBRA); y += 19;
    const auto stato = [&](bool si, const char* fatto, const char* no) { t.rettangolo(SX + 13, y + 4, 7, 7, si ? VERDE : TASTO_VIVO); piccolo_.scrivi(t, SX + 28, y, si ? fatto : no, si ? VERDE : SPENTO); y += 16; };
    stato(a->avvisati, T("Volontari avvisati", "Volunteers alerted"), T("Volontari non avvisati", "Volunteers not alerted"));
    if (c_.episodi() & EREDITA) { const Lascito& f = s.lasciti[u(a->sala)]; if (f.stato == Lascito::lavora) stato(a->avvisati, T("Chi è di turno farà in tempo a uscire", "The night worker will get out in time"), T("C’è qualcuno di turno, da avvertire", "Someone is on shift and needs a warning")); }
    stato(a->isolata, T("Corrente isolata", "Power disconnected"), T("Corrente ancora attaccata", "Power still on"));
    y += 4; t.rettangolo(SX + 12, y, SW - 24, 1, BORDO); y += 5;
    // chi è lì adesso, e se basterebbe
    const int serve = 4 + a->livello;
    piccolo_.scrivi(t, SX + 12, y, T("Se non vai tu", "If you don’t go"), AMBRA); piccolo_.a_destra(t, SX + SW - 12, y, T("coraggio, ne serve ", "nerve, needs ") + n(serve), SPENTO); y += 17;
    int visti = 0;
    for (const int i : presenti(l)) if (const int c = c_.prontezza(i); c >= 0 && visti < 5) {
      piccolo_.scrivi(t, SX + 12, y, gente(i), c >= serve ? VERDE : CREMA);
      for (int k = 0; k < 14; ++k) t.rettangolo(SX + 144 + k * 11, y + 4, 9, 7, k < c ? (c >= serve ? VERDE : AMBRA) : TASTO_VIVO);
      t.rettangolo(SX + 143 + serve * 11, y + 2, 1, 11, ROSSO);
      piccolo_.a_destra(t, SX + SW - 12, y, n(c), c >= serve ? VERDE : SPENTO);
      y += 16; ++visti;
    }
    if (!visti) y = piccolo_.paragrafo(t, SX + 12, y, SW - 24, T("Per ora lì non c’è nessuno che possa intervenire. Conta chi ci sarà alle 21.", "Nobody there can step in for now. What counts is who is there at 21:00."), ROSSO, 2) + 1;
    y += 3;
    piccolo_.paragrafo(t, SX + 12, y, SW - 24, T("Se la stanza va perduta, domani lì non si lavora e il prossimo incendio sarà più grave.", "If the room is lost, there is no work there tomorrow and the next fire will be worse."), SPENTO, std::max(1, (SY + 328 - y) / 15));
  } else {
    velo(SX, SY, SW, 150);
    grande_.scrivi(t, SX + 12, SY + 6, T("Linee mute", "Quiet lines"), AMBRA);
    medio_.paragrafo(t, SX + 12, SY + 38, SW - 24, T("Ogni atto, in uno dei primi tre giorni, scoppia un incendio in paese: alla radio, al giornale o in laboratorio. Hai tempo fino alle 21 per entrare, avvisare i volontari o isolare la rete.", "Each act, on one of the first three days, a fire breaks out in town: at the radio, the paper or the lab. You have until 21:00 to go in, alert the volunteers or disconnect the power."), CREMA, 6);
  }
  // sotto: le tre linee del centralino
  if (a) t.rettangolo(0, 380, LARGO, 160, NOTTE); else scena_.velo(t, 380, 160);      // il velo parla coi colori della scena, non con quelli del fuoco
  t.rettangolo(0, 380, LARGO, 1, AMBRA);
  int y = 386;
  if (messaggio_) {
    std::string esito;
    for (std::size_t i = visti_; i < s.eventi.size(); ++i) if (const auto testo = riga(s.eventi[i]); !testo.empty()) esito += (esito.empty() ? "" : " ") + testo;
    if (!esito.empty()) y = piccolo_.paragrafo(t, 16, y, 508, esito, ACQUA, 2) + 1;
  }
  for (int k = 0; k < static_cast<int>(s.roghi.size()); ++k) {
    const Rogo& q = s.roghi[u(k)];
    const bool brucia = a == &q, chiusa = q.esito != Rogo::acceso;
    const int h = 38;
    if (y + h > ALTO) break;
    t.rettangolo(16, y, 508, h - 3, TASTO); t.cornice(16, y, 508, h - 3, brucia ? ROSSO : BORDO);
    // la spia, lo spinotto e il cavo
    const Colore luce = brucia ? (battito_ / 8 % 2 ? AMBRA : ROSSO) : !chiusa ? TASTO_VIVO : q.esito == Rogo::perso ? ROSSO : VERDE;
    t.disco(32, y + 17, 8, BUIO); t.disco(32, y + 17, 6, luce); if (brucia || chiusa) t.rettangolo(29, y + 13, 3, 3, BIANCO);
    t.disco(56, y + 17, 7, BORDO); t.disco(56, y + 17, 4, BUIO);
    if (brucia || chiusa) { t.rettangolo(53, y + 10, 7, 15, chiusa ? SPENTO : AMBRA); t.rettangolo(54, y + 11, 2, 13, CREMA); }
    piccolo_.scrivi(t, 76, y + 2, T("Atto ", "Act ") + n(k + 1), AMBRA);
    if (!brucia && !chiusa) { piccolo_.scrivi(t, 76, y + 16, T("Linea muta.", "Quiet line."), SPENTO); y += h; continue; }
    const int padrone = sale()[u(q.sala)].padrone;
    piccolo_.scrivi(t, 130, y + 2, T("Giorno ", "Day ") + n(q.giorno + 1) + ", " + luogo(sale()[u(q.sala)].luogo), CREMA);
    for (int j = 0; j < q.livello; ++j) mappa_.icona(t, 508 - q.livello * 11 + j * 11, y + 19, Carta::fiamma);
    piccolo_.scrivi(t, 76, y + 16, brucia ? T("In attesa di risposta.", "Waiting for an answer.") : q.esito == Rogo::salvo ? T("L’hai spento tu. ", "You put it out. ") + gente(padrone) + T(" non lo dimentica.", " won’t forget.") : q.esito == Rogo::domato ? T("Domato da ", "Put out by ") + gente(q.chi) + T(", che era lì.", ", who was there.") : std::string(T("Perduto. Il giorno dopo si è ripulito.", "Lost. The next day went to cleaning up.")), brucia ? AMBRA : q.esito == Rogo::perso ? ROSSO : VERDE);
    y += h;
  }
  if (const auto v = voci_paese(); !v.empty()) elenco(t, v);
}
