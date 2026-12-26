// La figlia di Nettuno vista da Gioco: le tre scene dei giorni 5, 6 e 7, a pagine, con le parole del 1989. Il coltello sta in duello.cpp.
#include <algorithm>

#include "app/gioco.hpp"

using namespace nucleo;
using namespace grafica;

namespace {
constexpr int CASA = 24, SEDE = 27, SCERIFFO = 32, CAVA = 20;
}  // namespace

// Una pagina: chi si vede, dove, chi parla (o il Doc che racconta) e che cosa dice
std::vector<Gioco::Foglietto> Gioco::copione() const {
  const auto doc = [&](Volto_ v, int dove, std::string s) { return Foglietto{v, dove, true, std::move(s)}; };
  const auto dice = [&](Volto_ v, int dove, const char* k) { return Foglietto{v, dove, false, x(std::string("nettuno.") + k)}; };
  const auto narra = [&](Volto_ v, int dove, const char* k) { return doc(v, dove, x(std::string("nettuno.") + k)); };
  using enum Volto_;
  switch (seguito_nettuno_) {
    case CHIAVE: return {doc(jackie, SEDE, T("Le misi in mano la chiave della porta di servizio. Due giri, poi una spinta. Ci saremmo rivisti a casa mia fra due giorni.", "I slipped her the key to the service door. Two turns and a push. We would meet at my place in two days.")), narra(jackie, SEDE, "sede.4")};
    case LIQUIDO: return {dice(tunica, SEDE, "capanno"), narra(jackie, SEDE, "sede.4"), doc(tunica, SEDE, T("Riempita la fiala, la portai a Wells. Domani avrei chiesto a Billy Bob di rivedere Jackie.", "I filled the vial and took it to Wells. Tomorrow I would ask Billy Bob to let me see Jackie."))};
    case BOB_VINTO: return {narra(jackie, SEDE, "vinta")};
    case BOB_FERISCE: return {narra(giacca, SEDE, "persa")};
    case BOB_LASCIATO: return {dice(giacca, SEDE, "fuga.0"), narra(giacca, SEDE, "fuga.1")};
    default: break;
  }
  if (c_.stato().giorno == 4) return {dice(jackie, CASA, "invito"), narra(tunica, SEDE, "sede.0"), dice(tunica, SEDE, "sede.1"), narra(jackie, SEDE, "sede.2"), dice(tunica, SEDE, "sede.3"),
    doc(jackie, SEDE, T("Sulla porta di servizio c’era ancora la chiave. Dietro la sede, dal capanno sventrato, colava un liquido ambrato. Avevo pochi secondi.", "The key was still in the service door. Behind the hall, amber fluid dripped from the ruined shed. I had seconds to act."))};
  if (c_.stato().giorno == 5) return {dice(sceriffo, SCERIFFO, "sceriffo"), dice(giacca, SEDE, "bob.0"), narra(giacca, SEDE, "bob.1")};
  std::vector<Foglietto> v;
  if (c_.jackie_alla_cava()) v.push_back(dice(jackie, CAVA, "cava"));
  v.push_back(dice(jackie, CASA, "casa.0")); v.push_back(narra(jackie, CASA, "casa.1")); v.push_back(narra(jackie, CASA, "casa.2")); v.push_back(dice(jackie, CASA, "casa.3"));
  const std::string f = candidato(1, c_.stato().giorni[7].indizio);
  v.push_back(doc(jackie, CASA, T("M-1 era solo l’ultima tappa segnata sul registro. Ma a margine Jackie aveva scritto «", "M-1 was just the last stop in the log. But in the margin Jackie had written “") + f + T(" — nessuna reazione». Potevo escluderla.", " — no reaction.” I could rule it out.")));
  return v;
}

void Gioco::entra_nettuno(int seguito) {
  if (!seguito && c_.mosse_nettuno().empty()) return;
  seguito_nettuno_ = seguito;
  foglietto_ = 0; scelta_ = 0; vista_ = Vista::scena;
  suoni_.push_back(seguito == BOB_FERISCE ? "suono/hurt1" : "suono/voice1");
}

void Gioco::lascia_nettuno() { foglietto_ = -1; seguito_nettuno_ = 0; scelta_ = 0; }

// La campagna si muove subito; le pagine che seguono raccontano soltanto
void Gioco::decide_nettuno(int id) {
  lascia_nettuno();
  if (!scegli(id) || id == JACKIE_PARLA) return;
  entra_nettuno(id);
}

std::vector<Gioco::Voce> Gioco::voci_nettuno() {
  const int pagine = static_cast<int>(copione().size());
  const int g = c_.stato().giorno;
  if (foglietto_ + 1 < pagine) return {{T("Continua", "Continue"), "", [this] { ++foglietto_; scelta_ = 0; suoni_.push_back("suono/click"); }, AMBRA}};
  if (seguito_nettuno_) return {{seguito_nettuno_ == BOB_FERISCE ? T("Apri gli occhi", "Open your eyes") : T("Torna in città", "Back to town"),
    seguito_nettuno_ == CHIAVE ? T("Jackie torna il giorno 7", "Jackie is back on day 7") : seguito_nettuno_ == LIQUIDO ? T("Domani: il referto di Wells, e Billy Bob", "Tomorrow: Wells’s report, and Billy Bob") : seguito_nettuno_ == BOB_VINTO ? T("Jackie parla il giorno 7", "Jackie talks on day 7") : seguito_nettuno_ == BOB_FERISCE ? T("Ti hanno portato al Melville. Jackie: alla cava il giorno 7", "They took you to Melville. Jackie: at the quarry on day 7") : T("Cerca Jackie alla cava domattina", "Look for Jackie at the quarry tomorrow morning"),
    [this] { lascia_nettuno(); }, AMBRA}};
  if (g == 4) return {{T("Passa la chiave a Jackie", "Slip Jackie the key"), T("Fuga sicura: il giorno 7 parlerà lei", "A safe escape: on day 7 she will talk"), [this] { decide_nettuno(CHIAVE); }, AMBRA},
                      {T("Preleva il liquido", "Collect the fluid"), T("Domani, da Wells: carica +1, fiducia +1. Ma Jackie resta dentro, e domani c’è Billy Bob", "Tomorrow, from Wells: charge +1, trust +1. But Jackie stays in, and Billy Bob is waiting"), [this] { decide_nettuno(LIQUIDO); }, ACQUA}};
  if (g == 5) return {{T("Affrontalo", "Fight him"), T("Vinci: Jackie esce con te. Perdi: Melville", "Win: Jackie leaves with you. Lose: Melville"), [this] { entra_duello(false, 2); }, AMBRA},
                      {T("Fuggi", "Flee"), T("Nessuna ferita, ma domani Jackie va cercata alla cava, e ci vuole la mattina", "No wounds, but tomorrow you must search the quarry for Jackie, and it takes the morning"), [this] { decide_nettuno(BOB_LASCIATO); }, CREMA}};
  return {{T("Lasciala dormire", "Let her sleep"), T("Una frequenza esclusa. ", "One frequency ruled out. ") + std::string(c_.jackie_alla_cava() ? T("Sono ormai le 15", "It is 15:00 by now") : T("Non è passato tempo", "No time lost")), [this] { decide_nettuno(JACKIE_PARLA); }, AMBRA}};
}

void Gioco::premi_nettuno(Tasto k) {
  if (k == Tasto::esc) { lascia_nettuno(); return; }              // non ha ancora deciso: si torna quando si vuole
  if (k == Tasto::sinistra) { if (foglietto_) { --foglietto_; scelta_ = 0; } return; }
  if (k == Tasto::salva) { avvisa(salva() ? T("Partita salvata", "Game saved") : T("Salvataggio non riuscito", "Could not save")); return; }
  if (k == Tasto::carica) { avvisa(carica() ? T("Partita caricata", "Game loaded") : T("Nessuna partita valida", "No valid save")); return; }
  const auto v = voci_nettuno();
  const int m = static_cast<int>(v.size());
  if (k == Tasto::giu) scelta_ = (scelta_ + 1) % m;
  if (k == Tasto::su) scelta_ = (scelta_ + m - 1) % m;
  const int i = k == Tasto::invio || (m == 1 && (k == Tasto::spazio || k == Tasto::destra)) ? std::min(scelta_, m - 1) : k >= Tasto::n1 && k <= Tasto::n9 ? static_cast<int>(k) - static_cast<int>(Tasto::n1) : -1;
  if (i >= 0 && i < m) { const auto f = v[static_cast<std::size_t>(i)].fai; f(); }
}

void Gioco::disegna_nettuno(Tela& t) {
  constexpr int Y = 384, H = ALTO - Y, X = 562, W = LARGO - X - 16;
  const auto fogli = copione();
  const auto& f = fogli[static_cast<std::size_t>(foglietto_)];
  scena_.disegna(t, quadro());
  barra(t);
  scena_.velo(t, Y, H);
  t.rettangolo(0, Y, LARGO, 1, AMBRA);
  // il titolo dell'episodio, su una targhetta sopra il testo
  const std::string capo = T("La figlia di Nettuno", "Neptune’s Daughter");
  const int largo = medio_.misura(capo) + 28;
  t.rettangolo(0, Y - 25, largo, 25, NOTTE); t.rettangolo(0, Y - 26, largo, 1, AMBRA); t.rettangolo(largo, Y - 26, 1, 26, AMBRA);
  medio_.scrivi(t, 14, Y - 21, capo, AMBRA);
  static constexpr std::array<std::array<const char*, 2>, 4> CHI{{{"Jackie", "Jackie"}, {"Billy Bob", "Billy Bob"}, {"Billy Bob", "Billy Bob"}, {"Lo sceriffo", "The sheriff"}}};
  grande_.scrivi(t, 16, Y + 8, f.doc ? "Doc" : CHI[static_cast<std::size_t>(f.chi)][t_.italiano ? 0 : 1], f.doc ? ACQUA : AMBRA);
  medio_.paragrafo(t, 16, Y + 38, 530, f.testo, CREMA);
  for (std::size_t i = 0; i < fogli.size(); ++i) t.rettangolo(16 + static_cast<int>(i) * 14, ALTO - 12, 10, 4, static_cast<int>(i) <= foglietto_ ? AMBRA : BORDO);
  const auto v = voci_nettuno();
  scelta_ = std::clamp(scelta_, 0, static_cast<int>(v.size()) - 1);
  int y = Y + 10;
  for (int i = 0; i < static_cast<int>(v.size()); ++i) {
    const Voce& q = v[static_cast<std::size_t>(i)];
    bottone(t, X, y, W, 28, q, i, true);
    y = (q.nota.empty() ? y + 30 : piccolo_.paragrafo(t, X + 8, y + 31, W - 16, q.nota, SPENTO, 3)) + 5;
  }
  piccolo_.scrivi(t, X, ALTO - 18, foglietto_ ? T("{←} rileggi   {Esc} ", "{←} back   {Esc} ") + std::string(seguito_nettuno_ ? T("chiudi", "close") : T("ci penso", "later")) : T("{Esc} ", "{Esc} ") + std::string(seguito_nettuno_ ? T("chiudi", "close") : T("ci penso", "later")), SPENTO);
}

std::string Gioco::riga_nettuno(int id, int nota) const {
  switch (id) {
    case CHIAVE: return T("Jackie ha la chiave della porta di servizio. Torna il giorno 7.", "Jackie has the service door key. Expect her back on day 7.");
    case LIQUIDO: return T("Il liquido del capanno è da Wells. Domani si torna da Billy Bob.", "The fluid from the shed is with Wells. Back to Billy Bob tomorrow.");
    case BOB_VINTO: return T("Jackie è al sicuro. Parlerà il giorno 7.", "Jackie is safe. She will talk on day 7.");
    case BOB_FERISCE: return T("Billy Bob ti ha ferito: ricovero al Melville. Jackie va cercata alla cava il giorno 7.", "Billy Bob wounded you: admitted to Melville. Look for Jackie at the quarry on day 7.");
    case BOB_LASCIATO: return T("Hai lasciato Billy Bob col coltello in mano. Jackie va cercata alla cava il giorno 7.", "You left Billy Bob holding his knife. Look for Jackie at the quarry on day 7.");
    default: return T("Jackie · Da escludere: ", "Jackie · Ruled out: ") + candidato(1, nota);
  }
}

Gioco::Voce Gioco::voce_nettuno() {
  const Stato& s = c_.stato();
  const bool cava = s.giorno == 6 && c_.jackie_alla_cava();
  return {s.giorno == 4 ? T("Società di Nettuno", "Neptune Society") : s.giorno == 5 ? T("Affronta Billy Bob", "Confront Billy Bob") : cava ? T("Cerca Jackie", "Find Jackie") : T("Ascolta Jackie", "Hear Jackie"),
          s.giorno == 4 ? T("Jackie vuole andare da suo padre. Solo oggi, senza perdere tempo", "Jackie wants to see her father. Today only, no time lost") : s.giorno == 5 ? T("Jackie è ancora là dentro. Solo oggi: si rischia il Melville", "Jackie is still in there. Today only: you risk Melville") : cava ? T("Alla cava, tutta la mattina: esclude una frequenza", "At the quarry, all morning: rules out one frequency") : T("È a casa tua: esclude una frequenza, senza perdere tempo", "She is at your place: rules out one frequency, no time lost"),
          [this] { entra_nettuno(); }, AMBRA};
}

int Gioco::posto_nettuno() const {
  if (c_.mosse_nettuno().empty()) return 0;
  return c_.stato().giorno < 6 ? SEDE : c_.jackie_alla_cava() ? CAVA : CASA;
}
