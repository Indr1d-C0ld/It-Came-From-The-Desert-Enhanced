// La valle libera vista da Gioco: la carta su cui si viaggia a minuti, la radio di KBUG, la marcia della colonia, l'officina, Elmer e il registro.
#include <algorithm>
#include <filesystem>
#include <fstream>

#include "app/gioco.hpp"
#include "app/luoghi.hpp"

using namespace nucleo;
using namespace grafica;

namespace {
constexpr int MX = 12, MY = 34, PX = 664, PW = 284, SY = 438;      // la carta, il pannello di destra, la striscia sotto
constexpr std::array<const char*, 5> NOMI{"Dusty", "Louie", "Ken", "Biff", "Wells"};
constexpr std::array<Colore, 5> VERNICE{ROSSO, ACQUA, BIANCO, AMBRA, VERDE};
constexpr auto RUGGINE = static_cast<Tinta>(ACCENTI + 10);
std::size_t u(int i) { return static_cast<std::size_t>(i); }
std::string n(long v) { return std::to_string(v); }
std::string nome_di(int i) { return NOMI[u(i)]; }
std::string orologio(int m) { return (m < 600 ? "0" : "") + n(m / 60) + ":" + (m % 60 < 10 ? "0" : "") + n(m % 60); }
std::string durata(int m) { return m >= 60 ? n(m / 60) + " h" + (m % 60 ? " " + n(m % 60) + " min" : "") : n(m) + " min"; }
std::string maiuscola(std::string s) { if (!s.empty() && s[0] >= 'a' && s[0] <= 'z') s[0] = static_cast<char>(s[0] - 32); return s; }
bool noto(const std::vector<int>& v, int k) { return std::find(v.begin(), v.end(), k) != v.end(); }
bool noto_insegna(const std::vector<Carta::Icona>& v) { return std::find(v.begin(), v.end(), Carta::busta) != v.end(); }
}  // namespace

// ---- Il passaporto: quello che si è visto e fatto in tutte le partite -------------------------------------------------

void Gioco::leggi_passaporto() {
  if (file_.empty()) return;
  std::ifstream f(file_ + ".valle");
  std::string firma; int versione = 0;
  if (!(f >> firma >> versione) || firma != "valle57" || versione != 1) return;
  Passaporto p;
  for (auto* v : {p.visti.data(), p.lavori.data(), p.storie.data()}) for (int i = 0; i < LUOGHI; ++i) if (!(f >> v[i]) || v[i] < 0 || v[i] > 100000000) return;
  passaporto_ = p;
}

void Gioco::scrivi_passaporto() const {
  if (file_.empty()) return;
  const std::string nuovo = file_ + ".valle.nuovo";
  {
    std::ofstream f(nuovo);
    f << "valle57 1\n";
    for (const auto* v : {&passaporto_.visti, &passaporto_.lavori, &passaporto_.storie}) { for (const int k : *v) f << k << ' '; f << '\n'; }
    if (!f.flush()) return;
  }
  std::error_code e;
  std::filesystem::rename(nuovo, file_ + ".valle", e);
}

// ---- Muoversi --------------------------------------------------------------------------------------------------------

bool Gioco::muovi_valle(int id) {
  const std::size_t prima = c_.stato().eventi.size();
  const int da = c_.stato().luogo, parte = c_.adesso(), via = id > VAI_VIA && id < VAI_VIA + LUOGHI ? c_.percorso(id - VAI_VIA).via : 0;
  if (!c_.scegli(id)) return false;
  visti_ = prima; scelta_ = 0; messaggio_ = true;
  const int qui = c_.stato().luogo;
  if (qui != da) {
    tragitto_ = {mappa_.via(da, via, qui, c_.stato().contea.intralcio), parte, c_.adesso(), 0, 0, static_cast<int>((c_.stato().registro.size() * 5 + c_.stato().seme) % FINESTRINO.size())};
    tragitto_.dura = std::clamp((tragitto_.arriva - tragitto_.parte) / 3, 14, 62);
    meta_ = qui; pagina_ = Pagina::posto;
    ++passaporto_.visti[u(qui)];
    if (via) ++passaporto_.visti[u(via)];
    scrivi_passaporto();
  } else if (id == LAVORA) { ++passaporto_.lavori[u(qui)]; scrivi_passaporto(); }
  else if (id == INTERVIENI) {
    const Bollettino& b = c_.stato().contea.oggi;
    for (std::size_t i = 0; i < b.luoghi.size(); ++i) if (b.luoghi[i] == qui) ++passaporto_.storie[u(b.storie[i])];
    scrivi_passaporto();
  }
  suoni_.push_back(id == DEVIA || id == RONDA_CARICA || id == RONDA_ANNULLA || (id >= COLLABORA && id < COLLABORA + 5) || id == TANICA ? "suono/elbell"
                   : id == INTERVIENI || id == LIBERA ? "suono/exp" : id == LAVORA || id == FRUGA || id == RONDA_MURO || id == SALVA_ELMER ? "suono/met" : id == ESCA ? "suono/voice1" : "suono/click");
  return true;
}

void Gioco::guarda(int luogo) {
  meta_ = luogo; pagina_ = Pagina::posto; scelta_ = 0; messaggio_ = false; vista_ = Vista::mappa;
  mappa_.lente = Carta::in_centro(mappa_.posto(luogo));
}

void Gioco::apri_valle() { vista_ = Vista::mappa; scelta_ = 0; meta_ = c_.stato().luogo; pagina_ = Pagina::posto; messaggio_ = false; mappa_.lente = false; tragitto_.via.clear(); }

// Il luogo più vicino in quella direzione, senza preferire troppo chi sta di lato
void Gioco::sposta_meta(Tasto k) {
  const int dx = (k == Tasto::destra) - (k == Tasto::sinistra), dy = (k == Tasto::giu) - (k == Tasto::su);
  const auto [x, y] = mappa_.posto(meta_);
  for (const int stretto : {1, 4}) {
    int meglio = 0, quanto = 1 << 30;
    for (const int l : c_.visibili()) {
      if (l == meta_) continue;
      const auto [a, b] = mappa_.posto(l);
      const int avanti = (a - x) * dx + (b - y) * dy, lato = std::abs((a - x) * dy) + std::abs((b - y) * dx);
      if (avanti <= 0 || lato > avanti * stretto) continue;
      if (const int c = avanti + lato * 2; c < quanto) { quanto = c; meglio = l; }
    }
    if (meglio) { guarda(meglio); return; }
  }
}

// I luoghi che oggi contano, in ordine di urgenza
std::vector<int> Gioco::interessi() const {
  std::vector<int> v;
  const auto metti = [&](int l) { if (l && !noto(v, l)) v.push_back(l); };
  const Contea& k = c_.stato().contea;
  for (std::size_t i = 0; i < k.oggi.luoghi.size(); ++i) if (k.oggi.esiti[i] == Esito::attesa) metti(k.oggi.luoghi[i]);
  metti(posto_nettuno());
  if (c_.stato().giorno == 8 && !k.elmer) metti(18);
  if (const Rogo* a = c_.rogo()) metti(sale()[u(a->sala)].luogo);
  if (const Ronda* r = c_.ronda(); r && !r->esito) metti(r->luogo);
  if (const Colonna* w = c_.colonna(); w && !w->esito && c_.occupato(w->da)) metti(w->da);
  for (const auto& s : segni()) if (!s.scelte.empty()) metti(s.luogo);
  if (c_.finestra_taniche(c_.stato().giorno)[1] && k.elmer && !noto(k.ritiri, c_.stato().giorno + 1)) metti(31);
  if (const auto& q = c_.stato().nastri; !q.empty()) {
    if (!q.back().modo && !q.back().prova && q.back().vero >= 0) metti(q.back().luogo);
    for (const Nastro& f : q) if (f.eco.esito == Esito::perso && !f.eco.pronto) metti(f.eco.luogo);
  }
  for (const Abitante& r : c_.stato().gente) if (const Fascicolo& f = r.fascicolo; f.aperto && !f.chiuso && f.foto && !f.preso) metti(r.trama.indizio);
  for (const Ombra& f : c_.stato().ombre) if (!f.chiusa && !f.registro_da) metti(f.luogo);
  for (const int l : c_.depositi()) if (!noto(k.usati, c_.stato().atto() * 100 + l)) metti(l);
  for (const int l : k.occupati) metti(l);
  metti(c_.stato().luogo);
  return v;
}

// ---- Le voci ---------------------------------------------------------------------------------------------------------

std::string Gioco::effetto(int luogo) const {
  const int k = c_.lavoro(luogo);
  return k < 0 ? "" : k < 3 ? area(k) + " +1" : k == 3 ? T("Carica +1", "Charge +1") : k == 4 ? T("l’indizio di oggi", "today’s lead") : nome_di(k - 5) + T(": fiducia +1", ": trust +1");
}

// Il nome a sinistra, il tempo a destra: li separa una tabulazione
Gioco::Voce Gioco::voce_valle(int id) {
  const Stato& s = c_.stato();
  const Contea& k = s.contea;
  const int qui = s.luogo, ora = c_.adesso();
  Voce v{"", "", [this, id] { muovi_valle(id); }, CREMA};
  const auto metti = [&](std::string nome, std::string quanto, std::string nota, Colore c = CREMA) { v.nome = std::move(nome) + (quanto.empty() ? "" : "\t" + quanto); v.nota = std::move(nota); v.tinta = c; };
  if (id < LAVORA) {
    const int m = c_.tragitto(qui, id - VAI);
    metti(T("Vai → ", "Drive → ") + orologio(ora + m), durata(m), luogo(id - VAI) + T(": strada diretta.", ": the direct road."), AMBRA);
  } else if (id > VAI_VIA) {
    const Percorso p = c_.percorso(id - VAI_VIA);
    metti(T("Aggira → ", "Detour → ") + orologio(ora + p.minuti), durata(p.minuti), T("Passando da ", "By way of ") + luogo(p.via) + T(" risparmi ", " you save ") + durata(p.diretto - p.minuti) + ".", AMBRA);
  } else if (id >= RINFORZA && id < RINFORZA + 3) metti(T("Rinforza ", "Fortify ") + area(id - RINFORZA), "1 h", T("Due ricambi: distretto +1.", "Two parts: district +1."));
  else if (id >= COLLABORA && id < COLLABORA + 5) metti(T("Collabora con ", "Work with ") + nome_di(id - COLLABORA), "1 h", T("Fiducia +1. Con una sola persona al giorno.", "Trust +1. One person per day."), VERDE);
  else if (id >= ACCOMPAGNA && id < ACCOMPAGNA + 5) {
    const Tratta& t = k.tratte[u(id - ACCOMPAGNA)];
    metti(T("Accompagna ", "Drive ") + nome_di(id - ACCOMPAGNA), durata(c_.tragitto(t.da, t.a)), T("Partite adesso per ", "Leave now for ") + luogo(t.a) + T(". Fiducia +1, vale come collaborazione di oggi.", ". Trust +1, counts as today’s teamwork."), VERDE);
  } else if (id >= GENERATORE && id < GENERATORE + 3) metti(T("Accendi il generatore", "Run the generator"), "30 min", T("Una tanica: ", "One can: ") + area(id - GENERATORE) + " +" + n(std::min(2, 4 - s.distretti[u(id - GENERATORE)])) + T(". Nel nido varrebbe un getto lungo o due brevi.", ". In the nest it would be one long burst or two short ones."), VIOLA);
  else switch (id) {
    case LAVORA: metti(x("lavoro." + n(qui)), "2 h", effetto(qui) + T(". Un lavoro o una ricerca per luogo, una volta per atto.", ". One job or one search per site, once per act.")); break;
    case FRUGA: { const auto d = c_.depositi(); const int q = std::min(6 - k.ricambi, std::find(d.begin(), d.end(), qui) != d.end() ? 2 : 1); metti(T("Cerca ricambi", "Look for parts"), "1 h", T("Ricambi +", "Parts +") + n(q) + T(". Se ne portano sei. Poi qui, in questo atto, non resta altro.", ". You can carry six. After that this site is done for the act.")); break; }
    case BASE: metti(T("Accampati qui", "Set up camp here"), "1 h", T("Due ricambi. Da domani ogni mattina comincia da ", "Two parts. From tomorrow every morning starts at ") + luogo(qui) + "."); break;
    case PREPARA: metti(T("Prepara una carica", "Build a charge"), "1 h", T("Due ricambi: carica +1.", "Two parts: charge +1.")); break;
    case ASPETTA_ORA: metti(T("Aspetta un’ora", "Wait an hour"), "1 h", T("Il mondo va avanti anche senza di te.", "The world moves on without you."), SPENTO); break;
    case ASPETTA_POCO: metti(T("Aspetta un poco", "Wait a little"), "5 min", T("Cinque minuti. Anche con {Spazio}.", "Five minutes. {Space} does the same."), SPENTO); break;
    case INTERVIENI: metti(T("Intervieni", "Step in"), "1 h", T("Rispondi alla chiamata di KBUG. Fiducia +1 con ", "Answer the KBUG call. Trust +1 with ") + nome_di(k.oggi.squadra) + T(", e domani il luogo resta aperto.", ", and the site stays open tomorrow."), ROSSO); break;
    case DEVIA: metti(T("Devia ", "Redirect ") + nome_di(k.oggi.squadra), "", T("Manda prima la squadra a ", "Send the crew first to ") + luogo(k.oggi.luoghi.back()) + T(". Una volta sola, prima che arrivi.", ". Once only, before they arrive."), AMBRA); break;
    case SALVA_ELMER: metti(T("Salva Elmer", "Rescue Elmer"), "1 h", T("Una formica lo insegue sul crinale. Portalo al carro attrezzi entro le 18.", "An ant is chasing him along the ridge. Get him to the tow truck by 18:00."), ROSSO); break;
    case SGOMBRA: metti(T("Elmer libera la strada", "Elmer clears the road"), "30 min", std::string(k.elmer ? T("Un favore a chi l’ha salvato. ", "A favor for whoever saved him. ") : T("Costa un ricambio. ", "Costs one part. ")) + T("Per oggi niente più ritardi.", "No more delays today."), ACQUA); break;
    case TANICA: metti(T("Parla con Elmer", "Talk to Elmer"), "30 min", T("Una tanica da 50 unità, una al giorno: per il nido o per un generatore.", "A 50-unit can, one a day: for the nest or for a generator."), VIOLA); v.fai = [this] { vista_ = Vista::elmer; scelta_ = 0; suoni_.push_back("suono/elbell"); }; break;
    case RONDA_CARICA: metti(T("Una carica alla ronda", "A charge for the watch"), "", T("Forza +15. Una carica in meno per te.", "Strength +15. One charge less for you."), VIOLA); break;
    case RONDA_MURO: metti(T("Alza la barricata", "Build a barricade"), "1 h", T("Forza della ronda +20.", "Watch strength +20."), VIOLA); break;
    case RONDA_ANNULLA: metti(T("Annulla la ronda", "Call off the watch"), "", T("Torna al suo giro. Il luogo resta alla colonia, senza altre conseguenze.", "Back to their rounds. The colony takes the site, with no other consequence.")); break;
    case LIBERA: metti(T("Sigilla le gallerie", "Seal the tunnels"), "2 h", T("Il luogo torna libero e protetto per due giorni. Se da qui è partita la colonna di oggi, alla ronda servono 5 punti in meno.", "The site is free again and safe for two days. If today’s column left from here, the watch needs 5 points less."), ROSSO); break;
    case ESCA: metti(T("Piazza un’esca", "Set a lure"), "30 min", T("Il richiamo attira qui la colonna di domani. Una sola al giorno. Le chiamate KBUG la coprono.", "The call draws tomorrow’s column here. One a day. KBUG calls drown it out."), ACQUA); break;
    default: break;
  }
  return v;
}

std::vector<Gioco::Voce> Gioco::voci_valle() {
  std::vector<Voce> v;
  const int qui = c_.stato().luogo;
  const auto possibili = c_.azioni();
  const auto indietro = [&] { v.push_back({T("Torna al luogo", "Back to the site"), "", [this] { pagina_ = Pagina::posto; scelta_ = 0; }, SPENTO}); };
  if (pagina_ == Pagina::officina) {
    for (const int id : possibili) if (id == BASE || id == PREPARA || (id >= RINFORZA && id < RINFORZA + 3)) v.push_back(voce_valle(id));
    indietro();
    return v;
  }
  if (pagina_ == Pagina::colonia) {
    const Colonna* w = c_.colonna();
    if (w) {
      v.push_back({T("Vedi la partenza (A)", "View the start (A)"), luogo(w->da), [this, l = w->da] { guarda(l); }, CREMA});
      v.push_back({T("Vedi il bersaglio (B)", "View the target (B)"), luogo(w->a), [this, l = w->a] { guarda(l); }, AMBRA});
    }
    for (const int id : possibili) if (id == RONDA_CARICA || id == RONDA_ANNULLA) v.push_back(voce_valle(id));
    indietro();
    return v;
  }
  if (meta_ != qui) {
    const Percorso p = c_.percorso(meta_);
    if (p.via && p.minuti <= Campagna::TEMPO - c_.spesi()) v.push_back(voce_valle(VAI_VIA + meta_));
    if (noto(possibili, VAI + meta_)) v.push_back(voce_valle(VAI + meta_));
  } else {
    bool officina = false;
    for (const int id : possibili) {
      if (id == BASE || id == PREPARA || (id >= RINFORZA && id < RINFORZA + 3)) officina = true;
      else if (id >= LAVORA && id != ASPETTA_ORA && id != ASPETTA_POCO && id != DEVIA && id != RONDA_CARICA && id != RONDA_ANNULLA) v.push_back(voce_valle(id));
    }
    for (const int id : c_.gesti()) if (id == CERCA_PROVA || (id >= RECUPERA && id < RECUPERA + 3)) v.push_back(voce_paese(id));
    std::stable_partition(v.begin(), v.end(), [](const Voce& q) { return q.tinta == ROSSO; });      // prima le urgenze
    if (officina) v.push_back({T("Officina mobile", "Mobile workshop") + std::string("\t") + n(c_.stato().contea.ricambi) + "/6", T("Con due ricambi e un’ora: campo base, una carica o un distretto.", "Two parts and an hour: base camp, a charge or a district."), [this] { pagina_ = Pagina::officina; scelta_ = 0; }, CREMA});
  }
  // gli appuntamenti del copione che stanno qui
  for (const auto& s : segni()) if (s.luogo == meta_) for (const int id : s.scelte) {
    Voce q = voce(id);
    if (std::any_of(v.begin(), v.end(), [&](const Voce& a) { return a.nome.substr(0, a.nome.find('\t')) == q.nome; })) continue;
    q.nome += id == MINA || id == TELEFONA ? T("\tsubito", "\tnow") : T("\til turno", "\tshift");
    q.tinta = ACQUA;
    v.push_back(q);
  }
  if (posto_nettuno() == meta_) { Voce q = voce_nettuno(); q.fai = [this] { vista_ = Vista::scena; entra_nettuno(); }; v.insert(v.begin(), q); }
  if (const Rogo* a = c_.rogo(); a && sale()[u(a->sala)].luogo == meta_) v.insert(v.begin(), {T("Incendio: ", "Fire: ") + x("sala." + n(a->sala) + ".t"), x("sala." + n(a->sala) + ".x"), [this] { apri_paese(Scheda::roghi); }, ROSSO});
  if (const auto p = presenti(meta_); !p.empty()) v.push_back({T("Gente del posto", "Townsfolk") + std::string("\t") + n(static_cast<long>(p.size())), T("Chi c’è adesso, e che cosa si può fare insieme.", "Who is here now, and what you can do together."), [this, i = p.front()] { apri_paese(Scheda::gente, i); }, VERDE});
  for (int k = 0; k < static_cast<int>(c_.stato().lasciti.size()); ++k) if (const Lascito& f = c_.stato().lasciti[u(k)]; f.casa == meta_ && !f.fine && (f.stato == Lascito::disperso || (f.stato != Lascito::lavora && f.preso < 0)))
    v.push_back({T("La casa di ", "The home of ") + x("turno." + n(k) + ".nome"), f.stato == Lascito::disperso ? T("Nessuna notizia dopo l’incendio: cerca qui, o manda una squadra.", "No news since the fire: search here, or send a crew.") : T("C’è qualcosa da recuperare.", "There is something to recover."), [this, k] { apri_paese(Scheda::lasciti); lascito_ = k; }, f.stato == Lascito::disperso ? ROSSO : ACQUA});
  if (meta_ == qui) for (const int id : {ASPETTA_ORA, ASPETTA_POCO}) if (noto(possibili, id)) v.push_back(voce_valle(id));
  if (meta_ == qui && (c_.episodi() & NOTTURNE)) v.push_back(voce_esci());
  return v;
}

std::vector<Gioco::Voce> Gioco::voci_radio() {
  std::vector<Voce> v;
  const Bollettino& b = c_.stato().contea.oggi;
  for (std::size_t i = 0; i < b.luoghi.size(); ++i) if (b.esiti[i] == Esito::attesa) v.push_back({luogo(b.luoghi[i]), T("Mostra il luogo sulla carta.", "Show the site on the map."), [this, l = b.luoghi[i]] { guarda(l); }, AMBRA});
  const auto possibili = c_.azioni();
  for (const int id : {DEVIA, RONDA_CARICA, RONDA_ANNULLA}) if (noto(possibili, id)) v.push_back(voce_valle(id));
  if (const Ronda* r = c_.ronda(); r && !r->esito) v.push_back({T("La posizione della ronda", "The watch position"), luogo(r->luogo), [this, l = r->luogo] { guarda(l); }, CREMA});
  if (c_.episodi() & LEGAMI) v.push_back({T("La seconda linea", "The second line"), std::string(T("Legami, favori e la riserva di oggi: ", "Bonds, favors and today’s backup: ")) + nome_di(b.riserva) + ", " + stato_riserva(b.riserva) + ".", [this] { vista_ = da_radio_; apri_paese(Scheda::legami); }, VERDE});
  if (!c_.stato().nastri.empty()) { const Nastro& f = c_.stato().nastri.back(); v.push_back({T("Il nastro: ", "The tape: ") + x("nastro." + n(f.tipo) + ".t"), x("nastro." + n(f.tipo) + ".x"), [this] { vista_ = da_radio_; apri_paese(Scheda::nastri); }, f.modo ? CREMA : ACQUA}); }
  if (const Rogo* a = c_.rogo()) v.push_back({T("Incendio: ", "Fire: ") + luogo(sale()[u(a->sala)].luogo), x("sala." + n(a->sala) + ".x"), [this] { vista_ = da_radio_; apri_paese(Scheda::roghi); }, ROSSO});
  if (c_.episodi() & CLIMA) v.push_back(voce_tempo());
  if (!c_.stato().notizie.empty()) v.push_back({T("Il passaparola\t", "The grapevine\t") + n(static_cast<long>(c_.stato().notizie.size())), T("Che cosa si racconta in paese, da chi viene e quanto è vero.", "What the town is saying, where it comes from and how true it is."), [this] { vista_ = da_radio_; apri_paese(Scheda::voci); }, CREMA});
  v.push_back({T("Spegni la radio", "Turn off the radio"), "", [this] { vista_ = da_radio_; scelta_ = 0; }, SPENTO});
  return v;
}

std::vector<Gioco::Voce> Gioco::voci_elmer() {
  std::vector<Voce> v;
  if (noto(c_.azioni(), TANICA)) v.push_back({T("Ritira la tanica", "Take the can"), T("Trenta minuti. La tanica entra da sola nel serbatoio quando scendi nel nido, oppure accende un generatore.", "Thirty minutes. The can goes into your tank when you enter the nest, or runs a generator."), [this] { vista_ = Vista::mappa; muovi_valle(TANICA); }, AMBRA});
  v.push_back({T("Più tardi", "Later"), "", [this] { vista_ = Vista::mappa; scelta_ = 0; }, CREMA});
  return v;
}

void Gioco::apri_radio() {
  if (!c_.in_valle()) return;
  da_radio_ = vista_ == Vista::mappa ? Vista::mappa : Vista::scena;
  vista_ = Vista::radio; scelta_ = 0; suoni_.push_back("suono/click");
}

void Gioco::premi_valle(Tasto k) {
  if (!tragitto_.via.empty()) { tragitto_.via.clear(); return; }                      // si arriva subito
  const auto v = voci_valle();
  const int m = static_cast<int>(v.size());
  switch (k) {
    case Tasto::su: case Tasto::giu: case Tasto::sinistra: case Tasto::destra: sposta_meta(k); return;
    case Tasto::usa: if (m) scelta_ = (scelta_ + 1) % m; messaggio_ = false; return;
    case Tasto::guida: { const auto q = interessi(); const auto i = std::find(q.begin(), q.end(), meta_); guarda(i == q.end() || i + 1 == q.end() ? q.front() : *(i + 1)); return; }
    case Tasto::spazio: if (meta_ != c_.stato().luogo) guarda(c_.stato().luogo); else if (!muovi_valle(ASPETTA_POCO)) suoni_.push_back("suono/tick"); return;
    case Tasto::radio: apri_radio(); return;
    case Tasto::pausa: apri_paese(Scheda::gente); return;
    case Tasto::colonia: if (c_.colonna()) { pagina_ = pagina_ == Pagina::colonia ? Pagina::posto : Pagina::colonia; scelta_ = 0; } return;
    case Tasto::segnale: vista_ = Vista::registro; da_registro_ = Vista::mappa; return;
    case Tasto::mappa: vista_ = Vista::scena; scelta_ = 0; return;
    case Tasto::esc: if (pagina_ != Pagina::posto) pagina_ = Pagina::posto; else vista_ = Vista::scena; scelta_ = 0; return;
    default: break;
  }
  const int i = k == Tasto::invio ? scelta_ : k >= Tasto::n1 && k <= Tasto::n9 ? static_cast<int>(k) - static_cast<int>(Tasto::n1) : -1;
  if (i >= 0 && i < m) { const auto f = v[u(i)].fai; f(); }
}

void Gioco::clic_valle(int px, int py) {
  if (!tragitto_.via.empty()) { tragitto_.via.clear(); return; }
  const auto [cx, cy] = mappa_.carta(px, py);
  if (cx < 0 || cy < 0 || cx >= Carta::W || cy >= Carta::H) return;
  if (!mappa_.lente && Carta::in_centro({cx, cy})) { mappa_.lente = true; return; }
  if (const int l = sotto_il_mouse(); l) {
    if (l == meta_ && l != c_.stato().luogo && pagina_ == Pagina::posto) { if (const auto v = voci_valle(); !v.empty() && v[0].tinta == AMBRA) v[0].fai(); return; }      // il secondo clic parte
    const bool lente = mappa_.lente;
    guarda(l);
    mappa_.lente = lente;
  }
}

// Il luogo sotto il mouse, 0 se nessuno
int Gioco::sotto_il_mouse() const {
  int vicino = 0, meglio = 260;
  for (const int l : c_.visibili()) if (const auto p = mappa_.schermo(mappa_.posto(l))) {
    const int d = (p->first - mx_) * (p->first - mx_) + (p->second - my_) * (p->second - my_);
    if (d < meglio) { meglio = d; vicino = l; }
  }
  return vicino;
}

void Gioco::mouse_valle() {
  const auto p = mappa_.carta(mx_, my_);
  mappa_.lente = mappa_.lente ? mappa_.sotto_lente(mx_, my_) : Carta::in_centro(p);
}

void Gioco::passo_valle() {
  mappa_.passo();
  if (tragitto_.via.empty()) return;
  if (++tragitto_.passo == 1) suoni_.push_back("suono/skid");
  if (tragitto_.passo >= tragitto_.dura) { tragitto_.via.clear(); suoni_.push_back("suono/tick"); }
}

int Gioco::minuto_mostrato() const {
  if (tragitto_.via.empty() || vista_ != Vista::mappa) return c_.adesso();
  return tragitto_.parte + (tragitto_.arriva - tragitto_.parte) * tragitto_.passo / std::max(1, tragitto_.dura);
}

// ---- Racconto --------------------------------------------------------------------------------------------------------

std::string Gioco::esito_chiamata(std::size_t i) const {
  const Bollettino& b = c_.stato().contea.oggi;
  switch (b.esiti[i]) {
    case Esito::tu: return T("risolta da te", "handled by you");
    case Esito::squadra: return T("risolta da ", "handled by ") + nome_di(b.squadra);
    case Esito::riserva: return T("risolta da ", "handled by ") + nome_di(b.riserva);
    case Esito::vicino: return T("risolta da ", "handled by ") + gente(b.locale);
    case Esito::perso: return T("senza soccorsi", "no rescue");
    case Esito::attesa: break;
  }
  const auto precede = static_cast<std::size_t>(b.esiti[u(b.precedenza)] != Esito::attesa ? 1 - b.precedenza : b.precedenza);
  if (!b.arrivata && precede == i) return nome_di(b.squadra) + T(" arriva alle ", " gets there at ") + n(b.arrivo) + ":00";
  return T("nessuno in arrivo, entro le ", "nobody on the way, due by ") + n(b.scadenza) + ":00" + (b.crisi ? " (" + area(b.distretti[i]) + " −1)" : "");
}

std::string Gioco::dove_si_trova(int chi) const {
  const Tratta& t = c_.stato().contea.tratte[u(chi)];
  const int l = c_.dove(chi);
  if (!l) return T("in viaggio per ", "driving to ") + luogo(t.a) + ", " + orologio(t.arriva);
  return luogo(l) + (c_.adesso() < t.parte && t.da != t.a ? T(", dalle ", ", from ") + orologio(t.parte) + T(" a ", " to ") + luogo(t.a) : "");
}

std::string Gioco::riga_valle(const Evento& e) const {
  const auto& d = e.dati;
  switch (e.fatto) {
    case Fatto::valle:
      if (d[0] == RIAGGANCIA) return nome_di(d[1]) + T(" · Chiamata rifiutata.", " · Call declined.");
      if (d[0] == SPEGNI) return T("Radio spenta. Nessun nastro.", "Radio off. No tape.");
      if (d[0] < LAVORA) return T("Arrivo: ", "Arrived: ") + luogo(d[1]) + ".";
      if (d[0] == LAVORA) return x("lavoro." + n(d[1])) + ": " + (c_.lavoro(d[1]) == 4 ? T("da escludere ", "ruled out ") + candidato(d[3], d[2]) : effetto(d[1])) + ".";
      if (d[0] == FRUGA) return luogo(d[1]) + T(": ricambi +", ": parts +") + n(d[2]) + ".";
      if (d[0] == BASE) return T("Campo base: ", "Base camp: ") + luogo(d[1]) + ".";
      if (d[0] == ASPETTA_ORA) return T("Un’ora d’attesa: ", "An hour’s wait: ") + luogo(d[1]) + ".";
      return d[0] == PREPARA ? T("Officina: carica +1.", "Workshop: charge +1.") : T("Officina: ", "Workshop: ") + area(d[0] - RINFORZA) + " +1.";
    case Fatto::radio: {
      const std::string chi = d[0] == 4 ? "" : nome_di(d[2]);
      switch (d[0]) {
        case 0: return chi + T(" cambia rotta: ", " changes course: ") + luogo(d[1]) + ".";
        case 1: return luogo(d[1]) + T(": ci sei arrivato in tempo", ": you made it in time") + (d[3] ? T(". Fiducia +1 con ", ". Trust +1 with ") + chi : "") + ".";
        case 2: return luogo(d[1]) + ": " + chi + T(" ha risolto l’emergenza.", " handled the emergency.");
        case 3: return luogo(d[1]) + ": " + chi + T(" interviene di sua iniziativa. Fiducia −1.", " steps in unasked. Trust −1.");
        case 4: return luogo(d[1]) + T(": nessuno è arrivato. Domani è chiuso", ": nobody came. Closed tomorrow") + (d[3] ? ", " + area(d[2]) + " −1" : "") + ".";
        case 5: return chi + T(" rientra: avevi già risolto tutto.", " turns back: you had handled everything.");
        default: return luogo(d[1]) + T(": un’ora con ", ": an hour with ") + chi + T(". Fiducia +1.", ". Trust +1.");
      }
    }
    case Fatto::strada:
      if (d[0] == ASPETTA_POCO) return "";
      if (d[0] == SALVA_ELMER) return T("Elmer è salvo. Da domani il carro attrezzi non costa ricambi, e c’è combustibile per te.", "Elmer is safe. From tomorrow the tow truck is free, and there is fuel for you.");
      if (d[0] == SGOMBRA) return T("Elmer ha liberato la strada.", "Elmer cleared the road.");
      return d[0] > VAI_VIA ? T("Arrivo: ", "Arrived: ") + luogo(d[1]) + T(", passando da ", ", by way of ") + luogo(d[2]) + "." : luogo(d[1]) + T(": hai accompagnato ", ": you drove ") + nome_di(d[0] - ACCOMPAGNA) + T(". Fiducia +1.", ". Trust +1.");
    case Fatto::benzina: return d[0] == TANICA ? T("Elmer: una tanica da 50 unità.", "Elmer: a 50-unit can.") : T("Generatore acceso: ", "Generator running: ") + area(d[0] - GENERATORE) + " +" + n(d[1]) + ".";
    case Fatto::ronda: {
      const std::string capo = T("Ronda di ", "Watch, ") + nome_di(d[0]) + ", " + luogo(d[1]) + ": ";
      return capo + (d[2] == TIENE ? T("la linea tiene. Danni di stasera −1.", "the line holds. Tonight’s damage −1.") : d[2] == CEDE ? T("si ritira. Domani la prima chiamata arriva da lì.", "it falls back. Tomorrow’s first call comes from there.") : d[2] == RONDA_CARICA ? T("una carica in più.", "one more charge.") : d[2] == RONDA_MURO ? T("barricata pronta.", "barricade ready.") : T("annullata.", "called off."));
    }
    default: return luogo(d[0]) + ": " + (d[1] == TIENE ? T("colonna respinta.", "column repelled.") : d[1] == CEDE ? T("occupato dalla colonia.", "taken by the colony.") : d[1] == LIBERA ? T("gallerie sigillate, zona libera.", "tunnels sealed, area clear.") : T("l’esca chiamerà la colonna di domani.", "the lure will call tomorrow’s column."));
  }
}

// ---- La carta --------------------------------------------------------------------------------------------------------

// Una voce con il tempo allineato a destra
void Gioco::bottone_valle(Tela& t, int px, int py, int w, int h, const Voce& v, int i) {
  const auto p = v.nome.find('\t');
  Voce q = v;
  q.nome = v.nome.substr(0, p);
  const Carattere& c = h < 18 ? piccolo_ : medio_;
  bottone(t, px, py, w, h, q, i, i >= 0);
  if (p != std::string::npos) c.a_destra(t, px + w - 7, py + (h - c.h()) / 2, v.nome.substr(p + 1), i == scelta_ ? static_cast<Colore>(BIANCO) : static_cast<Colore>(SPENTO));
}

// Dalle 9 alle 21: quello che hai speso, quello che ti resta, e gli appuntamenti degli altri
void Gioco::linea_del_giorno(Tela& t, int px, int py, int w) {
  const Stato& s = c_.stato();
  const Bollettino& b = s.contea.oggi;
  const auto X = [&](int m) { return px + (m - 540) * w / 720; };
  const int ora = minuto_mostrato(), fine = s.ora * 60 + Campagna::TEMPO;
  t.rettangolo(px, py + 13, w, 9, BUIO); t.rettangolo(px + 1, py + 14, w - 2, 7, TASTO);
  t.rettangolo(X(540) + 1, py + 14, X(ora) - X(540), 7, BORDO);
  t.rettangolo(X(s.ora * 60) + 1, py + 14, X(ora) - X(s.ora * 60), 7, AMBRA);
  if (ora < fine) t.rettangolo(X(ora) + 1, py + 14, X(fine) - X(ora), 7, VERDE);
  for (int m = 540; m < 1260; m += 15) if ((m < 900 ? 840 : 1200) <= m && m >= ora) for (int y = 0; y < 7; ++y) t.pixel(X(m) + y, py + 14 + y, BORDO);          // l'ora che serve all'appuntamento
  for (int h = 9; h <= 21; ++h) { t.rettangolo(X(h * 60) - (h == 21), py + 11, 1, 13, h % 6 == 3 ? static_cast<Colore>(CREMA) : static_cast<Colore>(BORDO)); if (h < 21) piccolo_.scrivi(t, X(h * 60) + 3, py - 3, n(h), h == s.ora ? CREMA : SPENTO); }
  const auto tacca = [&](int m, Carta::Icona i) { t.rettangolo(X(m) - 1, py + 9, 3, 15, BUIO); t.rettangolo(X(m), py + 9, 1, 15, BIANCO); mappa_.icona(t, X(m) + 18, py, i); };
  if (!b.arrivata) tacca(b.arrivo * 60, Carta::onde);
  if (!b.finito) tacca(b.scadenza * 60, Carta::sos);
  if (const Ronda* r = c_.ronda(); r && !r->esito) { t.rettangolo(X(1080), py + 9, 1, 15, VIOLA); mappa_.icona(t, X(1080) + (b.arrivo == 18 && !b.arrivata ? 30 : 18), py, Carta::scudo); }
  t.rettangolo(X(ora) - 2, py + 10, 5, 15, BUIO); t.rettangolo(X(ora) - 1, py + 11, 3, 13, BIANCO);
}

void Gioco::vista_valle(Tela& t) {
  const Stato& s = c_.stato();
  const Contea& k = s.contea;
  const bool viaggia = !tragitto_.via.empty();
  const int ora = minuto_mostrato(), qui = s.luogo, atto = s.atto();
  mappa_.metti(MX, MY);
  t.rettangolo(0, 0, LARGO, ALTO, NOTTE);
  barra(t);
  mappa_.fondo(t);
  mappa_.vetro(t);
  mappa_.intralcio(t, k.intralcio);

  // la marcia della colonia
  const Colonna* w = c_.colonna();
  if (w && (pagina_ == Pagina::colonia || meta_ == w->a || meta_ == w->da || !w->esito)) {
    const auto& v = mappa_.via(w->da, w->a);
    if (pagina_ == Pagina::colonia) mappa_.tracciato(t, v, ROSSO, true);
    if (w->esito != TIENE) mappa_.colonna(t, v, w->tagliata, w->esito);
  }
  // la strada che prenderesti
  if (!viaggia && meta_ != qui && pagina_ == Pagina::posto) {
    const Percorso p = c_.percorso(meta_);
    if (p.via) mappa_.tracciato(t, mappa_.via(qui, p.via, meta_, k.intralcio), ACQUA, true);
    else mappa_.tracciato(t, mappa_.via(qui, meta_), BIANCO, true);
  }
  // i luoghi: visti, da vedere, già usati in questo atto
  const auto depositi = c_.depositi();
  for (const int l : c_.visibili()) mappa_.segno(t, mappa_.posto(l), c_.occupato(l) ? ROSSO : noto(k.usati, atto * 100 + l) ? BORDO : noto(k.visti, l) ? VERDE : l == k.oggi.chiuso ? RUGGINE : BIANCO, false);
  // le insegne, una accanto all'altra
  std::map<int, std::vector<Carta::Icona>> insegne;
  for (std::size_t i = 0; i < k.oggi.luoghi.size(); ++i) if (k.oggi.esiti[i] == Esito::attesa) { insegne[k.oggi.luoghi[i]].push_back(Carta::sos); mappa_.onda(t, mappa_.posto(k.oggi.luoghi[i]), ROSSO); }
  if (const Rogo* a = c_.rogo()) { const int l = sale()[u(a->sala)].luogo; insegne[l].push_back(Carta::fiamma); mappa_.onda(t, mappa_.posto(l), AMBRA); }
  if (s.giorno == 8 && !k.elmer && ora <= 1020) { insegne[18].push_back(Carta::sos); mappa_.onda(t, mappa_.posto(18), AMBRA); }
  if (const int l = posto_nettuno()) insegne[l].push_back(Carta::pista);
  for (const auto& q : segni()) if (!q.scelte.empty()) insegne[q.luogo].push_back(q.scelte[0] == INDAGA ? Carta::pista : q.scelte[0] == RIFORNISCI ? Carta::carica : q.scelte[0] == RIPARA ? Carta::chiave : q.scelte[0] == AIUTA || q.scelte[0] == TELEFONA ? Carta::telefono : Carta::raid);
  for (const int l : depositi) if (!noto(k.usati, atto * 100 + l)) insegne[l].push_back(Carta::cassa);
  if (!s.nastri.empty()) {
    if (const Nastro& f = s.nastri.back(); !f.modo && !f.prova && f.vero >= 0) insegne[f.luogo].push_back(Carta::bobina);
    for (const Nastro& f : s.nastri) if (f.eco.esito == Esito::perso && !f.eco.pronto) insegne[f.eco.luogo].push_back(Carta::bobina);
  }
  for (int i = 0; i < static_cast<int>(s.gente.size()); ++i) if (c_.lettera_per(i)) if (const int l = c_.dove_abitante(profilo(i).rivale); l && !noto_insegna(insegne[l])) insegne[l].push_back(Carta::busta);
  for (const Abitante& r : s.gente) if (const Fascicolo& f = r.fascicolo; f.aperto && !f.chiuso && f.foto && !f.preso) insegne[r.trama.indizio].push_back(Carta::ingrandimento);
  for (const Lascito& f : s.lasciti) if (f.stato == Lascito::disperso) { insegne[f.casa].push_back(Carta::sos); mappa_.onda(t, mappa_.posto(f.casa), AMBRA); } else if (f.stato != Lascito::lavora && !f.fine && f.preso < 0) insegne[f.casa].push_back(Carta::ingrandimento);
  for (const Ombra& f : s.ombre) if (!f.chiusa && !f.registro_da) insegne[f.luogo].push_back(Carta::ingrandimento);
  for (const int l : k.occupati) insegne[l].push_back(Carta::formica);
  if (w) {
    for (const int l : c_.visibili()) if (k.sicuro[u(l)] > s.giorno) insegne[l].push_back(Carta::scudo);
    if (!c_.occupato(k.tana)) insegne[k.tana].push_back(Carta::formica);
    if (k.esca) insegne[k.esca].push_back(Carta::richiamo);
  }
  if (k.base) insegne[k.base].push_back(Carta::tenda);
  if (const auto f = Campagna::finestra_taniche(s.giorno); f[1] && k.elmer && !noto(k.ritiri, s.giorno + 1)) insegne[31].push_back(Carta::tanica);
  for (const auto& [l, v] : insegne) if (const auto p = mappa_.schermo(mappa_.posto(l))) {
    if (Carta::in_centro(mappa_.posto(l)) && !mappa_.lente) continue;                  // in centro si leggono con la lente
    int px = std::clamp(p->first - static_cast<int>(v.size()) * 5, MX + 1, MX + Carta::W - static_cast<int>(v.size()) * 10);
    for (const auto i : v) { mappa_.icona(t, px, std::max(MY + 1, p->second - 15), i); px += 10; }
  }
  if (!mappa_.lente) {                                                               // la cornice del paese, e quante cose ci sono dentro
    int cose = 0;
    for (const auto& [l, v] : insegne) if (Carta::in_centro(mappa_.posto(l))) cose += static_cast<int>(v.size());
    const auto p = mappa_.schermo({272, 182});
    for (int i = 0; i < 64; i += 4) { t.rettangolo(p->first + i, p->second, 2, 1, BUIO); t.rettangolo(p->first + i, p->second + 43, 2, 1, BUIO); if (i < 44) { t.rettangolo(p->first, p->second + i, 1, 2, BUIO); t.rettangolo(p->first + 63, p->second + i, 1, 2, BUIO); } }
    if (cose) { t.rettangolo(p->first + 49, p->second - 9, 20, 17, BUIO); t.rettangolo(p->first + 50, p->second - 8, 18, 15, ROSSO); piccolo_.al_centro(t, p->first + 59, p->second - 8, n(cose), BIANCO); }
  }
  // chi è in viaggio, e tu
  for (int i = 0; i < 5; ++i) {
    const Tratta& q = k.tratte[u(i)];
    if (q.da == q.a || ora < q.parte || ora >= q.arriva || (viaggia && k.oggi.incontrato == i && q.parte == tragitto_.parte)) continue;
    bool sinistra = false;
    const auto p = Carta::lungo(mappa_.via(q.da, q.a), static_cast<float>(ora - q.parte) / static_cast<float>(std::max(1, q.arriva - q.parte)), &sinistra);
    mappa_.veicolo(t, p, sinistra, VERNICE[u(i)], false, true);
  }
  if (viaggia) {
    bool sinistra = false;
    const float f = static_cast<float>(tragitto_.passo) / static_cast<float>(tragitto_.dura);
    mappa_.tracciato(t, tragitto_.via, CREMA, false);
    const auto p = Carta::lungo(tragitto_.via, f * f * (3 - 2 * f), &sinistra);
    mappa_.veicolo(t, p, sinistra, ACCENTI + 11, true, true);
  } else {
    mappa_.segno(t, mappa_.posto(qui), AMBRA, true);
    if (const auto p = mappa_.schermo(mappa_.posto(qui))) mappa_.veicolo(t, {mappa_.posto(qui).first + (mappa_.lente ? 5 : 16), mappa_.posto(qui).second + 2}, false, ACCENTI + 11, true, false);
  }
  const auto mirino = [&](int l, Colore c) { if (const auto p = mappa_.schermo(mappa_.posto(l))) for (const int sx : {-1, 1}) for (const int sy : {-1, 1}) { t.rettangolo(p->first + sx * 9 - (sx > 0 ? 4 : 0), p->second + sy * 9, 5, 1, c); t.rettangolo(p->first + sx * 9, p->second + sy * 9 - (sy > 0 ? 4 : 0), 1, 5, c); } };
  mirino(meta_, BUIO); mirino(meta_, BIANCO);
  const int sotto = sotto_il_mouse();
  const bool dentro = mx_ >= MX && my_ >= MY && mx_ < MX + Carta::W && my_ < MY + Carta::H;
  if (const int l = dentro && sotto ? sotto : meta_; !viaggia) if (const auto p = mappa_.schermo(mappa_.posto(l))) {      // il cartellino con il nome
    const std::string nome = luogo(l);
    const int largo = piccolo_.misura(nome) + 10, px = std::clamp(p->first - largo / 2, MX + 2, MX + Carta::W - largo - 2), py = p->second + 13 > MY + Carta::H - 20 ? p->second - 34 : p->second + 13;
    t.rettangolo(px, py, largo, 17, BUIO); t.cornice(px, py, largo, 17, l == meta_ ? AMBRA : BORDO);
    piccolo_.scrivi(t, px + 5, py + 1, nome, CREMA);
  }
  t.cornice(MX - 1, MY - 1, Carta::W + 2, Carta::H + 2, BORDO);

  // la striscia di sotto
  linea_del_giorno(t, MX, SY + 3, Carta::W);
  const auto v = viaggia ? std::vector<Voce>{} : voci_valle();
  scelta_ = std::clamp(scelta_, 0, std::max(0, static_cast<int>(v.size()) - 1));
  std::string detto;
  if (messaggio_) for (std::size_t i = visti_; i < s.eventi.size(); ++i) if (const auto r = riga(s.eventi[i]); !r.empty()) detto += (detto.empty() ? "" : " ") + r;
  if (viaggia) { const Frase& f = FINESTRINO[u(tragitto_.frase)]; medio_.paragrafo(t, MX, SY + 30, Carta::W, T(f.it, f.en), CREMA, 2); }
  else if (!detto.empty()) medio_.paragrafo(t, MX, SY + 30, Carta::W, detto, ACQUA, 2);
  else if (!v.empty()) medio_.paragrafo(t, MX, SY + 30, Carta::W, v[u(scelta_)].nota, SPENTO, 2);
  int px = MX;
  const auto dato = [&](Carta::Icona i, const std::string& r, Colore c) { mappa_.icona(t, px, SY + 67, i); px = piccolo_.scrivi(t, px + 13, SY + 64, r, c) + 14; };
  dato(Carta::chiave, T("Ricambi ", "Parts ") + n(k.ricambi) + "/6", k.ricambi >= 2 ? CREMA : SPENTO);
  if (c_.episodi() & RISERVA) dato(Carta::tanica, T("Taniche ", "Cans ") + n(k.taniche), k.taniche ? CREMA : SPENTO);
  dato(Carta::pista, T("Luoghi visti ", "Sites seen ") + n(static_cast<long>(k.partito ? k.visti.size() : 1)) + "/36", SPENTO);
  if (k.base) dato(Carta::tenda, luogo(k.base), SPENTO);
  if (s.invito) piccolo_.scrivi(t, px, SY + 64, T("21:00 da ", "21:00 at ") + gente(s.invito->chi), VERDE);
  px = MX;
  const auto tasto = [&](const char* it, const char* en, bool vivo, std::function<void()> f) { const std::string r = T(it, en); const int largo = medio_.misura(r) + 18; bottone(t, px, SY + 80, largo, 20, {r, "", std::move(f), vivo ? AMBRA : CREMA}, -1, false); px += largo + 6; };
  tasto("{K} Radio KBUG", "{K} KBUG radio", false, [this] { apri_radio(); });
  if (w) tasto("{C} Colonia", "{C} Colony", pagina_ == Pagina::colonia, [this] { premi_valle(Tasto::colonia); });
  tasto("{G} Prossimo luogo", "{G} Next site", false, [this] { premi_valle(Tasto::guida); });
  if (c_.episodi() & PAESE) tasto("{P} Paese", "{P} People", false, [this] { apri_paese(Scheda::gente); });
  tasto("{R} Registro", "{R} Logbook", false, [this] { premi_valle(Tasto::segnale); });
  tasto("{M} Copione", "{M} Story", false, [this] { vista_ = Vista::scena; scelta_ = 0; });

  // il pannello del luogo
  int alto = 20;
  const int quante = static_cast<int>(v.size());
  if (quante > 11) alto = 17;
  const int cima = ALTO - 6 - quante * (alto + 2);
  for (int i = 0; i < quante; ++i) bottone_valle(t, PX, cima + i * (alto + 2), PW, alto, v[u(i)], i);
  if (pagina_ == Pagina::colonia && w) { pannello_colonia(t, cima); return; }
  if (viaggia) meta_ = qui;
  pannello_luogo(t, cima);
}

void Gioco::pannello_luogo(Tela& t, int cima) {
  const Stato& s = c_.stato();
  const Contea& k = s.contea;
  const Bollettino& b = k.oggi;
  const int l = meta_, qui = s.luogo, atto = s.atto(), arrivo = c_.adesso() + (l == qui ? 0 : c_.percorso(l).minuti);
  const auto& f = a_.immagine("fondo/" + n(a_.luogo(l).fondo));
  const int altezza = cima < 330 ? 74 : 110, y0 = altezza < 100 ? 60 : 46;
  for (int y = 0; y < altezza; ++y) for (int x0 = 0; x0 < PW; ++x0) {                  // la finestra sul posto, con i bordi più scuri
    const float dx = static_cast<float>(x0 - PW / 2) / (PW * .5f), dy = static_cast<float>(y - altezza / 2) / (static_cast<float>(altezza) * .5f);
    const int luce = std::clamp(static_cast<int>(4.4f - dx * dx * 1.2f - dy * dy * .9f + retino(x0, y) - .5f), 1, 4);
    t.pixel(PX + x0, MY + y, static_cast<Colore>(f.px[u((y0 + y) * 320 + 18 + x0)] * LIVELLI + luce));
  }
  t.cornice(PX - 1, MY - 1, PW + 2, altezza + 2, BORDO);
  int y = MY + altezza + 5;
  medio_.scrivi(t, PX, y, luogo(l), AMBRA);
  y += 17;
  const auto& q = a_.luogo(l);
  const bool sempre = q.apre == 0 && q.chiude >= 24, aperto = c_.aperto(l, arrivo);
  piccolo_.scrivi(t, PX, y, sempre ? std::string(T("Sempre aperto", "Always open")) : orologio(q.apre * 60) + "–" + orologio(q.chiude * 60) + (aperto ? "" : l == qui ? T(" · chiuso", " · closed") : T(" · chiuso all’arrivo", " · closed on arrival")), aperto ? SPENTO : ROSSO);
  piccolo_.a_destra(t, PX + PW, y, l == qui ? T("sei qui", "you are here") : noto(k.visti, l) ? T("già visto", "seen before") : "", l == qui ? VERDE : SPENTO);
  y += 17;

  std::vector<std::pair<std::string, Colore>> righe;
  const auto dici = [&](std::string r, Colore c) { for (auto& p : piccolo_.righe(r, PW)) righe.push_back({p, c}); };
  for (std::size_t i = 0; i < b.luoghi.size(); ++i) if (b.luoghi[i] == l) { dici("KBUG: " + (b.esiti[i] == Esito::attesa ? x("kbug." + n(b.storie[i])) + " " + maiuscola(esito_chiamata(i)) : esito_chiamata(i)) + ".", b.esiti[i] == Esito::attesa || b.esiti[i] == Esito::perso ? ROSSO : VERDE); }
  if (s.giorno == 8 && !k.elmer && (l == 18 || l == 31)) dici(c_.adesso() <= 1020 ? l == 18 ? T("Elmer è lassù, inseguito da una formica. Va raggiunto entro le 17.", "Elmer is up there with an ant behind him. Reach him by 17:00.") : T("Il distributore è vuoto. Elmer è al cono sud-ovest, e grida nella radio.", "The station is empty. Elmer is at the southwest cone, shouting into the radio.") : T("Troppo tardi: hanno portato Elmer al Melville.", "Too late: they took Elmer to Melville."), ROSSO);
  else if (l == 31 && !c_.elmer_aperto()) dici(s.giorno == 3 ? T("Elmer è a pesca. Oggi niente benzina.", "Elmer has gone fishing. No gas today.") : s.giorno == 8 ? T("Elmer si riposa. Torna domani.", "Elmer is resting. Back tomorrow.") : s.giorno == 12 && k.elmer ? T("Elmer è al laboratorio.", "Elmer is at the lab.") : T("Elmer è ferito. Il distributore resta chiuso.", "Elmer is hurt. The station stays closed."), AMBRA);
  if (l == 31 && k.elmer) { if (const auto o = Campagna::finestra_taniche(s.giorno); o[1]) dici(noto(k.ritiri, s.giorno + 1) ? std::string(T("Tanica di oggi ritirata.", "Today’s can collected.")) : T("Tanica pronta dalle ", "Can ready from ") + n(o[0]) + T(" alle ", " to ") + n(o[1]) + ".", VIOLA); }
  if (c_.occupato(l)) dici(T("Occupato dalla colonia: niente lavori né ricambi.", "Taken by the colony: no work, no parts."), ROSSO);
  if (k.sicuro[u(l)] > s.giorno) dici(T("Protetto fino al giorno ", "Safe through day ") + n(std::min(15, k.sicuro[u(l)])) + ".", VERDE);
  if (const Colonna* w = c_.colonna()) {
    if (w->a == l && !w->esito) dici(T("La colonia punta qui: arriva alle 18.", "The colony is coming here: 18:00."), ROSSO);
    if (w->da == l && !w->esito) dici(c_.occupato(l) ? T("Da qui parte la colonna di oggi.", "Today’s column starts here.") : T("La tana. Resta attiva fino alla spedizione.", "The burrow. Active until the expedition."), ROSSO);
    if (k.esca == l) dici(T("L’esca è pronta per domani.", "The lure is set for tomorrow."), ACQUA);
  }
  if (const Ronda* r = c_.ronda(); r && r->luogo == l && !r->esito) dici(T("Ronda delle 18: ", "18:00 watch: ") + nome_di(r->chi) + T(", forza ", ", strength ") + n(r->forza) + T(" su ", " of ") + n(r->serve) + ".", r->forza >= r->serve ? VERDE : AMBRA);
  if (b.chiuso == l) dici(T("Chiuso per i danni di ieri.", "Closed after yesterday’s damage."), ROSSO);
  for (int i = 0; i < 5; ++i) if (c_.dove(i) == l) dici(nome_di(i) + T(" è qui", " is here") + (c_.adesso() < k.tratte[u(i)].parte && k.tratte[u(i)].a != l ? T(" fino alle ", " until ") + orologio(k.tratte[u(i)].parte) : "") + ".", VERNICE[u(i)]);
    else if (k.tratte[u(i)].a == l && c_.adesso() < k.tratte[u(i)].arriva && !c_.dove(i)) dici(nome_di(i) + T(" arriva alle ", " arrives at ") + orologio(k.tratte[u(i)].arriva) + ".", VERNICE[u(i)]);
  {
    std::string chi;                                                                  // i cinque contatti hanno già la loro riga
    for (const int i : presenti(l)) if (i >= 5) chi += (chi.empty() ? "" : ", ") + gente(i);
    if (!chi.empty()) dici(T("Qui: ", "Here: ") + chi + (chi.back() == '.' ? "" : "."), SPENTO);
  }
  if (l != qui && c_.percorso(l).minuti > Campagna::TEMPO - c_.spesi()) dici(T("In questo turno non c’è più tempo per arrivarci: servono ", "Not enough time left this shift: it takes ") + durata(c_.percorso(l).minuti) + ".", AMBRA);
  if (c_.inagibile(l)) dici(T("Danni da incendio: oggi si ripulisce, niente lavori.", "Fire damage: cleaning up today, no work."), ROSSO);
  if (!c_.occupato(l) && b.chiuso != l && !c_.inagibile(l) && c_.lavoro(l) >= 0) {
    const auto d = c_.depositi();
    if (noto(k.usati, atto * 100 + l)) dici(T("In questo atto qui hai già lavorato.", "You have already worked here this act."), SPENTO);
    else {
      if (l != qui) dici(x("lavoro." + n(l)) + ": " + effetto(l) + ".", CREMA);
      if (std::find(d.begin(), d.end(), l) != d.end()) dici(T("Deposito: ricambi doppi.", "Cache: double parts."), AMBRA);
    }
  }
  const int spazio = (cima - 6 - y) / 14;
  const Frase& ritratto = RITRATTI[u(l)];
  const auto parole = piccolo_.righe(T(ritratto.it, ritratto.en), PW);
  if (static_cast<int>(parole.size() + righe.size()) <= spazio) { for (const auto& r : parole) { piccolo_.scrivi(t, PX, y, r, SPENTO); y += 14; } y += std::min(6, (spazio - static_cast<int>(parole.size() + righe.size())) * 14); }
  for (int i = 0; i < std::min(spazio, static_cast<int>(righe.size())); ++i) { piccolo_.scrivi(t, PX, y, righe[u(i)].first, righe[u(i)].second); y += 14; }
}

void Gioco::pannello_colonia(Tela& t, int cima) {
  const Contea& k = c_.stato().contea;
  const Colonna& w = *c_.colonna();
  int y = MY;
  medio_.scrivi(t, PX, y, T("La marcia della colonia", "The colony on the march"), AMBRA); y += 22;
  const auto dici = [&](const std::string& r, Colore c, int prima = 0) { if (y + 14 <= cima - 6) y = piccolo_.paragrafo(t, PX, y + prima, PW, r, c, std::max(1, (cima - 6 - y - prima) / 14)); };
  dici("A  " + luogo(w.da), CREMA);
  dici("B  " + luogo(w.a), AMBRA);
  dici(durata(w.minuti) + T(" di marcia, livello ", " on the march, level ") + n(w.livello), SPENTO);
  dici(w.esca ? T("Hanno seguito il richiamo.", "They followed the lure.") : std::array{T("Oggi cercano miniere ed esplosivi.", "Today they want mines and explosives."), T("Oggi cercano acqua e bestiame.", "Today they want water and livestock."), T("Oggi vogliono tagliare le comunicazioni.", "Today they want to cut communications.")}[u(w.piano)], CREMA, 6);
  if (w.mancata) dici(T("L’esca di ieri è stata coperta da una chiamata KBUG.", "Yesterday’s lure was drowned out by a KBUG call."), SPENTO);
  if (w.tagliata) dici(T("Rifornimenti tagliati: alla ronda bastano 5 punti in meno.", "Supply line cut: the watch needs 5 points less."), VERDE);
  else if (!w.esito && c_.occupato(w.da)) dici(T("Libera A entro le 18: alla ronda serviranno 5 punti in meno.", "Clear A by 18:00 and the watch will need 5 points less."), ACQUA);
  if (const Ronda* r = c_.ronda()) {
    if (w.esito) dici(w.esito == TIENE ? T("La colonna è stata respinta.", "The column was repelled.") : T("Il bersaglio è caduto.", "The target has fallen."), w.esito == TIENE ? VERDE : ROSSO, 6);
    else if (r->esito == ANNULLATA) dici(T("Nessuna ronda: alle 18 il bersaglio cade.", "No watch: the target falls at 18:00."), ROSSO, 6);
    else {
      dici(T("Alle 18 lo difende ", "Defended at 18:00 by ") + nome_di(r->chi) + (c_.stato().contea.tratte[u(r->chi)].arriva > 1080 ? T(", ma arriva alle ", ", but arrives at ") + orologio(c_.stato().contea.tratte[u(r->chi)].arriva) : ""), CREMA, 6);
      misura_ronda(t, PX, y + 3, PW, *r); y += 34;
    }
  }
  dici(T("Luoghi occupati: ", "Sites taken: ") + n(static_cast<long>(k.occupati.size())), k.occupati.empty() ? VERDE : ROSSO, 6);
  std::string presi;
  for (const int l : k.occupati) presi += (presi.empty() ? "" : ", ") + luogo(l);
  if (!presi.empty()) dici(presi, SPENTO);
  if (k.esca) dici(T("Esca per domani: ", "Tomorrow’s lure: ") + luogo(k.esca), ACQUA);
}

void Gioco::misura_ronda(Tela& t, int px, int py, int w, const Ronda& r) {
  const int massimo = std::max({r.serve, r.forza, 1}), pieno = (w - 4) * r.forza / massimo, soglia = (w - 4) * r.serve / massimo;
  t.rettangolo(px, py, w, 11, BUIO); t.cornice(px, py, w, 11, BORDO);
  for (int k = 0; k < pieno; ++k) if (k % 6 < 5) t.rettangolo(px + 2 + k, py + 2, 1, 7, r.forza >= r.serve ? VERDE : AMBRA);
  t.rettangolo(px + 1 + soglia, py - 2, 2, 15, BIANCO);
  piccolo_.scrivi(t, px, py + 14, T("Forza ", "Strength ") + n(r.forza) + T(", ne servono ", ", needs ") + n(r.serve), r.forza >= r.serve ? VERDE : AMBRA);
}

// ---- KBUG, Elmer, registro -------------------------------------------------------------------------------------------

void Gioco::vista_radio(Tela& t) {
  const Stato& s = c_.stato();
  const Bollettino& b = s.contea.oggi;
  barra(t);
  // a sinistra le chiamate, a destra le persone: in mezzo resta Dusty
  t.rettangolo(12, 36, 312, 338, NOTTE); t.cornice(12, 36, 312, 338, BORDO);
  medio_.scrivi(t, 22, 41, T("Chiamate di oggi", "Today’s calls"), AMBRA);
  int y = 62;
  for (std::size_t i = 0; i < b.luoghi.size(); ++i) {
    const bool persa = b.esiti[i] == Esito::perso, attesa = b.esiti[i] == Esito::attesa;
    mappa_.icona(t, 22, y + 3, attesa || persa ? Carta::sos : Carta::scudo);
    medio_.scrivi(t, 38, y, luogo(b.luoghi[i]), CREMA);
    y = piccolo_.paragrafo(t, 22, y + 18, 292, x("kbug." + n(b.storie[i])), SPENTO, 3);
    y = piccolo_.paragrafo(t, 22, y, 292, maiuscola(esito_chiamata(i)), persa ? ROSSO : attesa ? AMBRA : VERDE, 2) + 9;
  }
  if (b.chiuso) y = piccolo_.paragrafo(t, 22, y, 292, luogo(b.chiuso) + T(": chiuso, ieri non è arrivato nessuno.", ": closed, nobody came yesterday."), ROSSO, 2) + 6;
  if (!b.finito) piccolo_.paragrafo(t, 22, y, 292, nome_di(b.riserva) + T(" è di riserva e può intervenire alla scadenza: ", " is on standby and may step in at the deadline: ") + stato_riserva(b.riserva) + ".", SPENTO, std::max(1, (362 - y) / 14));

  t.rettangolo(636, 36, 312, 338, NOTTE); t.cornice(636, 36, 312, 338, BORDO);
  medio_.scrivi(t, 646, 41, T("Dove sono gli altri", "Where the others are"), AMBRA);
  y = 61;
  for (int i = 0; i < 5; ++i) {
    t.rettangolo(646, y + 2, 9, 9, BUIO); t.rettangolo(647, y + 3, 7, 7, VERNICE[u(i)]);
    const int px = piccolo_.scrivi(t, 660, y, nome_di(i), CREMA) + 8;
    for (int k = 0; k < 4; ++k) t.rettangolo(px + k * 8, y + 4, 6, 6, k < s.fiducia[u(i)] ? ACQUA : TASTO_VIVO);
    if (i == b.squadra) piccolo_.a_destra(t, 938, y, T("in servizio", "on duty"), AMBRA); else if (i == b.riserva) piccolo_.a_destra(t, 938, y, T("di riserva", "standby"), SPENTO);
    y = piccolo_.paragrafo(t, 660, y + 14, 278, maiuscola(dove_si_trova(i)), SPENTO, 2) + 3;
  }
  if (const Ronda* r = c_.ronda()) {
    y = std::max(y + 2, 262);
    t.rettangolo(646, y - 3, 292, 1, BORDO);
    if (r->esito) piccolo_.paragrafo(t, 646, y + 2, 292, riga_valle({s.giorno, 1080, Fatto::ronda, {r->chi, r->luogo, r->esito == ANNULLATA ? int{RONDA_ANNULLA} : r->esito}}), r->esito == TIENE ? VERDE : ROSSO, 5);
    else {
      y = piccolo_.paragrafo(t, 646, y + 2, 292, T("Ronda delle 18: ", "18:00 watch: ") + nome_di(r->chi) + " → " + luogo(r->luogo), CREMA, 2);
      misura_ronda(t, 646, y + 3, 292, *r);
      if (y + 48 <= 370) piccolo_.paragrafo(t, 646, y + 34, 292, T("Se tiene, stasera un danno in meno.", "If it holds, one less damage tonight."), SPENTO, 1);
    }
  }
  scena_.velo(t, 380, 160);
  t.rettangolo(0, 380, LARGO, 1, AMBRA);
  bollettino(t);
  medio_.scrivi(t, 16, 388, "KBUG 57 · Dusty", AMBRA);
  medio_.paragrafo(t, 16, 408, 500, x("radio." + n(s.giorno)), CREMA, 6);
  elenco(t, voci_radio());
}

void Gioco::vista_elmer(Tela& t) {
  barra(t);
  scena_.velo(t, 380, 160);
  t.rettangolo(0, 380, LARGO, 1, AMBRA);
  medio_.scrivi(t, 16, 388, "Elmer", AMBRA);
  medio_.paragrafo(t, 16, 408, 500, x("elmer." + n(c_.stato().giorno + 1)), CREMA, 7);
  elenco(t, voci_elmer());
}

// Le voci in basso a destra, con la nota di quella scelta
void Gioco::elenco(Tela& t, const std::vector<Voce>& v) {
  scelta_ = std::clamp(scelta_, 0, std::max(0, static_cast<int>(v.size()) - 1));
  const int passo = v.size() > 8 ? 15 : v.size() > 6 ? 17 : 20;
  for (int i = 0; i < static_cast<int>(v.size()); ++i) bottone_valle(t, 540, 386 + i * passo, 404, passo - 2, v[u(i)], i);
  const int y = 389 + static_cast<int>(v.size()) * passo;
  if (y + 14 <= ALTO) piccolo_.paragrafo(t, 540, y, 404, v[u(scelta_)].nota, SPENTO, (ALTO - y) / 14);
}

void Gioco::vista_registro(Tela& t) {
  const Stato& s = c_.stato();
  const Contea& k = s.contea;
  titolo(t, T("Registro della valle", "Valley logbook"));
  // questa pellicola
  struct { int viaggi = 0, guida = 0, lungo = 0, attesa = 0, lavori = 0, ricambi = 0, insieme = 0, passaggi = 0, esche = 0, liberati = 0; } q;
  for (const Evento& e : s.eventi) {
    const auto& d = e.dati;
    const auto strada = [&](int m) { ++q.viaggi; q.guida += m; q.lungo = std::max(q.lungo, m); };
    if (e.fatto == Fatto::strada) { if (d[0] == ASPETTA_POCO) q.attesa += 5; else if (d[0] > VAI_VIA || d[0] < ACCOMPAGNA + 5) { strada(d[3]); q.passaggi += d[0] < VAI_VIA; } }
    else if (e.fatto == Fatto::valle) { if (d[0] < LAVORA) strada(0); q.lavori += d[0] == LAVORA; q.ricambi += d[0] == FRUGA ? d[2] : 0; q.attesa += d[0] == ASPETTA_ORA ? 60 : 0; }
    else if (e.fatto == Fatto::radio) q.insieme += d[0] == 6;
    else if (e.fatto == Fatto::colonia) { q.esche += d[1] == ESCA; q.liberati += d[1] == LIBERA; }
  }
  q.guida += diretti_minuti();
  int y = 54;
  medio_.scrivi(t, 16, y, T("Questa pellicola", "This reel"), AMBRA); y += 24;
  const auto riga2 = [&](const char* it, const char* en, const std::string& r, Colore c = CREMA) { piccolo_.scrivi(t, 16, y, T(it, en), SPENTO); piccolo_.a_destra(t, 300, y, r, c); y += 16; };
  riga2("Viaggi", "Trips", n(q.viaggi)); riga2("Al volante", "At the wheel", durata(q.guida));
  riga2("Luoghi visti", "Sites seen", n(static_cast<long>(k.partito ? k.visti.size() : 1)) + "/36"); riga2("Lavori finiti", "Jobs done", n(q.lavori));
  riga2("Ricambi trovati", "Parts found", n(q.ricambi)); riga2("Ore collaborate", "Hours of teamwork", n(q.insieme)); riga2("Passaggi dati", "Rides given", n(q.passaggi)); riga2("Tempo perso ad aspettare", "Time spent waiting", durata(q.attesa));
  y += 3;
  riga2("Emergenze risolte da te", "Emergencies you handled", n(k.aiuti), k.aiuti ? VERDE : CREMA);
  int squadre = 0; for (const int i : k.uscite) squadre += i;
  riga2("… dalle squadre", "… by the crews", n(squadre)); riga2("… dai volontari", "… by volunteers", n(k.riserve)); riga2("Senza soccorsi", "No rescue", n(k.perse), k.perse ? ROSSO : CREMA);
  if (c_.episodi() & MARCIA) {
    const auto conta = [&](int e) { return std::count_if(k.ronde.begin(), k.ronde.end(), [&](const Ronda& r) { return r.esito == e; }); };
    y += 3;
    riga2("Ronde che hanno tenuto", "Watches that held", n(conta(TIENE)), VERDE); riga2("Ronde cadute o annullate", "Watches lost or called off", n(conta(CEDE) + conta(ANNULLATA)));
    riga2("Luoghi occupati adesso", "Sites taken right now", n(static_cast<long>(k.occupati.size())), k.occupati.empty() ? CREMA : ROSSO); riga2("Luoghi liberati", "Sites freed", n(q.liberati)); riga2("Esche piazzate", "Lures set", n(q.esche));
  }
  if (c_.episodi() & VOCI) {
    const auto fuochi = [&](int e) { return std::count_if(s.roghi.begin(), s.roghi.end(), [&](const Rogo& r) { return r.esito == e; }); };
    long gesti = 0, voci = 0;
    for (const Abitante& p : s.gente) gesti += std::count_if(p.diario.begin(), p.diario.end(), [](const Memoria& m) { return m.cosa == Cosa::ascolto || m.cosa == Cosa::mano; });
    for (const Notizia& f : s.notizie) voci += f.verificata >= 0;
    riga2("Ascolti e aiuti in paese", "Townsfolk heard and helped", n(gesti));
    riga2("Voci verificate", "Rumors verified", n(voci) + "/" + n(static_cast<long>(s.notizie.size())));
    riga2("Stanze salvate: tu · paese", "Rooms saved: you · town", n(fuochi(Rogo::salvo)) + " · " + n(fuochi(Rogo::domato)));
    riga2("Stanze perdute", "Rooms lost", n(fuochi(Rogo::perso)), fuochi(Rogo::perso) ? ROSSO : CREMA);
  }
  if (c_.episodi() & OMBRE) {
    const auto carte = [&](auto f) { return static_cast<long>(std::count_if(s.gente.begin(), s.gente.end(), f)); };
    riga2("Serate a casa d’altri", "Evenings spent visiting", n(carte([](const Abitante& p) { return p.casa.giorno >= 0; })));
    riga2("Fascicoli chiusi", "Files closed", n(carte([](const Abitante& p) { return p.fascicolo.chiuso > 0; })) + "/" + n(carte([](const Abitante& p) { return p.fascicolo.aperto; })));
    riga2("Inchieste chiuse da te", "Cases you closed", n(static_cast<long>(std::count_if(s.ombre.begin(), s.ombre.end(), [](const Ombra& f) { return f.chiusa && f.chiusa_da < 0; }))) + "/" + n(static_cast<long>(s.ombre.size())));
  }
  if (c_.episodi() & NOTTURNE) {
    long sentiti = 0; for (const Notte& w : s.notti) for (const Convegno& p : w.convegni) sentiti += p.ascoltato;
    riga2("Turni di notte in salvo", "Night workers safe", n(static_cast<long>(std::count_if(s.lasciti.begin(), s.lasciti.end(), [](const Lascito& f) { return f.stato == Lascito::lavora || f.stato == Lascito::salvo; }))) + "/3");
    riga2("Notti fuori · incontri uditi", "Nights out · meetings heard", n(static_cast<long>(s.notti.size())) + " · " + n(sentiti));
  }
  if (c_.episodi() & RISERVA) riga2("Taniche di Elmer", "Elmer’s cans", n(static_cast<long>(k.ritiri.size())) + "/4");
  // i quindici giorni
  constexpr int GX = 330;
  medio_.scrivi(t, GX, 54, T("Giorno per giorno", "Day by day"), AMBRA);
  for (int g = 0; g < GIORNI; ++g) {
    const int gy = 80 + g * 29;
    t.rettangolo(GX - 4, gy - 3, 318, 27, g == s.giorno && s.fase != Fase::conclusa ? TASTO_VIVO : g % 2 ? NOTTE : BUIO);
    medio_.a_destra(t, GX + 18, gy + 2, n(g + 1), g <= s.giorno ? CREMA : BORDO);
    if (g < static_cast<int>(k.storia.size())) {
      const auto& h = k.storia[u(g)];
      for (std::size_t i = 0; i < h.esiti.size(); ++i) t.rettangolo(GX + 30 + static_cast<int>(i) * 14, gy + 4, 11, 11, h.esiti[i] == Esito::tu ? VERDE : h.esiti[i] == Esito::perso ? ROSSO : h.esiti[i] == Esito::squadra ? ACQUA : AMBRA);
    }
    if (g < static_cast<int>(k.colonne.size()) && k.colonne[u(g)].esito) {
      const Colonna& w = k.colonne[u(g)];
      mappa_.icona(t, GX + 64, gy + 5, w.esito == TIENE ? Carta::scudo : Carta::formica);
      piccolo_.scrivi(t, GX + 80, gy + 2, luogo(w.a), w.esito == TIENE ? VERDE : ROSSO);
    } else if (g > s.giorno || (g < static_cast<int>(k.colonne.size()))) piccolo_.scrivi(t, GX + 80, gy + 2, "…", BORDO);
  }
  // quello che resta fra una partita e l'altra
  constexpr int CX = 664;
  medio_.scrivi(t, CX, 54, T("Passaporto della valle", "Valley passport"), AMBRA);
  const auto quanti = [](const auto& v) { return std::count_if(v.begin(), v.end(), [](int i) { return i > 0; }); };
  y = 78;
  const auto raccolta = [&](const char* it, const char* en, long a, const auto& v, bool luoghi) {
    piccolo_.scrivi(t, CX, y, T(it, en), CREMA); piccolo_.a_destra(t, LARGO - 16, y, n(a) + "/36", a == 36 ? VERDE : SPENTO); y += 18;
    for (int i = 0; i < 36; ++i) {
      const int id = luoghi ? c_.visibili()[u(i)] : i, px = CX + i % 12 * 23, py = y + i / 12 * 23;
      const bool si = v[u(id)] > 0;
      t.rettangolo(px, py, 20, 20, si ? Colore{ACCENTI + 13} : Colore{TASTO}); t.cornice(px, py, 20, 20, si ? Colore{ACCENTI + 2} : Colore{BORDO});
      piccolo_.al_centro(t, px + 10, py + 3, n(i + 1), si ? BIANCO : BORDO);
      if (mx_ >= px && my_ >= py && mx_ < px + 20 && my_ < py + 20) cartellino_ = luoghi ? luogo(id) + (si ? " ×" + n(v[u(id)]) : "") : si ? x("kbug." + n(id)) : T("Un’emergenza che non hai ancora risolto di persona.", "An emergency you haven’t handled in person yet.");
    }
    y += 76;
  };
  cartellino_.clear();
  raccolta("Luoghi raggiunti", "Sites reached", quanti(passaporto_.visti), passaporto_.visti, true);
  raccolta("Lavori conosciuti", "Jobs learned", quanti(passaporto_.lavori), passaporto_.lavori, true);
  raccolta("Emergenze risolte di persona", "Emergencies handled in person", quanti(passaporto_.storie), passaporto_.storie, false);
  piccolo_.paragrafo(t, CX, y, LARGO - CX - 16, cartellino_.empty() ? T("Questo resta fra una pellicola e l’altra. Passa sulle caselle per leggerle.", "This carries over between reels. Hover over the squares to read them.") : cartellino_, cartellino_.empty() ? SPENTO : ACQUA, 4);
  y += 62;
  for (int i = 0; i < 5; ++i) { t.rettangolo(CX + i % 3 * 95, y + 17 + i / 3 * 16, 7, 7, VERNICE[u(i)]); piccolo_.scrivi(t, CX + i % 3 * 95 + 11, y + 14 + i / 3 * 16, n(k.uscite[u(i)]) + " " + nome_di(i), CREMA); }
  piccolo_.scrivi(t, CX, y - 2, T("Chiamate risolte dalle squadre:", "Calls handled in this reel:"), SPENTO);
}

// I viaggi diretti non lasciano scritta la durata nell'evento: si ricava dal registro, rigiocando la pellicola una volta sola
int Gioco::diretti_minuti() {
  const auto& r = c_.stato().registro;
  if (minuti_fino_ != r.size() || minuti_seme_ != c_.stato().seme) {
    minuti_guida_ = 0;
    Campagna c(a_.orari(), c_.stato().seme, c_.episodi());
    for (const int id : r) { if (id > VAI && id < LAVORA) minuti_guida_ += c.tragitto(c.stato().luogo, id - VAI); c.scegli(id); }
    minuti_fino_ = r.size(); minuti_seme_ = c_.stato().seme;
  }
  return minuti_guida_;
}

void Gioco::sfoglia(bool avanti) {
  if (avanti && seguito_) pagine_.push_back(seguito_);
  else if (!avanti && pagine_.size() > 1) pagine_.pop_back();
  seguito_ = 0;
}

// La seconda pagina dell'aiuto: come si gira, e che cosa vogliono dire le insegne
void Gioco::aiuto_valle(Tela& t) {
  int y = 50;
  for (const char* r : {
         T("Con {M} apri la carta. Ogni turno vale cinque ore: puoi girare la valle a minuti, oppure usare una delle voci del copione, che chiude il turno. Quello che fai in giro resta fatto in tutti e due i casi.", "Press {M} for the map. Each shift is worth five hours: roam the valley by the minute, or use one of the story choices, which ends the shift. Whatever you did on the road stays done either way."),
         T("Una volta per atto ogni luogo offre un lavoro o una ricerca di ricambi. Con due ricambi e un’ora, l’officina prepara una carica, rinforza un distretto o monta il campo base da cui partirai ogni mattina.", "Once per act each site offers a job or a search for parts. With two parts and an hour, the workshop builds a charge, fortifies a district or sets up the base camp where your mornings begin."),
         T("KBUG annuncia le emergenze. La squadra di turno ne raggiunge una sola: puoi deviarla una volta, o andarci tu. Dove non arriva nessuno, il giorno dopo il luogo è chiuso.", "KBUG announces emergencies. The crew on duty reaches only one: you can redirect them once, or go yourself. Where nobody shows up, the site is closed the next day."),
         T("Ogni giorno qualcosa rallenta una strada. Se conviene, la carta propone una deviazione. Elmer può liberarla col carro attrezzi, e dal giorno 10, se l’hai salvato, ti dà taniche per il lanciafiamme.", "Every day something slows a road down. When it pays, the map suggests a detour. Elmer can clear it with his tow truck, and from day 10, if you saved him, he gives you cans for the flamethrower."),
         T("La colonia marcia da un luogo all’altro. Alle 18 una ronda prova a fermarla: falle avere una carica, una barricata o la tua fiducia, oppure taglia la strada liberando il punto di partenza. Con un’esca decidi tu dove andrà domani.", "The colony marches from site to site. At 18:00 a watch tries to stop it: give them a charge, a barricade or your trust, or cut the line by clearing the starting point. A lure lets you choose where it goes tomorrow.")
       }) y = medio_.paragrafo(t, 24, y, 912, r, CREMA) + 2;
  y += 2;
  medio_.scrivi(t, 24, y, T("Sulla carta", "On the map"), AMBRA); y += 24;
  const std::initializer_list<std::pair<Carta::Icona, const char*>> insegne{
      {Carta::sos, T("emergenza in corso", "emergency under way")}, {Carta::cassa, T("deposito: ricambi doppi", "cache: double parts")}, {Carta::pista, T("l’indizio del copione", "the story lead")},
      {Carta::raid, T("dove colpirà il raid", "where the raid will hit")}, {Carta::telefono, T("qualcuno ti cerca", "someone needs you")}, {Carta::carica, T("si ritira una carica", "a charge to collect")},
      {Carta::chiave, T("si ripara un distretto", "a district to repair")}, {Carta::formica, T("tana o luogo occupato", "burrow or taken site")}, {Carta::scudo, T("luogo protetto", "protected site")},
      {Carta::richiamo, T("esca per domani", "tomorrow’s lure")}, {Carta::tanica, T("tanica pronta da Elmer", "can ready at Elmer’s")}, {Carta::tenda, T("il tuo campo base", "your base camp")},
      {Carta::bobina, T("prova di un nastro", "evidence for a tape")}, {Carta::busta, T("qui un biglietto è atteso", "a note is awaited here")}, {Carta::fiamma, T("incendio in paese", "fire in town")},
      {Carta::ingrandimento, T("oggetto o registro da trovare", "item or log to find")}};
  int i = 0;
  for (const auto& [ic, r] : insegne) { mappa_.icona(t, 24 + i % 3 * 304, y + 3, ic); piccolo_.scrivi(t, 40 + i % 3 * 304, y, r, CREMA); if (i++ % 3 == 2) y += 18; }
  y += i % 3 ? 22 : 4;
  const std::initializer_list<std::pair<Colore, const char*>> punti{{BIANCO, T("mai visto", "not seen yet")}, {VERDE, T("già visto", "seen before")}, {BORDO, T("già usato in questo atto", "used this act")}, {ROSSO, T("occupato", "taken")}, {RUGGINE, T("chiuso oggi", "closed today")}};
  int px = 24;
  for (const auto& [c, r] : punti) { t.rettangolo(px, y + 3, 7, 7, BUIO); t.rettangolo(px + 1, y + 4, 5, 5, c); px = piccolo_.scrivi(t, px + 13, y, r, SPENTO) + 26; }
  y += 26;
  i = 0;
  for (const auto& [k, d] : std::initializer_list<std::pair<const char*, const char*>>{
         {"{↑} {↓} {←} {→}", T("scegli un luogo", "pick a site")}, {T("{E} / {Invio}", "{E} / {Enter}"), T("scorri le voci / esegui", "cycle actions / confirm")}, {"{G}", T("prossimo luogo che conta", "next site that matters")},
         {T("{Spazio}", "{Space}"), T("torna da te / +5 min", "back to you / +5 min")}, {"{K}", T("radio KBUG", "KBUG radio")}, {"{C}", T("marcia della colonia", "colony march")}, {"{R}", T("registro della valle", "valley logbook")}, {"{P}", T("gente, prove, inchieste", "people, files, cases")}}) {
    medio_.scrivi(t, 24 + i % 3 * 304, y, k, AMBRA); medio_.scrivi(t, 108 + i % 3 * 304, y, d, CREMA);
    if (i++ % 3 == 2) y += 20;
  }
}

void Gioco::aiuto_paese(Tela& t) {
  int y = 50;
  for (const char* r : {
         T("Con {P} apri il paese: trentotto persone con impegni, umore e un progetto loro. Chi ascolti ti affida un biglietto; chi aiuti e ascolti ti confida un segreto. I contatti che vanno d’accordo si coprono a vicenda. In ogni atto due di loro litigano per un nastro: cerca la prova, poi riuniscili.", "Press {P} for the town: thirty-eight people with plans, moods and a project of their own. Listen and you get a note to deliver; listen and help and you hear a secret. Contacts who get along cover for each other. Each act, two of them fall out over a tape: find the evidence, then bring them together."),
         T("Ognuno ha anche una pista sua ({J} nella scheda): l’indizio dice quando, la confidenza con chi. Le voci arrivano storte: chiedi la fonte, verifica sul posto, poi chiarisci o informa tutti da KBUG. Una volta per atto brucia una stanza del paese: hai tempo fino alle 21, o ci pensa chi è lì.", "Everyone also has a lead of their own ({J} in their file): the clue tells you when, trust tells you with whom. Rumors arrive bent: ask for the source, check the scene, then set it straight or tell everyone from KBUG. Once per act a room in town burns: you have until 21:00, or it is up to whoever is there."),
         T("Chi ti conosce un po’ può invitarti per le 21, e poi di nuovo. Sul tavolo ci sono un diario, una fotografia e una lettera: puoi guardarne due. Il diario avvicina e consola, la fotografia vale come indizio, la lettera riavvicina due persone.", "Whoever knows you a little may invite you for 21:00, and again later. On the table are a diary, a photograph and a letter: you may look at two. The diary brings you closer and comforts, the photograph counts as the clue, the letter brings two people together."),
         T("Da ogni visita nasce un fascicolo. Con la foto e la lettera si controlla l’alibi: due luoghi, due orari, una strada in mezzo. L’oggetto si recupera sul posto. Poi scegli: a Wells, che ne ricava un aiuto per la ronda; a chi l’ha perso; o, se l’alibi è falso, un ricatto.", "Every visit opens a file. With the photo and the letter you check the alibi: two places, two times, one road between them. The item is recovered on site. Then you choose: Wells, who turns it into help for the watch; its owner; or, if the alibi is false, blackmail."),
         T("Tre volte sparisce un carico della ronda e qualcuno fa un nome. Il registro del cancello dice quale camion è uscito, la copia carbone allo Star chi lo guidava: insieme dicono se il testimone protegge un parente, un collega o un amore nascosto. Pubblica il nome, o media in privato. Se aspetti troppo, qualcun altro chiude il caso.", "Three times a shipment for the watch goes missing and someone names a name. The gate log says which truck left, the carbon copy at the Star who drove it: together they show whether the witness is protecting a relative, a colleague or a hidden love. Publish the name, or settle it in private. Wait too long and someone else closes the case."),
         T("Il quinto giorno Jackie ti chiede un passaggio alla Società di Nettuno. Solo allora: la chiave che la fa uscire, o il campione che serve a Wells. Il settimo giorno Jackie ha qualcosa da dirti; se l’hai lasciata là, prima va trovata.", "On day five Jackie asks you for a ride to the Neptune Society. Only then: the key that gets her out, or the sample Wells needs. On day seven Jackie has something to tell you; if you left her there, you must find her first."),
         T("Chi ha passato una brutta giornata ne porta il peso, e l’umore cala ogni sera. Parenti e colleghi telefonano; tu puoi dare una mano o leggere insieme il diario. Nella scheda, i pallini accanto ai nomi dicono chi è di famiglia (ambra), chi è collega (azzurro) e, quando lo scopri, chi è una vecchia fiamma (rosso).", "Whoever had a bad day carries it, and their mood drops every night. Relatives and colleagues call; you can lend a hand or read the diary together. In their file, the dots beside the names mark family (amber), colleagues (blue) and, once you find out, an old flame (red).")
       }) y = medio_.paragrafo(t, 24, y, 912, r, CREMA) + 4;
  y += 4;
  int i = 0;
  for (const auto& [k, d] : std::initializer_list<std::pair<const char*, const char*>>{
         {"{P}", T("apri il paese / pagina dopo", "open town / next page")}, {"{↑} {↓} {←} {→}", T("persona, fascicolo, voce", "person, file, action")}, {"{G}", T("chi è qui con te", "who is here with you")},
         {"{J}", T("la sua vita / la sua pista", "their life / their lead")}, {T("{E}, {G} in visita", "{E}, {G} visiting"), T("l’oggetto, il ritratto", "the object, the portrait")}, {T("{Invio}, 1–9", "{Enter}, 1–9"), T("esegui", "confirm")}}) {
    medio_.scrivi(t, 24 + i % 2 * 460, y, k, AMBRA); medio_.scrivi(t, 184 + i % 2 * 460, y, d, CREMA);
    if (i++ % 2) y += 20;
  }
}
