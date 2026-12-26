// Dopo le nove di sera, viste da Gioco: la visita a casa di qualcuno, i fascicoli che ne nascono e le tre inchieste sulle scorte sparite.
#include <algorithm>
#include <cmath>

#include "app/gioco.hpp"

using namespace nucleo;
using namespace grafica;

namespace {
std::size_t u(int i) { return static_cast<std::size_t>(i); }
std::string n(long v) { return std::to_string(v); }
std::string orologio(int m) { return (m < 600 ? "0" : "") + n(m / 60) + ":" + (m % 60 < 10 ? "0" : "") + n(m % 60); }
bool noto(const std::vector<int>& v, int k) { return std::find(v.begin(), v.end(), k) != v.end(); }
std::string punto(std::string s) { return s + (s.empty() || s.back() == '.' ? "" : "."); }
constexpr int STAR = 33, LABORATORIO = 26;
// la scrivania dei fascicoli ha una tavolozza sua: gli oggetti, poi quattro scale di sedici
constexpr int FOGLIO = 96, SEPPIA = 112, LEGNO = 128, MANILA = 144;
}  // namespace

// ---- La visita -------------------------------------------------------------------------------------------------------

std::string Gioco::documento(int i, int k) const {
  const Trama& p = c_.stato().gente[u(i)].trama;
  if (k == 0) return T("«", "“") + gente(i, 8) + T("»", "”");
  if (k == 1) return T("Sul retro della fotografia, a matita: ", "On the back of the photo, in pencil: ") + luogo(p.indizio) + ". " + T("E poi: ", "And then: ") + punto(gente(i, 6));
  return T("Una lettera firmata da ", "A letter signed by ") + punto(gente(p.compagno)) + " " + T("«", "“") + x("trama." + n(p.tema) + ".1") + " " + punto(gente(p.compagno)) + T("»", "”");
}

int Gioco::incorniciato(int i) const {
  std::vector<int> v;
  for (const Vicino& q : c_.cerchia(i)) if (q.tipo != 2) v.push_back(q.chi);
  return v.empty() ? profilo(i).amico : v[Campagna::mischia(c_.stato().seme, 0, i, 781) % v.size()];
}

Interno::Tracce Gioco::tracce(int i) const {
  Interno::Tracce q;
  if (!(c_.episodi() & CLIMA)) return q;
  const Stato& s = c_.stato();
  const Abitante& r = s.gente[u(i)];
  const auto poi = [&](Cosa k) { return r.casa.giorno >= 0 && std::any_of(r.diario.begin(), r.diario.end(), [&](const Memoria& m) { return m.giorno > r.casa.giorno && m.cosa == k; }); };
  q.lutto = std::any_of(s.lasciti.begin(), s.lasciti.end(), [&](const Lascito& f) { return f.erede == i && f.stato == Lascito::morto; });
  q.valigia = poi(Cosa::fuga); q.cenere = poi(Cosa::perso);
  q.resa = r.fascicolo.chiuso == RESTITUISCI; q.senza = r.fascicolo.preso && !q.resa;
  q.sigillo = r.finito >= 0; q.cupa = r.animo.tensione >= 4; q.visite = std::min(12, r.casa.visite);
  return q;
}

void Gioco::prepara_casa() {
  const auto& v = c_.stato().visita;
  if (!v) { interno_.congeda(); return; }
  if (interno_.ospite() == v->chi) return;
  const int j = incorniciato(v->chi);
  interno_.accogli(v->chi, a_.luogo(profilo(v->chi).luoghi[0]).fondo, static_cast<int>(Campagna::mischia(c_.stato().seme, 0, v->chi, 782) % 3), c_.simpatia(v->chi, j) < 0, scena_.fotografia(j, a_.luogo(profilo(j).luoghi[0]).fondo), tracce(v->chi), c_.episodi() & CLIMA ? c_.cielo(21) : Cielo::sereno);
  scelta_ = 0; mostrato_ = -1;
}

bool Gioco::muovi_casa(int id) {
  if (!c_.scegli(id)) return false;                  // gli eventi della notte si raccontano tutti insieme quando si esce
  if (id == ESCI) { suoni_.push_back("suono/click"); return true; }
  mostrato_ = id == ANCORA ? 5 : id - GUARDA;
  suoni_.push_back(id == SALUTA ? "suono/elbell" : id == ANCORA ? "suono/voice1" : id == GUARDA + 1 ? "suono/met" : "suono/click");
  if (id == SALUTA) { vista_ = Vista::scena; mostrato_ = -1; scelta_ = 0; return true; }
  const Visita& v = *c_.stato().visita;
  scelta_ = v.viste.size() + v.ancora >= 2 ? static_cast<int>(voci_casa().size()) - 1 : id == ANCORA ? 0 : (id - GUARDA + 1) % 3;
  return true;
}

// Le tre cose sul tavolo, restare a parlare, i programmi per dopo e, per ultimo, il saluto
std::vector<Gioco::Voce> Gioco::voci_casa() {
  const Visita& v = *c_.stato().visita;
  const Abitante& r = c_.stato().gente[u(v.chi)];
  const Trama& p = r.trama;
  const bool tardi = v.viste.size() + v.ancora >= 2, torna = r.casa.giorno >= 0;
  const auto cosa = [&](int k, const char* nome, std::string nota) {
    const bool prima = noto(r.casa.viste, k), vista = prima || noto(v.viste, k);
    return Voce{std::string(nome) + (prima ? T(k ? ", già vista" : ", già visto", ", already seen") : ""), vista ? std::string(T("{Invio} per rivedere.", "{Enter} shows it again.")) : tardi ? std::string(T("È tardi: due cose bastano per una sera.", "It is late: two things are enough for one evening.")) : std::move(nota), [this, k, vista] { if (vista) mostrato_ = k; else muovi_casa(GUARDA + k); }, vista ? Colore{ACQUA} : tardi ? Colore{SPENTO} : Colore{CREMA}};
  };
  std::vector<Voce> q{cosa(0, T("Il diario", "The diary"), T("Confidenza, umore e progetto +1. Consola, e fa passare la gelosia.", "Trust, mood and project +1. Comforts, and cures jealousy.")),
          cosa(1, T("La fotografia", "The photograph"), T("Vale come l’indizio della sua pista: dice dove, e con che cosa.", "Counts as the clue to their lead: it says where, and with what.")),
          cosa(2, T("La lettera", "The letter"), std::string(T("Li riavvicina di due", "Brings them two steps closer")) + (p.esito == Trama::aperta ? T(", e l’incontro può arrivare già domani.", ", and the meeting may come as soon as tomorrow.") : "."))};
  if (torna && !v.ancora && !tardi) q.push_back({T("Resta ad ascoltare", "Stay and listen"), T("Venti minuti: tensione −2, umore +1.", "Twenty minutes: tension −2, mood +1."), [this] { muovi_casa(ANCORA); }, VERDE});
  if (c_.episodi() & NOTTURNE) q.push_back({c_.stato().uscita ? T("Poi esci: sì", "Then go out: yes") : T("Poi esci: no", "Then go out: no"), T("Dopo la visita, Main Street a finestre accese. Il tempo passato qui conta.", "After the visit, Main Street by lit windows. Time spent here counts."), [this] { muovi_casa(ESCI); }, c_.stato().uscita ? VERDE : SPENTO});
  const bool niente = v.viste.empty() && !v.ancora;
  q.push_back({niente && !torna ? T("Rinuncia e vai via", "Skip it and leave") : T("Saluta e vai", "Say goodnight and leave"), torna ? T("Quello che non hai letto resta per la prossima volta.", "Whatever you haven’t read stays for next time.") : v.viste.empty() ? T("Se non guardi niente non nascerà nessun fascicolo.", "If you look at nothing, no file will be opened.") : T("Porti via una copia: nasce un fascicolo fra le prove.", "You take a copy with you: a file joins the evidence."), [this] { muovi_casa(SALUTA); }, AMBRA});
  return q;
}

void Gioco::premi_casa(Tasto k) {
  prepara_casa();
  const auto v = voci_casa();
  const int m = static_cast<int>(v.size());
  switch (k) {
    case Tasto::su: case Tasto::sinistra: scelta_ = (scelta_ + m - 1) % m; return;
    case Tasto::giu: case Tasto::destra: scelta_ = (scelta_ + 1) % m; return;
    case Tasto::usa: mostrato_ = 3; suoni_.push_back("suono/click"); return;
    case Tasto::guida: mostrato_ = 4; suoni_.push_back("suono/click"); return;
    case Tasto::esc: vista_ = Vista::menu; scelta_ = 0; return;
    case Tasto::aiuto: vista_ = Vista::aiuto; pagina_aiuto_ = 2; return;
    case Tasto::lingua: opzione(Impostazioni::lingua, t_.italiano); return;
    case Tasto::salva: avvisa(salva() ? T("Partita salvata", "Game saved") : T("Salvataggio non riuscito", "Could not save")); return;
    case Tasto::carica: avvisa(carica() ? T("Partita caricata", "Game loaded") : T("Nessuna partita valida", "No valid save")); return;
    default: break;
  }
  const int i = k == Tasto::invio || k == Tasto::spazio ? scelta_ : k >= Tasto::n1 && k <= Tasto::n9 ? static_cast<int>(k) - static_cast<int>(Tasto::n1) : -1;
  if (i >= 0 && i < m) { const auto f = v[u(i)].fai; f(); }
}

void Gioco::disegna_casa(Tela& t, Tavolozza& p) {
  prepara_casa();
  const Stato& s = c_.stato();
  const Visita& v = *s.visita;
  const int i = v.chi;
  const Abitante& r = s.gente[u(i)];
  unsigned viste = 0;
  for (const int k : v.viste) viste |= 1u << k;
  for (const int k : r.casa.viste) viste |= 1u << k;
  const bool torna = r.casa.giorno >= 0, senza = r.fascicolo.preso && r.fascicolo.chiuso != RESTITUISCI;
  const int passate = static_cast<int>(v.viste.size()) + v.ancora;
  int sopra = scelta_ < 3 ? scelta_ : -1;
  for (const int k : {0, 1, 2, 3, 4}) if (interno_.posto(k).ha(mx_, my_)) sopra = k;
  interno_.disegna(t, viste, sopra);
  interno_.colori(p);
  const auto voci = voci_casa();
  for (const int k : {0, 1, 2, 3, 4}) { const auto q = interno_.posto(k); zone_.push_back({q.x, q.y, q.w, q.h, k < 3 ? voci[u(k)].fai : [this, k] { mostrato_ = k; suoni_.push_back("suono/click"); }, k < 3 ? k : -1}); }

  // il foglio con quello che si legge, alto quanto serve
  constexpr int SW = 330, SX = LARGO - SW - 12, AW = SW - 24, AX = SX + 12;
  const Trama& f = r.trama;
  std::string capo, testo, resa;
  switch (mostrato_) {
    case 0: capo = T("Il diario", "The diary"); testo = documento(i, 0); resa = T("Un passo verso la confidenza, umore +1.", "One step closer, mood +1."); break;
    case 1: capo = T("La fotografia", "The photograph"); testo = documento(i, 1); resa = T("Il tuo taccuino segna il posto: è la sua pista.", "You note the place down: it is their lead."); break;
    case 2: capo = T("La lettera", "The letter"); testo = documento(i, 2); resa = T("Con ", "With ") + gente(f.compagno) + T(" ora va un po’ meglio.", " things are a little better now."); break;
    case 3: capo = T("L’oggetto sul tavolo", "The object on the table"); if (senza) { testo = r.fascicolo.chiuso ? T("Il posto è vuoto. Sul legno resta un segno più chiaro.", "The spot is empty. A paler mark stays on the wood.") : T("Il posto è vuoto: l’oggetto è nella tua borsa.", "The spot is empty: the object is in your bag."); break; } testo = "«" + gente(i, 6) + "»"; if (!t_.italiano) testo = "“" + gente(i, 6) + "”"; resa = f.buona ? T("Tiene a questo più che a tutto il resto.", "Nothing else matters as much.") : T("Quando lo guardi, cambia discorso.", "When you look at it, the subject changes."); break;
    case 4: {
      const int j = incorniciato(i);
      capo = T("Il ritratto alla parete", "The portrait on the wall");
      testo = gente(j) + ". " + (c_.simpatia(i, j) < 0 ? std::string(T("La cornice è incrinata.", "The frame is cracked.")) : T("Sul retro, un progetto annotato a matita: ", "On the back, a plan in pencil: ") + punto(gente(j, 0)));
      break;
    }
    case 5: capo = T("Avete parlato a lungo", "You talked for a long time"); testo = T("«", "“") + (ritrovo(i) == gente(i, 3) ? battuta(i) : ritrovo(i)) + T("»", "”"); resa = T("Tensione −2, umore +1.", "Tension −2, mood +1."); break;
    default: testo = torna && (c_.episodi() & CLIMA) ? T("«", "“") + ritrovo(i) + T("»", "”") : T("«", "“") + battuta(i) + T("»", "”");
  }
  const std::string titolo = T("A casa di ", "At home with ") + gente(i), ora = T("Giorno ", "Day ") + n(s.giorno + 1) + ", 21:" + (passate ? n(passate * 20) : "00") + (torna ? T("   visita n. ", "   visit no. ") + n(r.casa.visite + 1) : "");
  const std::string ospite = v.ospite ? gente(f.compagno) + T(" è qui con voi.", " is here too.") : "";
  const auto alta = [&](const Carattere& c, const std::string& q) { return q.empty() ? 0 : static_cast<int>(c.righe(q, AW).size()) * c.h(); };
  const int quante = static_cast<int>(voci.size()), passo = quante > 5 ? 19 : 21, hv = quante * passo, hn = 2 * piccolo_.h(), alto = 8 + alta(grande_, titolo) + 19 + (ospite.empty() ? 0 : 17) + 6 + (capo.empty() ? 0 : 20) + alta(medio_, testo) + 4 + alta(piccolo_, resa) + 8 + hv + hn + 6;
  int y = std::max(8, 374 - alto);
  const int base = std::max(374, y + alto);
  t.rettangolo(SX, y, SW, base - y, NOTTE); t.cornice(SX, y, SW, base - y, AMBRA);
  y = grande_.paragrafo(t, AX, y + 8, AW, titolo, AMBRA, 2);
  piccolo_.scrivi(t, AX, y, ora, SPENTO); piccolo_.a_destra(t, AX + AW, y, passate >= 2 ? T("è tardi", "it is late") : !passate ? torna ? T("due cose", "two things") : T("puoi guardare due cose", "you may look at two things") : (torna ? T("una cosa", "one thing") : T("ancora una cosa", "one more thing")), SPENTO); y += 19;
  if (!ospite.empty()) { piccolo_.scrivi(t, AX, y, ospite, VERDE); y += 17; }
  t.rettangolo(AX, y, AW, 1, BORDO); y += 6;
  if (!capo.empty()) { medio_.scrivi(t, AX, y, capo, AMBRA); y += 20; }
  y = medio_.paragrafo(t, AX, y, AW, testo, CREMA) + 4;
  if (!resa.empty()) piccolo_.paragrafo(t, AX, y, AW, resa, ACQUA);
  y = base - 6 - hn - hv;
  scelta_ = std::clamp(scelta_, 0, quante - 1);
  for (int k = 0; k < quante; ++k) bottone(t, AX, y + k * passo, AW, passo - 2, voci[u(k)], k, true);
  piccolo_.paragrafo(t, AX, y + hv, AW, voci[u(scelta_)].nota, SPENTO, 2);
}

// ---- I fascicoli -----------------------------------------------------------------------------------------------------

std::vector<int> Gioco::archivio_prove() const {
  std::vector<int> v;
  const auto& g = c_.stato().gente;
  for (int i = 0; i < static_cast<int>(g.size()); ++i) if (g[u(i)].fascicolo.aperto) v.push_back(i);
  std::stable_sort(v.begin(), v.end(), [&](int a, int b) { return g[u(a)].casa.giorno > g[u(b)].casa.giorno; });
  return v;
}

Gioco::Voce Gioco::voce_carte(int id) {
  const Stato& s = c_.stato();
  const auto fai = [&](std::string nome, const char* quanto, std::string nota, Colore c) { return Voce{std::move(nome) + "\t" + quanto, std::move(nota), [this, id] { muovi_paese(id); }, c}; };
  if (id >= INCHIESTA) {
    const Ombra& f = s.ombre[u((id - INCHIESTA) / 10)];
    switch ((id - INCHIESTA) % 10) {
      case CANCELLO: return fai(T("Esamina il registro del cancello", "Read the gate log"), "30 min", T("Dice quale camion è uscito, non chi guidava.", "It says which truck left, not who was driving."), ACQUA);
      case CARBONE: return fai(T("Ritira la copia carbone", "Collect the carbon copy"), "30 min", T("In archivio allo Star: due targhe, due nomi.", "On file at the Star: two plates, two names."), ACQUA);
      case DOMANDA: return f.domande ? fai(T("Chiedi una tregua a ", "Ask for a truce: ") + gente(f.testimone), "30 min", T("Si riavvicina a ", "Moves closer to ") + gente(f.accusato) + T(", che smette di nascondersi.", ", who stops hiding."), VERDE)
                                     : fai(T("Chiedi del camion a ", "Ask about the truck: ") + gente(f.testimone), "30 min", T("Avrai la targa, e un giorno in più prima che il caso si chiuda senza di te.", "You get the plate, and one more day before the case closes without you."), ACQUA);
      case PUBBLICA: return fai(T("Pubblica il nome", "Publish the name"), "30 min", T("In prima pagina chi guidava: ne perdi la fiducia, ma tutti sapranno com’è andata.", "The driver on the front page: you lose their trust, but everyone learns the truth."), ROSSO);
      default: return fai(T("Media in privato con ", "Settle it with ") + gente(f.accusato), "30 min", T("Nessun nome sul giornale. Fiducia e progetti avanti per tutti e due, e fra loro torna la pace.", "No name in the paper. Trust and projects move ahead for both, and peace returns between them."), VERDE);
    }
  }
  const int i = (id - FASCICOLO) / 10;
  const Abitante& r = s.gente[u(i)];
  const std::string altro = gente(r.trama.compagno);
  switch ((id - FASCICOLO) % 10) {
    case RISTAMPA: return fai(T("Ritira una ristampa della foto", "Collect a reprint of the photo"), "30 min", T("Lo Star conserva i negativi.", "The Star keeps the negatives."), ACQUA);
    case CHIEDI_LETTERA: return fai(T("Chiedi la lettera a ", "Ask for the letter: ") + altro, "30 min", T("Te ne dà una copia, e fate un passo verso la confidenza.", "You get a copy, and grow one step closer."), VERDE);
    case INTERCETTA: return fai(T("Intercetta la lettera", "Intercept the letter"), "30 min", T("Costa un passo di confidenza con ", "Costs one step of trust with ") + gente(i) + T(", e la voce gira.", ", and word gets around."), ROSSO);
    case PRENDI: return fai(T("Recupera l’oggetto", "Recover the item"), "1 h", punto(gente(i, 6)), ACQUA);
    case REGGE: return fai(T("I tempi tornano", "The timing fits"), "30 min", T("Chi scrive poteva essere arrivato in auto a quell’ora.", "The writer could have driven there by that time."), VERDE);
    case NON_REGGE: return fai(T("I tempi non tornano", "The timing is impossible"), "30 min", T("In così poco tempo in auto non ci si arriva.", "Nobody could drive there in so little time."), ROSSO);
    case A_WELLS: return fai(T("Consegna l’oggetto a Wells", "Hand the item to Wells"), "30 min", T("Le tracce avvisano la ronda di oggi: le servono ", "The traces warn today’s watch: it needs ") + n(noto(r.casa.viste, 0) ? 15 : 12) + T(" punti in meno. Entro le 18.", " points less. By 18:00."), ACQUA);
    case RESTITUISCI: return fai(T("Restituiscilo a ", "Return it to ") + gente(i), "30 min", T("In privato: ricuce il rapporto con ", "In private: mends things with ") + altro + T(", e i progetti vanno avanti.", ", and both projects move on."), VERDE);
    default: return fai(T("Ricatta ", "Blackmail ") + altro, "30 min", T("Una carica in cambio del silenzio. Con ", "A charge for your silence. Things will go sour with ") + altro + T(" si guasta tutto, e la voce gira.", ", and word gets around."), ROSSO);
  }
}

void Gioco::voci_carte(std::vector<Voce>& v) {
  const Stato& s = c_.stato();
  const bool valle = c_.in_valle();
  const auto mostra = [&](int l, const std::string& perche) { if (valle && l && l != s.luogo) v.push_back({T("Sulla carta: ", "On the map: ") + luogo(l), perche, [this, l] { guarda(l); }, CREMA}); };
  const auto persona = [&](int i, const std::string& perche) { v.push_back({gente(i) + "\t" + (c_.dove_abitante(i) == s.luogo && valle ? T("è qui", "is here") : ""), perche, [this, i] { apri_paese(Scheda::gente, i); }, CREMA}); };
  if (scheda_ == Scheda::ombre) {
    if (s.ombre.empty()) return;
    const Ombra& f = s.ombre[u(ombra_)];
    for (const int id : c_.mosse_ombra(ombra_)) v.push_back(voce_carte(id));
    if (!f.chiusa) {
      if (!f.registro_da) mostra(f.luogo, T("Il registro del cancello è qui.", "The gate log is here."));
      if (!f.copia_da || f.registro_da) mostra(STAR, f.copia_da ? T("Da qui si pubblica.", "This is where you publish.") : T("La copia carbone è in archivio.", "The carbon copy is on file."));
      if (f.rifugio && s.giorno == f.giorno + 1) mostra(f.rifugio, gente(f.accusato) + T(" oggi si tiene alla larga: cerca qui.", " is lying low today: look here."));
    }
    persona(f.testimone, T("Chi accusa.", "The accuser."));
    persona(f.accusato, T("Chi è sotto accusa.", "The accused."));
    if (!f.chiusa) persona(f.segugio, T("Indaga anche senza di te. Oggi: ", "On the case even without you. Today: ") + punto(intento(f.segugio)));
    return;
  }
  const auto q = archivio_prove();
  if (q.empty()) { v.push_back({T("Gente del paese", "Townsfolk"), T("Chi ti conosce un po’ può invitarti per le 21.", "Whoever knows you a little may invite you for 21:00."), [this] { apri_paese(Scheda::gente); }, CREMA}); return; }
  const Abitante& r = s.gente[u(fascicolo_)];
  const Fascicolo& f = r.fascicolo;
  for (const int id : c_.mosse_fascicolo(fascicolo_)) v.push_back(voce_carte(id));
  if (!f.chiuso) {
    if (!f.foto || !f.lettera) mostra(STAR, T("Allo Star si ristampano le foto e passa la posta.", "The Star reprints photos and handles the mail."));
    if (f.foto && !f.preso) mostra(r.trama.indizio, T("L’oggetto è qui.", "The item is here."));
    if (f.risolto && f.preso) mostra(LABORATORIO, T("Il laboratorio di Wells.", "Wells’s lab."));
  }
  persona(r.trama.compagno, T("Chi ha scritto la lettera.", "Who wrote the letter."));
  persona(fascicolo_, T("Chi ti ha invitato.", "Who invited you."));
}

void Gioco::pagina_prove(Tela& t, Tavolozza& p) {
  const Stato& s = c_.stato();
  // la tavolozza della scrivania
  const auto& cose = a_.immagine("oggetto/0").colori;
  for (int i = 0; i < 96; ++i) p[u(i)] = static_cast<std::uint32_t>(cose[u(i * 3)]) << 16 | static_cast<std::uint32_t>(cose[u(i * 3 + 1)]) << 8 | cose[u(i * 3 + 2)];
  const auto scala = [&](int da, std::uint32_t a, std::uint32_t b) { for (int i = 0; i < 16; ++i) { const auto k = [&](int giu) { const int x0 = static_cast<int>(a >> giu & 255), x1 = static_cast<int>(b >> giu & 255); return static_cast<std::uint32_t>(x0 + (x1 - x0) * i / 15) << giu; }; p[u(da + i)] = k(16) | k(8) | k(0); } };
  scala(FOGLIO, 0x4a2f28, 0xf6e6c0); scala(SEPPIA, 0x1a100e, 0xf4dfb4); scala(LEGNO, 0x10080c, 0xa8642f); scala(MANILA, 0x5c3a24, 0xe2b56e);
  const auto tono = [](int base, int i) { return static_cast<Colore>(base + std::clamp(i, 0, 15)); };
  // il legno: assi, venature e la luce di una lampada in alto
  for (int y = 31; y < 380; ++y) for (int x0 = 0; x0 < LARGO; ++x0) {
    const int asse = (y - 31) / 58, dentro = (y - 31) % 58;
    const float vena = std::sin(static_cast<float>(x0) * .011f + static_cast<float>(asse) * 2.1f + std::sin(static_cast<float>(y) * .35f + static_cast<float>(asse)) * 1.6f) + std::sin(static_cast<float>(y) * 1.7f + static_cast<float>(x0) * .004f) * .6f;
    const float dx = static_cast<float>(x0 - 420) / 560.f, dy = static_cast<float>(y - 120) / 330.f;
    t.pixel(x0, y, tono(LEGNO, static_cast<int>(10.5f - 7.f * (dx * dx + dy * dy) + vena * .9f + (retino(x0, y) - .5f) * 1.6f - (dentro == 0 ? 5.f : dentro == 1 ? -1.f : 0.f))));
  }
  const auto foglio = [&](int x0, int y0, int w, int h, int base, int chiaro) {                // un foglio con la sua ombra e un po' di grana
    for (int y = 0; y < h; ++y) for (int i = 0; i < w; ++i) if (const int px = x0 + i + 5, py = y0 + y + 6; py < 380 && px < LARGO && (px >= x0 + w || py >= y0 + h) && retino(px, py) < .7f) t.pixel(px, py, tono(LEGNO, 1));
    for (int y = 0; y < h; ++y) for (int i = 0; i < w; ++i) {
      const auto g = (static_cast<std::uint32_t>(x0 + i) * 374761393u + static_cast<std::uint32_t>(y0 + y) * 668265263u) * 1274126177u;
      const int bordo = std::min({i, w - 1 - i, y, h - 1 - y});
      t.pixel(x0 + i, y0 + y, tono(base, chiaro - (g >> 28 == 0) - (bordo == 0 ? 3 : static_cast<float>(bordo) < 9 * retino(i, y))));
    }
  };
  t.rettangolo(0, 380, LARGO, 160, NOTTE); t.rettangolo(0, 380, LARGO, 1, AMBRA);
  const auto archivio = archivio_prove();
  if (archivio.empty()) {
    foglio(250, 90, 460, 210, MANILA, 13);
    grande_.scrivi(t, 274, 104, T("Nessun fascicolo", "No files yet"), tono(FOGLIO, 1), false);
    int y = 140;
    for (const auto& q : medio_.righe(T("Ogni fascicolo nasce da una visita. Ascolta o aiuta qualcuno, poi chiedi se puoi passare alle 21: sul tavolo ci saranno un diario, una fotografia e una lettera. Guardane almeno una, e una copia finirà qui.", "Every file begins with a visit. Listen to someone or help them, then ask if you can drop by at 21:00: on the table you will find a diary, a photograph and a letter. Look at one at least, and a copy ends up here."), 412)) { medio_.scrivi(t, 274, y, q, tono(FOGLIO, 2), false); y += medio_.h(); }
    const auto v = voci_paese();
    elenco(t, v);
    return;
  }
  if (!noto(archivio, fascicolo_)) fascicolo_ = archivio.front();
  const Abitante& r = s.gente[u(fascicolo_)];
  const Trama& q = r.trama;
  const Fascicolo& f = r.fascicolo;
  const std::string altro = gente(q.compagno);
  const bool finita = s.fase == Fase::conclusa;

  // le linguette dei fascicoli, dal più recente
  for (std::size_t k = 0; k < archivio.size() && k < 14; ++k) {
    const int i = archivio[k], y = 42 + static_cast<int>(k) * 24;
    const Fascicolo& w = s.gente[u(i)].fascicolo;
    const bool io = i == fascicolo_, sopra = mx_ >= 10 && mx_ < 200 && my_ >= y && my_ < y + 22;
    foglio(io ? 16 : 10, y, 184, 21, MANILA, io ? 14 : sopra ? 11 : 8);
    t.disco(io ? 27 : 21, y + 10, 4, w.chiuso ? tono(FOGLIO, 5) : w.risolto && w.preso ? Colore{VERDE} : Colore{ROSSO});
    piccolo_.scrivi(t, io ? 37 : 31, y + 3, gente(i), tono(FOGLIO, io ? 0 : 1), false);
    const std::string g = n(s.gente[u(i)].casa.giorno + 1);
    piccolo_.scrivi(t, (io ? 194 : 188) - piccolo_.misura(g), y + 3, g, tono(FOGLIO, 4), false);
    zone_.push_back({10, y, 190, 22, [this, i] { fascicolo_ = i; scelta_ = 0; messaggio_ = false; }, -1});
  }

  // la cartella aperta
  constexpr int FX = 210, FY = 40, FW = 416, FH = 334;
  foglio(FX, FY, FW, FH, MANILA, 13);
  const auto scritta = [&](const Carattere& c, int px, int py, int w, const std::string& testo, int tinta, int massimo) { auto v = c.righe(testo, w); if (static_cast<int>(v.size()) > massimo) { v.resize(u(massimo)); v.back() += "…"; } for (const auto& riga1 : v) { c.scrivi(t, px, py, riga1, tono(FOGLIO, tinta), false); py += c.h(); } return py; };
  const std::string timbro = "LB–" + std::string(fascicolo_ < 9 ? "0" : "") + n(fascicolo_ + 1) + T("  visita del giorno ", "  visit, day ") + n(r.casa.giorno + 1);
  t.rettangolo(FX + 12, FY + 10, piccolo_.misura(timbro) + 14, 17, ACCENTI + 11);
  piccolo_.scrivi(t, FX + 19, FY + 11, timbro, CREMA, false);
  grande_.scrivi(t, FX + 12, FY + 32, gente(fascicolo_), tono(FOGLIO, 0), false);
  int y = scritta(medio_, FX + 12, FY + 62, 184, punto(gente(fascicolo_, 6)), 1, 3) + 4;
  y = scritta(piccolo_, FX + 12, y, 184, f.chiuso ? T("Consegnato.", "Handed over.") : f.preso ? T("In borsa dal giorno ", "In your bag since day ") + n(f.preso_il + 1) + "." : std::string(T("Ancora da recuperare.", "Still to be recovered.")), 4, 1) + 3;
  if (noto(r.casa.viste, 0)) scritta(piccolo_, FX + 12, y, 184, documento(fascicolo_, 0), 2, std::max(1, (FY + 188 - y) / piccolo_.h()));
  // l'oggetto, in grande: finché non è in borsa se ne vede solo il disegno
  const auto& o = a_.immagine("oggetto/" + n(fascicolo_));
  const int ox = FX + FW - 10 - o.w, oy = FY + 98 - o.h / 2 + 4;
  const bool qui = f.preso && !f.chiuso;
  for (int j = 0; j < o.h; ++j) for (int i = 0; i < o.w; ++i) if (const int v = o.px[u(j * o.w + i)]) {
    if (qui) { if (const int k = i + 6 < o.w ? 0 : 1; k || !o.px[u(std::min(o.h - 1, j + 1) * o.w + std::min(o.w - 1, i + 6))]) for (int d = 1; d < 6; ++d) if (retino(ox + i + d, oy + j + d) < .6f && ox + i + d < FX + FW) t.pixel(ox + i + d, oy + j + d, tono(MANILA, 5)); }
  }
  for (int j = 0; j < o.h; ++j) for (int i = 0; i < o.w; ++i) if (const int v = o.px[u(j * o.w + i)]) {
    if (qui) t.pixel(ox + i, oy + j, static_cast<Colore>(v));
    else { const int l = (cose[u(v * 3)] * 3 + cose[u(v * 3 + 1)] * 6 + cose[u(v * 3 + 2)]) / 10; if (static_cast<float>(l) / 255.f < retino(i, j) * .9f + .02f) t.pixel(ox + i, oy + j, tono(FOGLIO, 3)); }      // un disegno a matita
  }
  // la fotografia, con la graffetta
  constexpr int PX = FX + 12, PY = FY + 194, PW = 196, PH = 104;
  if (f.foto) {
    const int chiave = fascicolo_ * 100 + q.compagno;
    if (sviluppata_ != chiave || sviluppata_seme_ != s.seme) { pellicola_ = scena_.fotografia(q.compagno, a_.luogo(q.indizio).fondo); sviluppata_ = chiave; sviluppata_seme_ = s.seme; }
    foglio(PX, PY, PW, PH + 8, FOGLIO, 15);
    const auto [scuro, chiaro] = std::minmax_element(pellicola_.begin(), pellicola_.end());
    const float buio = *scuro, ampio = std::max(40.f, static_cast<float>(*chiaro) - buio);
    for (int j = 0; j < PH - 4; ++j) for (int i = 0; i < PW - 12; ++i) t.pixel(PX + 6 + i, PY + 6 + j, tono(SEPPIA, static_cast<int>((static_cast<float>(pellicola_[u((j * 3 / 2 + 22) * 320 + i * 3 / 2 + 22)]) - buio) / ampio * 14.f + retino(i, j) * 1.8f)));
    for (int k = 0; k < 22; ++k) { t.rettangolo(PX + 24, PY - 8 + k, 2, 1, tono(FOGLIO, 1)); t.rettangolo(PX + 24, PY - 8 + k, 1, 1, tono(FOGLIO, 12)); t.rettangolo(PX + 30, PY - 8 + k, 2, 1, tono(FOGLIO, 1)); t.rettangolo(PX + 30, PY - 8 + k, 1, 1, tono(FOGLIO, 12)); } t.rettangolo(PX + 25, PY - 9, 6, 1, tono(FOGLIO, 12)); t.rettangolo(PX + 25, PY + 14, 6, 1, tono(FOGLIO, 12));
    scritta(piccolo_, PX, PY + PH + 15, PW + 13, orologio(f.partenza) + "  " + luogo(q.indizio), 0, 1);
  } else { for (int i = 0; i < PW; i += 6) { t.rettangolo(PX + i, PY, 3, 1, tono(FOGLIO, 4)); t.rettangolo(PX + i, PY + PH, 3, 1, tono(FOGLIO, 4)); } for (int j = 0; j < PH; j += 6) { t.rettangolo(PX, PY + j, 1, 3, tono(FOGLIO, 4)); t.rettangolo(PX + PW, PY + j, 1, 3, tono(FOGLIO, 4)); } scritta(piccolo_, PX + 14, PY + 38, PW - 28, T("Manca la fotografia. Lo Star ne conserva il negativo.", "The photograph is missing. The Star keeps the negative."), 4, 3); }
  // la lettera
  constexpr int LX = FX + 222, LW = 184;
  if (f.lettera) {
    foglio(LX, PY - 2, LW, 130, FOGLIO, 14);
    for (int j = 1; j < 8; ++j) t.rettangolo(LX + 8, PY + 6 + j * 14, LW - 16, 1, tono(FOGLIO, 11));
    int ly = scritta(piccolo_, LX + 10, PY + 5, LW - 14, T("Ore ", "") + orologio(f.arrivo) + ", " + luogo(f.a), 0, 2);
    ly = scritta(piccolo_, LX + 10, ly, LW - 18, T("«A quell’ora ero già lì. Ho preso l’auto.»", "“I was already there by then. I drove.”"), 2, 3);
    ly = scritta(piccolo_, LX + 10, ly, LW - 18, altro, 0, 1);
    scritta(piccolo_, LX + 10, ly + 2, LW - 18, f.lettera == Fascicolo::star ? T("Copia intercettata allo Star.", "Copy intercepted at the Star.") : f.lettera == Fascicolo::testimone ? T("Copia avuta di persona.", "Copy given in person.") : T("Copia presa dalla visita.", "Copied during the visit."), 5, 2);
  } else { for (int i = 0; i < LW; i += 6) { t.rettangolo(LX + i, PY, 3, 1, tono(FOGLIO, 4)); t.rettangolo(LX + i, PY + 124, 3, 1, tono(FOGLIO, 4)); } for (int j = 0; j < 124; j += 6) { t.rettangolo(LX, PY + j, 1, 3, tono(FOGLIO, 4)); t.rettangolo(LX + LW, PY + j, 1, 3, tono(FOGLIO, 4)); } scritta(piccolo_, LX + 14, PY + 38, LW - 28, T("Manca la lettera di ", "Missing: the letter from ") + punto(altro), 4, 3); }

  // a destra: a che punto siamo, e l'alibi
  constexpr int SX = 636, SW = 312, AX = SX + 10, AW = SW - 20;
  t.rettangolo(SX, 38, SW, 336, NOTTE); t.cornice(SX, 38, SW, 336, BORDO);
  y = 44;
  medio_.scrivi(t, AX, y, T("A che punto siamo", "Where we stand"), AMBRA); y += 21;
  const auto stato = [&](bool si, const std::string& testo) { t.rettangolo(AX + 1, y + 4, 7, 7, si ? VERDE : TASTO_VIVO); y = piccolo_.paragrafo(t, AX + 16, y, AW - 16, testo, si ? CREMA : SPENTO, 1) + 1; };
  stato(f.foto, T("La fotografia", "The photograph")); stato(f.lettera, T("La lettera", "The letter"));
  stato(f.risolto, f.tentativi > f.risolto ? T("L’alibi (tentativi sbagliati: ", "The alibi (wrong guesses: ") + n(f.tentativi - f.risolto) + ")" : std::string(T("L’alibi", "The alibi")));
  stato(f.preso, T("L’oggetto", "The item"));
  stato(f.chiuso, f.chiuso == A_WELLS ? T("Consegnato a Wells", "Handed to Wells") : f.chiuso == RESTITUISCI ? T("Restituito", "Returned") : f.chiuso == RICATTA ? T("Usato per un ricatto", "Used for blackmail") : T("Una scelta: a chi darlo", "A choice: who gets it"));
  y += 4; t.rettangolo(AX, y, AW, 1, BORDO); y += 5;
  if (f.foto && f.lettera) {
    const nucleo::Tragitto via = c_.strada_breve(q.indizio, f.a);
    medio_.scrivi(t, AX, y, T("La sera prima dell’invasione", "The eve of the invasion"), AMBRA); y += 24;
    const auto ascissa = [&](int minuto) { return AX + (minuto - 780) * AW / 400; };
    t.rettangolo(AX, y + 18, AW, 1, SPENTO);
    for (int h = 13; h <= 19; ++h) { t.rettangolo(ascissa(h * 60), y + 15, 1, 7, SPENTO); piccolo_.scrivi(t, std::min(ascissa(h * 60) + 3, AX + AW - 14), y + 21, n(h), BORDO); for (int k = 1; k < 4 && h < 19; ++k) t.rettangolo(ascissa(h * 60 + k * 15), y + 17, 1, 3, BORDO); }
    if (f.risolto) { t.rettangolo(ascissa(f.partenza), y + 11, std::max(2, ascissa(f.partenza + via.minuti) - ascissa(f.partenza)), 4, c_.alibi_regge(fascicolo_) ? VERDE : ROSSO); }
    for (const auto& [quando, c] : {std::pair{f.partenza, Colore{ACQUA}}, std::pair{std::min(f.arrivo, 1176), Colore{AMBRA}}}) for (int k = 0; k < 6; ++k) t.rettangolo(ascissa(quando) - 5 + k, y + 4 + k, 11 - 2 * k, 1, c);
    y += 38;
    y = piccolo_.paragrafo(t, AX, y, AW, T("Foto ", "Photo ") + orologio(f.partenza) + ", " + luogo(q.indizio), ACQUA, 1);
    y = piccolo_.paragrafo(t, AX, y, AW, T("Lettera ", "Letter ") + orologio(f.arrivo) + ", " + luogo(f.a), AMBRA, 1) + 3;
    std::string strada = T("In auto servono almeno ", "By car it takes at least ") + n(via.minuti) + " min";
    for (std::size_t k = 0; k < via.via.size(); ++k) strada += (k ? ", " : T(", passando da ", ", by way of ")) + luogo(via.via[k]);
    y = piccolo_.paragrafo(t, AX, y, AW, strada + ".", CREMA, 3) + 3;
    if (f.risolto) piccolo_.paragrafo(t, AX, y, AW, (c_.alibi_regge(fascicolo_) ? T("I tempi tornano: fra i due orari passano ", "The timing fits: between the two there are ") : T("Una contraddizione: fra i due orari passano solo ", "A contradiction: between the two there are only ")) + n(f.arrivo - f.partenza) + " min.", c_.alibi_regge(fascicolo_) ? VERDE : ROSSO, 3);
    else piccolo_.paragrafo(t, AX, y, AW, T("Chi è nella foto poteva essere davvero dove dice la lettera? Confronta i due orari con la strada.", "Could the person in the photo really be where the letter says? Compare the two times with the drive."), SPENTO, 3);
  } else piccolo_.paragrafo(t, AX, y, AW, T("Con la foto e la lettera insieme si può controllare l’alibi: due luoghi, due orari e una strada in mezzo.", "With both the photo and the letter you can check the alibi: two places, two times and the road between them."), SPENTO, 5);
  if (f.chiuso) piccolo_.paragrafo(t, AX, 326, AW, T("Chiuso il giorno ", "Closed on day ") + n(f.finito + 1) + ". " + (f.chiuso == A_WELLS ? T("Wells ha trovato una traccia chimica: ronda avvisata a ", "Wells found a chemical trace: watch alerted at ") + luogo(f.meta) + T(", gliene bastano ", ", needing only ") + n(f.dopo) + "." : f.chiuso == RESTITUISCI ? std::string(T("I due hanno ripreso a parlarsi.", "The two are on speaking terms again.")) : std::string(T("Una carica in più, e un silenzio che non durerà.", "One more charge, and a silence that won’t last."))), f.chiuso == RICATTA ? ROSSO : VERDE, 3);

  y = 386;
  std::string esito;
  if (messaggio_) for (std::size_t i = visti_; i < s.eventi.size(); ++i) if (const auto testo = riga(s.eventi[i]); !testo.empty()) esito += (esito.empty() ? "" : " ") + testo;
  if (!esito.empty()) y = medio_.paragrafo(t, 16, y, 508, esito, ACQUA, 2) + 4;
  if (!finita && c_.in_valle() && !c_.mezzora() && !f.chiuso) y = piccolo_.paragrafo(t, 16, y, 508, c_.filo_aperto() ? T("Prima rispondi alla chiamata del copione ({M}).", "Answer the story call first ({M}).") : T("Per lavorare a un fascicolo serve almeno mezz’ora libera in questo turno.", "Working on a file takes at least half an hour of this shift."), AMBRA, 2) + 4;
  if (!finita && !f.chiuso) for (const int l : {q.indizio, STAR, LABORATORIO}) if (l == s.luogo && !c_.accessibile(l)) y = piccolo_.paragrafo(t, 16, y, 508, luogo(l) + T(": oggi non si entra, fra colonia e danni.", ": no way in today, between the colony and the damage."), ROSSO, 1) + 4;
  piccolo_.paragrafo(t, 16, y, 508, f.chiuso ? T("Il fascicolo resta in archivio.", "The file stays in the archive.") : f.risolto && f.preso ? T("Hai tutto. Wells ne farebbe un aiuto per la ronda di oggi. Restituirlo ricuce un rapporto.", "You have it all. Wells could turn it into help for today’s watch. Returning it mends a bond.") + std::string(c_.alibi_regge(fascicolo_) ? "" : T(" E con una bugia in mano si può anche ricattare.", " And with a lie in hand, there is always blackmail."))
      : T("Una foto e una lettera dicono dove si trovava ", "A photo and a letter tell you where ") + altro + T(" quella sera. L’oggetto aspetta nel posto della foto.", " was that evening. The item waits where the photo was taken."), SPENTO, std::max(1, (538 - y) / 14));
  const auto v = voci_paese();
  if (!v.empty()) elenco(t, v);
}

// ---- Le ombre --------------------------------------------------------------------------------------------------------

std::string Gioco::merce(int k) const {
  constexpr std::array<const char*, 4> IT{"benzina", "batterie", "acqua potabile", "ricambi radio"}, EN{"gasoline", "batteries", "drinking water", "radio parts"};
  return T(IT[u(k)], EN[u(k)]);
}

void Gioco::pagina_ombre(Tela& t) {
  const Stato& s = c_.stato();
  constexpr auto inchiostro = [](int i) { return static_cast<Colore>(INCHIOSTRO + std::clamp(i, 0, 15)); };
  constexpr int FOGLIO_W = 626;
  t.rettangolo(0, 31, LARGO, ALTO - 31, NOTTE);
  for (int y = 31; y < 380; ++y) for (int x0 = 0; x0 < FOGLIO_W; ++x0) {
    const auto h = (static_cast<std::uint32_t>(x0) * 374761393u + static_cast<std::uint32_t>(y) * 668265263u) * 1274126177u;
    const int bordo = std::min({x0, FOGLIO_W - 1 - x0, 379 - y});
    t.pixel(x0, y, inchiostro(15 - (h >> 28 == 0) - (static_cast<float>(bordo) < 14 * retino(x0, y))));
  }
  t.rettangolo(0, 380, LARGO, 1, AMBRA);
  const auto testo = [&](const Carattere& c, int px, int py, int w, const std::string& r, int tinta, int massimo) { auto v = c.righe(r, w); if (static_cast<int>(v.size()) > massimo) { v.resize(u(massimo)); v.back() += "…"; } for (const auto& q : v) { c.scrivi(t, px, py, q, inchiostro(tinta), false); py += c.h(); } return py; };
  constexpr int SX = 636, SW = 312, AX = SX + 10, AW = SW - 20;
  if (s.ombre.empty()) { testo(grande_, 24, 60, 580, T("Per ora i conti tornano", "So far the books balance"), 0, 2); testo(medio_, 24, 96, 580, T("Tre volte, in quindici giorni, sparirà un carico destinato alla ronda. Qualcuno farà un nome.", "Three times in fifteen days a shipment meant for the watch will go missing. Someone will name a name."), 3, 4); return; }
  ombra_ = std::clamp(ombra_, 0, static_cast<int>(s.ombre.size()) - 1);
  const Ombra& f = s.ombre[u(ombra_)];
  const std::string a = gente(f.testimone), b = gente(f.protetto), io = gente(f.accusato), segugio = gente(f.segugio);
  const int guida = f.mente ? f.protetto : f.accusato;
  const bool tutto = f.registro_da && f.copia_da, finita = s.fase == Fase::conclusa;
  // la prima pagina
  piccolo_.scrivi(t, 16, 36, "LIZARD BREATH STAR", inchiostro(2), false);
  const std::string data = T("giorno ", "day ") + n(f.giorno + 1);
  piccolo_.scrivi(t, FOGLIO_W - 16 - piccolo_.misura(data), 36, data, inchiostro(2), false);
  t.rettangolo(16, 52, FOGLIO_W - 32, 2, inchiostro(0));
  const std::string titolo = T("Ronda senza ", "Watch runs out of ") + merce(f.merce);
  grande_.scrivi(t, 16, 57, titolo, inchiostro(0), false); grande_.scrivi(t, 17, 57, titolo, inchiostro(0), false);
  testo(medio_, 16, 85, FOGLIO_W - 32, a + T(" sostiene che il carico sia uscito senza permesso, e fa un nome: ", " says the shipment left without clearance, and names a name: ") + punto(io), 1, 2);
  // le due facce
  constexpr int FW = 184, FH = 110, Y0 = 122;
  if (stampa_ombra_ != ombra_ || stampa_seme_ != s.seme) { facce_ = {scena_.fotografia(f.testimone, a_.luogo(profilo(f.testimone).luoghi[0]).fondo), scena_.fotografia(f.accusato, a_.luogo(profilo(f.accusato).luoghi[0]).fondo)}; stampa_ombra_ = ombra_; stampa_seme_ = s.seme; }
  for (const int k : {0, 1}) {
    const int px = 16 + k * (FW + 12), chi = k ? f.accusato : f.testimone;
    const auto& foto = facce_[u(k)];
    const auto [scuro, chiaro] = std::minmax_element(foto.begin(), foto.end());
    const float buio = *scuro, ampio = std::max(40.f, static_cast<float>(*chiaro) - buio);
    for (int y = 0; y < FH; ++y) for (int i = 0; i < FW; ++i) t.pixel(px + i, Y0 + y, inchiostro(std::clamp(static_cast<int>(std::pow((static_cast<float>(foto[u((y * 3 / 2 + 24) * 320 + i * 3 / 2 + 22)]) - buio) / ampio, .82f) * 14.f + retino(i, y) * 2.f - .6f), 0, 14)));
    t.cornice(px, Y0, FW, FH, inchiostro(1));
    piccolo_.scrivi(t, px, Y0 + FH + 2, k ? T("SOTTO ACCUSA", "ACCUSED") : T("TESTIMONE", "WITNESS"), inchiostro(5), false);
    medio_.scrivi(t, px, Y0 + FH + 16, gente(chi), inchiostro(0), false);
    zone_.push_back({px, Y0, FW, FH + 34, [this, chi] { apri_paese(Scheda::gente, chi); }, -1});
  }
  int y = testo(medio_, 412, Y0 - 2, 200, T("«Ho visto ", "“I saw ") + io + T(" al volante. Riconoscerei quel camion anche al buio.»", " behind the wheel. I’d know that truck in the dark.”"), 0, 4) + 4;
  if (f.domande) y = testo(piccolo_, 412, y, 200, T("«Il numero sulla portiera? LB–", "“The number on the door? LB–") + n(f.targa) + T(". Me lo sono scritto sul polso.»", ". I wrote it on my wrist.”"), 2, 4) + 4;
  if (f.domande > 1) testo(piccolo_, 412, y, 200, T("«Se salta fuori il nome di ", "“If you see the name ") + b + T(", vieni prima da me. Niente giornali, intesi?»", ", come to me first. Keep it out of the paper, okay?”"), 2, 5);
  // le due carte
  constexpr int CY = 276, CH = 98, CW = 292;
  const auto da = [&](int chi, int g) { return (chi == Ombra::DOC ? std::string("Doc") : gente(chi - 1)) + T(", giorno ", ", day ") + n(g + 1); };
  for (const int k : {0, 1}) {
    const int px = 16 + k * (CW + 10), chi = k ? f.copia_da : f.registro_da;
    t.rettangolo(px + 3, CY + 4, CW, CH, inchiostro(9));
    t.rettangolo(px, CY, CW, CH, chi ? inchiostro(k ? 13 : 15) : inchiostro(12)); t.cornice(px, CY, CW, CH, inchiostro(chi ? 3 : 8));
    piccolo_.scrivi(t, px + 8, CY + 4, k ? T("COPIA", "COPY") : chi ? T("REGISTRO", "GATE LOG") : T("REGISTRO DEL CANCELLO", "GATE LOG"), inchiostro(chi ? 0 : 6), false);
    if (!chi) { testo(medio_, px + 8, CY + 26, CW - 16, k ? T("In archivio allo Star.", "On file at the Star.") : T("Pagina mancante. Il cancello è a ", "Page missing. The gate is at ") + punto(luogo(f.luogo)), 5, 3); continue; }
    const std::string chi_l_ha = da(chi, k ? f.copia_il : f.registro_il);
    piccolo_.scrivi(t, px + CW - 8 - piccolo_.misura(chi_l_ha), CY + 4, chi_l_ha, inchiostro(5), false);
    for (int j = 0; j < 4; ++j) t.rettangolo(px + 8, CY + 38 + j * 18, CW - 16, 1, inchiostro(10));
    if (!k) { testo(medio_, px + 8, CY + 22, CW - 16, luogo(f.luogo), 1, 1); testo(medio_, px + 8, CY + 40, CW - 16, T("Camion ", "Truck ") + std::string("LB–") + n(f.targa) + ", " + merce(f.merce), 1, 1); testo(piccolo_, px + 8, CY + 60, CW - 16, T("La firma di chi guidava è illeggibile: serve la copia.", "The driver’s signature is unreadable: you need the copy."), 6, 2); }
    else {
      std::array<std::pair<int, int>, 2> righe{{{f.targa, guida}, {100 + (f.targa + 37) % 900, f.mente ? f.accusato : f.protetto}}};
      std::sort(righe.begin(), righe.end());
      for (const int j : {0, 1}) { const bool lei = f.registro_da && righe[u(j)].first == f.targa; testo(medio_, px + 8, CY + 22 + j * 18, CW - 16, "LB–" + n(righe[u(j)].first) + "  " + gente(righe[u(j)].second), lei ? 0 : 5, 1); if (lei) for (const int q : {0, 1}) t.cornice(px + 4 - q, CY + 21 + j * 18 - q, 60 + 2 * q, 17 + 2 * q, ROSSO); }
      if (!f.registro_da) testo(piccolo_, px + 8, CY + 62, CW - 16, T("Due camion fuori quella notte. Quale? Lo dice il registro.", "Two trucks out that night. Which one? The log knows."), 6, 2);
    }
  }
  if (tutto) {                                       // il timbro sul verdetto
    const std::string r = f.mente ? T("FALSA ACCUSA", "FALSE ACCUSATION") : T("ACCUSA CONFERMATA", "ACCUSATION CONFIRMED");
    const int w = medio_.misura(r) + 18;
    t.rettangolo(FOGLIO_W - 24 - w, CY + 70, w, 22, inchiostro(14)); for (const int k : {0, 2}) t.cornice(FOGLIO_W - 24 - w + k, CY + 70 + k, w - 2 * k, 22 - 2 * k, ROSSO);
    medio_.scrivi(t, FOGLIO_W - 15 - w, CY + 73, r, ROSSO, false);
  }

  // a destra: le tre inchieste e lo stato di questa
  for (int i = 0; i < 3; ++i) {
    const int px = SX + i * 106;
    const bool c_e = u(i) < s.ombre.size();
    t.rettangolo(px, 40, 100, 22, c_e && i == ombra_ ? TASTO_VIVO : TASTO); t.cornice(px, 40, 100, 22, c_e && i == ombra_ ? AMBRA : BORDO);
    t.rettangolo(px + 7, 48, 7, 7, !c_e ? BORDO : s.ombre[u(i)].chiusa ? VERDE : AMBRA);
    piccolo_.scrivi(t, px + 20, 44, c_e ? T("Giorno ", "Day ") + n(s.ombre[u(i)].giorno + 1) : std::string("…"), c_e ? CREMA : BORDO);
    if (c_e) zone_.push_back({px, 40, 100, 22, [this, i] { ombra_ = i; scelta_ = 0; messaggio_ = false; }, -1});
  }
  t.rettangolo(SX, 68, SW, 306, BUIO); t.cornice(SX, 68, SW, 306, BORDO);
  y = 74;
  medio_.scrivi(t, AX, y, f.chiusa ? T("Caso chiuso", "Case closed") : T("Il caso è aperto", "The case is open"), f.chiusa ? VERDE : AMBRA); y += 21;
  if (tutto) {
    y = medio_.paragrafo(t, AX, y, AW, f.mente ? a + T(" ha mentito per proteggere ", " lied to protect ") + punto(b) + " " + (f.legame == 0 ? T("Sono parenti.", "They are relatives.") : f.legame == 1 ? T("Lavorano insieme.", "They work together.") : T("I due si vedono di nascosto.", "The two meet in secret.")) : a + T(" ha detto la verità: al volante c’era ", " told the truth: at the wheel was ") + punto(io), f.mente ? ROSSO : CREMA, 4) + 4;
  }
  if (f.chiusa) {
    y = medio_.paragrafo(t, AX, y, AW, T("Giorno ", "Day ") + n(f.chiusa_il + 1) + ". " + (f.chiusa_da < 0 ? f.chiusa == PUBBLICA ? std::string(T("Hai fatto pubblicare il nome di chi guidava.", "You had the driver’s name published.")) : std::string(T("Hai trovato un accordo in privato.", "You reached a private settlement.")) : gente(f.chiusa_da) + (f.chiusa == PUBBLICA ? T(" ha fatto pubblicare il nome di chi guidava.", " had the driver’s name published.") : T(" ha trovato un accordo in privato.", " reached a private settlement."))), CREMA, 4) + 4;
    medio_.paragrafo(t, AX, y, AW, f.resa >= 0 ? T("Le scorte sono tornate: ronda +3 il giorno ", "The supplies came back: watch +3 on day ") + n(f.resa + 1) + "." : finita ? std::string() : T("Domattina le scorte tornano alla ronda: forza +3.", "Tomorrow morning the supplies go back to the watch: strength +3."), VERDE, 3);
  } else {
    y = piccolo_.paragrafo(t, AX, y, AW, T("Il carico spetta alla ronda delle 18. Finché il caso resta aperto non torna indietro.", "The shipment belongs to the 18:00 watch. While the case is open, it won’t come back."), SPENTO, 3) + 5;
    t.rettangolo(AX, y, AW, 1, BORDO); y += 5;
    medio_.scrivi(t, AX, y, T("Indaga anche ", "Also on the case: ") + segugio, ACQUA); y += 19;
    y = piccolo_.paragrafo(t, AX, y, AW, T("Oggi: ", "Today: ") + punto(intento(f.segugio)), CREMA, 2) + 2;
    y = piccolo_.paragrafo(t, AX, y, AW, T("Con il registro e la copia in mano potrà chiudere il caso a modo suo dalla sera del giorno ", "With log and copy in hand, they may close the case their own way from the evening of day ") + n(std::min(15, std::max(s.giorno, c_.scadenza_ombra(f)) + 1)) + ". " + (f.domande ? T("Hai guadagnato un giorno.", "You bought an extra day.") : T("La prima domanda a chi accusa vale un giorno in più.", "The first question to the accuser buys one more day.")), SPENTO, 5) + 5;
    if (f.rifugio && s.giorno == f.giorno + 1) y = piccolo_.paragrafo(t, AX, y, AW, io + T(" oggi evita i soliti posti. Il rifugio: ", " is avoiding the usual places today. The hideout: ") + punto(luogo(f.rifugio)), AMBRA, 3) + 4;
    if (f.tregua) piccolo_.paragrafo(t, AX, y, AW, T("Fra i due c’è una tregua.", "There is a truce between them."), VERDE, 1);
  }

  y = 386;
  std::string esito;
  if (messaggio_) for (std::size_t i = visti_; i < s.eventi.size(); ++i) if (const auto q = riga(s.eventi[i]); !q.empty()) esito += (esito.empty() ? "" : " ") + q;
  if (!esito.empty()) y = medio_.paragrafo(t, 16, y, 508, esito, ACQUA, 3) + 4;
  if (!finita && !f.chiusa && c_.in_valle() && !c_.mezzora()) y = piccolo_.paragrafo(t, 16, y, 508, c_.filo_aperto() ? T("Prima rispondi alla chiamata del copione ({M}).", "Answer the story call first ({M}).") : T("Serve almeno mezz’ora libera in questo turno.", "You need at least half an hour of this shift."), AMBRA, 2) + 4;
  if (!finita && !f.chiusa && (s.luogo == f.luogo || s.luogo == STAR) && !c_.accessibile(s.luogo)) y = piccolo_.paragrafo(t, 16, y, 508, T("Qui oggi non si entra, fra colonia e danni.", "No way in here today, between the colony and the damage."), ROSSO, 1) + 4;
  piccolo_.paragrafo(t, 16, y, 508, f.chiusa ? T("L’articolo resta in archivio.", "The story stays on file.") : tutto ? T("Hai le due carte. Puoi pubblicare il nome allo Star, e perdere chi guidava; oppure incontrare chi è sotto accusa e ricucire lo strappo.", "You have both papers. You can publish the name at the Star and lose the driver, or meet the accused and mend the rift.")
      : T("Servono due carte che non dipendono l’una dall’altra: il registro del cancello dice quale camion è uscito, la copia carbone dice chi lo guidava. Insieme dicono se chi accusa sta proteggendo qualcuno.", "You need two papers that don’t depend on each other: the gate log says which truck left, the carbon copy says who drove it. Together they show whether the accuser is protecting someone."), SPENTO, std::max(1, (538 - y) / 14));
  if (const auto v = voci_paese(); !v.empty()) elenco(t, v);
}
