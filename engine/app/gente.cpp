// Il paese visto da Gioco: i trentotto abitanti con volto, umore e ricordi, i legami fra i cinque contatti, i nastri contesi e il giornale del mattino.
#include <algorithm>
#include <cmath>
#include <set>
#include <tuple>

#include "app/gioco.hpp"

using namespace nucleo;
using namespace grafica;

namespace {
constexpr std::array<const char*, 5> NOMI{"Dusty", "Louie", "Ken", "Biff", "Wells"};
std::size_t u(int i) { return static_cast<std::size_t>(i); }
std::string n(long v) { return std::to_string(v); }
std::string segno(int v) { return (v > 0 ? "+" : v < 0 ? "−" : "") + n(std::abs(v)); }
std::string orologio(int m) { return (m < 600 ? "0" : "") + n(m / 60) + ":" + (m % 60 < 10 ? "0" : "") + n(m % 60); }
bool noto(const std::vector<int>& v, int k) { return std::find(v.begin(), v.end(), k) != v.end(); }
std::string punto(std::string s) { return s + (s.empty() || s.back() == '.' ? "" : "."); }
std::string maiuscole(std::string s) { for (char& c : s) if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 32); return s; }
}  // namespace

std::vector<int> Gioco::presenti(int dove) const {
  std::vector<int> v;
  if (c_.episodi() & PAESE) for (int i = 0; i < ABITANTI; ++i) if (dove && c_.dove_abitante(i) == dove) v.push_back(i);
  return v;
}

// ---- Racconto --------------------------------------------------------------------------------------------------------

std::string Gioco::ricordo(int chi, const Memoria& m) const {
  const std::string altro = m.chi < 0 ? "" : gente(m.chi);
  switch (m.cosa) {
    case Cosa::soccorso: return T("Ha risposto alla chiamata rimasta scoperta.", "Answered an unattended emergency.");
    case Cosa::fuga: return T("Ha lasciato tutto per sfuggire alla colonia.", "Fled the colony and left work behind.");
    case Cosa::servizio: return T("Ha messo da parte i propri piani per il servizio.", "Set personal plans aside for duty.");
    case Cosa::riposo: return T("Ha staccato il telefono per riposare.", "Unplugged the phone to get some rest.");
    case Cosa::lavoro: return T("Ha trovato tempo per il progetto personale.", "Made time for a personal project.");
    case Cosa::aiuta: return T("Ha dato una mano a ", "Lent a hand to ") + altro + ".";
    case Cosa::aiutato: return T("Ha ricevuto aiuto da ", "Got help from ") + altro + ".";
    case Cosa::evita: return T("Ha cambiato strada per evitare ", "Crossed the street to avoid ") + altro + ".";
    case Cosa::scontro: return T("Ha cercato lo scontro con ", "Picked a fight with ") + altro + ".";
    case Cosa::litigio: return T("Ha discusso con ", "Argued with ") + altro + ".";
    case Cosa::finito: return gente(chi, 3);
    case Cosa::ascolto: return T("Avete parlato a quattr’occhi.", "You talked in private.");
    case Cosa::segreto: return T("Ti ha confidato un segreto.", "Shared a secret with you.");
    case Cosa::tradito: return T("Hai tradito la sua fiducia parlando con ", "You broke confidence by telling ") + altro + ".";
    case Cosa::pettegolezzo: return T("Hai riferito il segreto di ", "You passed on a secret about ") + altro + ".";
    case Cosa::mano: return T("Avete lavorato fianco a fianco.", "You worked side by side.");
    case Cosa::parola: return T("Hai mantenuto la parola.", "You kept your word.");
    case Cosa::spedito: return T("Biglietto consegnato a ", "Note delivered to ") + altro + ".";
    case Cosa::lettera: return T("Ha letto il biglietto di ", "Read the note from ") + altro + ".";
    case Cosa::patto: return T("Patto con ", "Made a pact with ") + altro + ".";
    case Cosa::rottura: return T("Rottura con ", "Fell out with ") + altro + ".";
    case Cosa::mancato: return T("Appuntamento mancato con ", "Missed a meeting with ") + altro + ".";
    case Cosa::staffetta: return T("Ha ricevuto una pista da ", "Received a lead from ") + altro + ".";
    case Cosa::recupero: return T("Ha salvato gli appunti con ", "Saved lab notes with ") + altro + ".";
    case Cosa::fuliggine: return T("Una notte a spalare cenere con ", "Spent the night clearing ashes with ") + altro + ".";
    case Cosa::salvo: return T("Hai spento le fiamme. Il lavoro continua.", "You put out the flames. Work continues.");
    case Cosa::perso: return T("Danni da incendio. Domani si ripulisce.", "Fire damage. Cleanup tomorrow.");
    case Cosa::domato: return T("Incendio domato da ", "Fire put out by ") + altro + ".";
    case Cosa::pompiere: return T("Ha salvato il posto di lavoro di ", "Saved the workplace of ") + altro + ".";
    case Cosa::pensiero: return T("In pensiero per ", "Worried about ") + altro + ".";
    case Cosa::invidia: return T("Vorrebbe le attenzioni che il Doc riserva a ", "Envious of the time Doc spends with ") + altro + ".";
    case Cosa::ripensa: return T("Ha smesso di credere a ", "Stopped believing ") + altro + ".";
    case Cosa::trasmesso: return T("Ha trasmesso la versione verificata su ", "Broadcast the confirmed account about ") + altro + ".";
    case Cosa::ricambia: return T("Ti ha restituito un favore con un ricambio.", "Repaid a favor with a spare part.");
    case Cosa::fonte: return m.chi < 0 ? std::string(T("Ha confermato il fatto di persona.", "Confirmed the event firsthand.")) : T("Ha citato come fonte ", "Named a source: ") + altro + ".";
    case Cosa::invito: return T("Vi siete dati appuntamento alle 21.", "You arranged to meet at 21:00.");
    case Cosa::disdetta: return T("La visita è saltata: è stata una brutta giornata.", "The visit was called off: it had been a bad day.");
    case Cosa::serata: return T("Una serata a casa, voi due.", "An evening at home, the two of you.");
    case Cosa::congedo: return T("Sei andato via quasi subito.", "You left almost at once.");
    case Cosa::pagina: return T("Ti ha letto una pagina del diario.", "Read you a page of the diary.");
    case Cosa::fotografia: return T("Ti ha mostrato una fotografia.", "Showed you a photograph.");
    case Cosa::missiva: return T("Ha aperto con te una lettera di ", "Opened a letter with you, from ") + punto(altro);
    case Cosa::ospite: return T("Ha passato la serata da ", "Spent the evening with ") + punto(altro);
    case Cosa::telefonata: return T("Ha telefonato per sapere come stava ", "Called to check on ") + punto(altro);
    case Cosa::conforto: return T("È arrivata una telefonata da ", "Received a call from ") + punto(altro);
    case Cosa::appuntamento: return T("Ha incontrato di nascosto ", "Met in secret with ") + punto(altro);
    case Cosa::gelo: return T("Ha evitato lo sguardo di ", "Avoided the gaze of ") + punto(altro);
    case Cosa::ristampa: return T("Hai ritirato una ristampa della sua fotografia.", "You collected a reprint of the photograph.");
    case Cosa::copia: return T("Hai avuto una copia della lettera da ", "You got a copy of the letter from ") + punto(altro);
    case Cosa::intercettata: return T("Hai intercettato la sua posta allo Star.", "You intercepted the mail at the Star.");
    case Cosa::reperto: return T("Hai recuperato l’oggetto.", "You recovered the item.");
    case Cosa::verifica: return T("Hai verificato gli orari.", "You checked the timeline.");
    case Cosa::errore: return T("I conti non tornano: rifalli.", "The numbers don’t add up: try again.");
    case Cosa::laboratorio: return T("L’oggetto è al laboratorio, la ronda è avvisata.", "The item is at the lab, the watch is alerted.");
    case Cosa::restituito: return T("Hai restituito l’oggetto in privato.", "You returned the item in private.");
    case Cosa::ricatto: return T("Hai ricattato ", "You blackmailed ") + punto(altro);
    case Cosa::accusa: return T("Ha accusato ", "Accused ") + punto(altro);
    case Cosa::latitante: return T("Si tiene alla larga da ", "Lying low to avoid ") + punto(altro);
    case Cosa::cancello: return T("Trovato il registro del cancello.", "The gate log was found.");
    case Cosa::carbone: return T("Recuperata la copia carbone.", "The carbon copy was recovered.");
    case Cosa::domande: return T("Ti ha parlato di ", "Talked to you about ") + punto(altro);
    case Cosa::stampa: return T("Sul giornale il nome di ", "In the paper, the name of ") + punto(altro);
    case Cosa::accordo: return T("Un accordo privato sul carico portato via da ", "A private deal over the shipment taken by ") + punto(altro);
    case Cosa::disperso: return T("Nessuna notizia dal turno di notte.", "No word from the night shift.");
    case Cosa::ripreso: return T("Ha ripreso il progetto in memoria di chi manca.", "Returned to the project in memory of the lost.");
    case Cosa::lutto: return T("Il medico ha confermato il decesso.", "The doctor confirmed the death.");
    case Cosa::rancore: return T("Incolpa ", "Blames ") + punto(altro);
    case Cosa::vivo: return T("Il turno di notte è in salvo.", "The night worker is safe.");
    case Cosa::ricordo: return T("Hai trovato un ricordo.", "You found a keepsake.");
    case Cosa::rimorso: return T("Hai ascoltato fino in fondo.", "You stayed and listened.");
    case Cosa::promessa: return T("La promessa è stata mantenuta.", "The promise was kept.");
    case Cosa::confidenza: return T("Lo Star ha pubblicato il segreto.", "The Star printed the secret.");
    case Cosa::rinvio: return T("Partenza rinviata per il maltempo.", "Departure delayed by rough weather.");
    case Cosa::rinuncia: return T("Ha annullato il viaggio per riposare.", "Canceled the trip to rest.");
    case Cosa::seduto: return T("Sei tornato ad ascoltare.", "You came back to listen.");
    case Cosa::avvertito: return T("Ha annullato l’appuntamento con ", "Called off the meeting with ") + punto(altro);
    case Cosa::convegno: return T("Incontro dopo il coprifuoco con ", "After-hours meeting with ") + punto(altro);
    case Cosa::taciuto: return T("Hai taciuto dell’incontro con ", "You kept quiet about the meeting with ") + punto(altro);
    case Cosa::rivelato: return T("Hai rivelato l’incontro con ", "You exposed the meeting with ") + punto(altro);
    case Cosa::sorpreso: return T("Ti ha visto alla finestra.", "Caught you at the window.");
    case Cosa::chiarito: return T("Avete chiarito la storia di ", "You cleared up the story about ") + altro + ".";
  }
  return {};
}

std::string Gioco::racconta(const Nota& q) const {
  const std::string a = NOMI[u(q.chi)], b = NOMI[u(q.con)], dove = q.luogo ? luogo(q.luogo) + ": " : "";
  switch (q.cosa) {
    case Patto::persa: return dove + a + T(" e ", " and ") + b + T(" non si sono coordinati, e nessuno ha risposto. Intesa −1.", " failed to coordinate, and nobody answered. Rapport −1.");
    case Patto::coperta: return dove + a + T(" copre il secondo intervento per ", " takes the extra call for ") + b + T(". Intesa +1.", ". Rapport +1.");
    case Patto::pagata: return dove + a + T(" restituisce il favore a ", " repays the favor to ") + b + T(". Intesa +1.", ". Rapport +1.");
    case Patto::parlato: return T("Hai messo in contatto ", "You put ") + a + T(" e ", " and ") + b + T(". Intesa +1.", " on the line. Rapport +1.");
    case Patto::cambio: return a + T(" prende il turno di riserva per ", " takes the backup shift for ") + b + ".";
    case Patto::tuo: return dove + T("il tuo intervento dà respiro a ", "your rescue gives ") + a + T(" e ", " and ") + b + T(". Intesa +1.", " a break. Rapport +1.");
    case Patto::debito: return dove + a + T(" ricorda la ritirata, e che ", " remembers the retreat, and that ") + b + T(" ci è tornato lo stesso. Ora deve un favore.", " went back anyway. A favor is owed.");
  }
  return {};
}

std::string Gioco::riga_paese(const Evento& e) const {
  const Stato& s = c_.stato();
  const auto& d = e.dati;
  switch (e.fatto) {
    case Fatto::legame: return racconta(s.note[u(d[0])]);
    case Fatto::nastro: {
      const Nastro& f = s.nastri[u(d[0])];
      const std::string k = "nastro." + n(f.tipo);
      if (d[1] == CERCA_PROVA || d[1] == INDAGINE_LORO || d[1] == CHIEDI_JACKIE) return x(k + ".t") + " · " + (d[1] == CHIEDI_JACKIE ? T("Jackie conferma: ", "Jackie confirms: ") : "") + x(k + ".prova." + n(f.vero));
      return x(k + ".t") + " · " + (f.giusta ? x(k + ".bene." + n(f.vero)) : x(k + ".male"));
    }
    case Fatto::scia: {
      const Nastro& f = s.nastri[u(d[0])];
      const std::string cosa = x("eco." + n(f.tipo) + ".cosa") + " · ";
      switch (d[1]) {
        case 0: return cosa + T("Dispersa. Si può ancora cercare a ", "Missing. It can still be found at ") + luogo(f.eco.luogo) + ".";
        case 1: return cosa + T("In salvo.", "Secured.");
        case 3: return cosa + T("Recuperata sul posto.", "Recovered on site.");
        case 4: return cosa + T("Destinata al radar.", "Set aside for the radar.");
        default: return cosa + (f.eco.uso == Eco::prova ? T("Pista verificata: ", "Lead verified: ") + x("nastro." + n(s.nastri[u(d[0] + 1)].tipo) + ".t") + "."
                                : f.eco.uso == Eco::galleria ? T("Il radar ora copre ", "The radar now covers ") + luogo(c_.bocche()[u(f.eco.bocca)]) + "."
                                                            : T("Gallerie già tutte coperte: fiducia +", "Every tunnel already covered: trust +") + n(f.eco.guadagno) + ".");
      }
    }
    case Fatto::rogo: return d[0] == AVVISA ? T("I volontari sanno dove andare: +2 di coraggio per chi è sul posto.", "The volunteers know where to go: +2 nerve for whoever is on site.") : T("Rete isolata: niente scosse, e +2 di coraggio per chi è sul posto.", "Power disconnected: no shocks, and +2 nerve for whoever is on site.");
    case Fatto::voce: if (d[0] < 0) return gente(d[1]) + " · " + ricordo(d[1], s.gente[u(d[1])].diario[u(d[2])]); return T("Riscontro: ", "Verified: ") + diceria(s.notizie[u(d[0])], Versione::vera);
    case Fatto::vicino: return luogo(d[1]) + ": " + gente(d[0]) + T(" era già lì, e risponde alla chiamata.", " was already there, and answers the call.");
    default: {
      const Memoria& m = s.gente[u(d[0])].diario[u(d[1])];
      return gente(d[0]) + " · " + ricordo(d[0], m) + (m.cosa == Cosa::parola && s.gente[u(d[0])].dono ? T(" In cambio, un ricambio.", " A spare part in return.") : "");
    }
  }
}

std::string Gioco::intento(int i) const {
  const Abitante& r = c_.stato().gente[u(i)];
  const Contea& k = c_.stato().contea;
  if (i < 5 && (i == k.oggi.squadra || i == k.oggi.riserva)) return i == k.oggi.squadra ? T("Squadra KBUG di turno", "KBUG crew on duty") : T("Riserva KBUG", "KBUG backup");
  if (i == 11 && c_.stato().giorno == 8 && k.elmer) return T("Al sicuro", "Safe");
  switch (r.intento) {
    case Intento::riposo: return T("Riprendere fiato", "Catch a breath");
    case Intento::riparo: return T("Trovare riparo", "Find shelter");
    case Intento::scontro: return T("Chiedere spiegazioni a ", "Confront ") + gente(r.rivale);
    case Intento::visita: return T("Cercare ", "Look for ") + gente(r.amico);
    case Intento::evita: return T("Evitare ", "Avoid ") + gente(r.rivale);
    case Intento::ronda: return T("Ronda delle 18", "18:00 watch");
    case Intento::cerca: return T("Cercare il registro dei camion", "Look for the truck log");
    case Intento::nascosto: return T("Stare alla larga da tutti", "Lie low");
    case Intento::soccorre: return T("Seguire le tracce del turno di notte", "Search for the night worker");
    case Intento::bloccato: return T("In attesa di soccorso", "Waiting for rescue");
    default: return gente(i, 0);
  }
}

std::string Gioco::stato_riserva(int i) const {
  const int costo = c_.costo_riserva(i), ha = c_.stato().fiducia[u(i)];
  return costo ? T("fiducia ", "trust ") + n(ha) + "/" + n(costo) + (ha >= costo ? T(", ne spende 1", ", spends 1") : T(", non basta", ", not enough")) : std::string(T("restituisce un favore", "repays a favor"));
}

std::string Gioco::legame_nastri(int i) const {
  const auto& v = c_.stato().nastri;
  if (u(i) + 1 >= v.size() || v[u(i)].eco.uso != Eco::prova) return {};
  if (v[u(i)].tipo == 0) return T("Il numero sulla bolla porta al nastro originale di Jackie, nel deposito KBUG.", "The slip number leads to Jackie’s original tape in the KBUG storeroom.");
  if (v[u(i)].tipo == 2) return T("La pianta rivela un condotto fino alla cabina KBUG. Dentro c’è la copia integrale del nastro.", "The survey shows a conduit to the KBUG booth. Inside is an uncut copy of the tape.");
  return v[u(i) + 1].tipo == 0 ? T("Sul lato B Jackie detta il numero del manifesto di carico: ecco la strada dei detonatori.", "On side B Jackie reads out the manifest number: there is the detonators’ route.")
                               : T("Sul lato B è inciso il rapporto del turno di notte, con la voce di chi ha visto il guasto.", "Side B holds the night shift report, in the voice of whoever saw the fault.");
}

// ---- Le mosse --------------------------------------------------------------------------------------------------------

bool Gioco::muovi_paese(int id) {
  const std::size_t prima = c_.stato().eventi.size();
  if (!c_.scegli(id)) return false;
  visti_ = prima; scelta_ = 0; messaggio_ = true;
  suoni_.push_back(id >= LASCITO ? ((id - LASCITO) % 10 == MANDA_SQUADRA || (id - LASCITO) % 10 == STAMPA ? "suono/elbell" : (id - LASCITO) % 10 == CONFORTA || (id - LASCITO) % 10 == MANTIENI ? "suono/voice1" : "suono/met") : id >= INCHIESTA ? ((id - INCHIESTA) % 10 >= PUBBLICA ? "suono/elbell" : (id - INCHIESTA) % 10 == DOMANDA ? "suono/voice1" : "suono/click") : id >= FASCICOLO ? ((id - FASCICOLO) % 10 == PRENDI ? "suono/met" : (id - FASCICOLO) % 10 == CHIEDI_LETTERA || (id - FASCICOLO) % 10 == RICATTA ? "suono/voice1" : "suono/click") : id >= INVITA && id < SALUTA ? "suono/elbell" : id < CERCA_PROVA || id == RIUNISCILI ? "suono/elbell" : id >= VOCE ? ((id - VOCE) % 100 == IN_ONDA ? "suono/elbell" : "suono/voice1") : id >= RISCUOTI ? "suono/met" : id >= ROGO_SPENTO ? "suono/click" : id == CERCA_PROVA || (id >= DAGLI_UNA_MANO && id < SEGRETO) ? "suono/met" : id == DA_RAGIONE || id == DA_RAGIONE + 1 ? "suono/voice1" : "suono/click");
  return true;
}

void Gioco::apri_paese(Scheda s, int chi) {
  if (!(c_.episodi() & PAESE) || (!c_.in_valle() && c_.stato().fase != Fase::conclusa)) return;
  if (vista_ != Vista::paese) da_paese_ = vista_ == Vista::mappa ? Vista::mappa : Vista::scena;
  if (chi >= 0) persona_ = chi;
  else if (s == Scheda::gente && vista_ != Vista::paese) { const auto v = presenti(c_.stato().luogo); if (!v.empty() && !noto(v, persona_)) persona_ = v.front(); }
  if (s == Scheda::nastri) nastro_ = static_cast<int>(c_.stato().nastri.size()) - 1;
  if (s == Scheda::giornale) numero_ = ultimo_numero();
  if (s == Scheda::prove) { const auto v = archivio_prove(); fascicolo_ = noto(v, persona_) || v.empty() ? persona_ : v.front(); }
  if (s == Scheda::ombre) ombra_ = std::max(0, static_cast<int>(c_.stato().ombre.size()) - 1);
  scheda_ = s; vista_ = Vista::paese; scelta_ = 0; messaggio_ = false;
  if (s == Scheda::voci && !c_.stato().notizie.empty()) { apri_notizia(static_cast<int>(c_.stato().notizie.size()) - 1); return; }
  suoni_.push_back("suono/click");
}

Gioco::Voce Gioco::voce_paese(int id) {
  const Stato& s = c_.stato();
  const auto fai = [&](std::string nome, const char* quanto, std::string nota, Colore c = CREMA) { return Voce{std::move(nome) + (*quanto ? "\t" : "") + quanto, std::move(nota), [this, id] { muovi_paese(id); }, c}; };
  if (id >= LASCITO) return voce_lascito(id);
  if (id >= FASCICOLO) return voce_carte(id);
  if (id >= INVITA && id < INVITA + ABITANTI) return fai(T("Chiedi se puoi passare alle 21", "Ask to drop by at 21:00"), "30 min", s.gente[u(id - INVITA)].casa.giorno >= 0 ? T("Si torna: quello che non hai letto è ancora lì, o si parla e basta. Visite: ", "Another evening: whatever you haven’t read is still there, or you just talk. Visits: ") + n(s.gente[u(id - INVITA)].casa.visite) + T(", l’ultima il giorno ", ", last on day ") + n(s.gente[u(id - INVITA)].casa.ultima + 1) + "." : std::string(c_.episodi() & CLIMA ? T("Una sera a casa: un diario, una fotografia, una lettera. Una visita sola per sera.", "An evening at home: a diary, a photograph, a letter. One visit per evening.") : T("Una sera a casa: un diario, una fotografia, una lettera. Una visita sola per persona, e una sola per sera.", "An evening at home: a diary, a photograph, a letter. One visit per person, and one per evening.")), VIOLA);
  if (id < PARLATENE) return fai(std::string(T("Riserva: ", "Backup: ")) + NOMI[u(id - CAMBIA_RISERVA)], "30 min", std::string(T("Cambia la riserva di oggi, una volta sola: ", "Change today’s backup, once only: ")) + stato_riserva(id - CAMBIA_RISERVA) + ".");
  if (id == PARLATENE) return fai(std::string(T("Fai parlare ", "Bring together ")) + NOMI[u(s.contea.oggi.squadra)] + T(" e ", " and ") + NOMI[u(s.contea.oggi.riserva)], "1 h", T("Intesa +1. Ogni coppia una volta per atto.", "Rapport +1. Each pair once per act."), VERDE);
  if (id == CERCA_PROVA) return fai(T("Cerca la prova", "Look for evidence"), "1 h", x("nastro." + n(s.nastri.back().tipo) + ".t") + T(": qui si può scoprire chi ha ragione.", ": this is where you can find out who is right."), ACQUA);
  if (id == CHIEDI_JACKIE) return fai(T("Chiedi a Jackie", "Ask Jackie"), "30 min", T("Conosce i turni di suo padre meglio di lui: sa chi c’era, e dove.", "She knows her father’s rounds better than he does: who was there, and where."), VERDE);
  if (id == DA_RAGIONE || id == DA_RAGIONE + 1) {
    const Nastro& f = s.nastri.back();
    const int chi = id == DA_RAGIONE ? f.a : f.b, altro = id == DA_RAGIONE ? f.b : f.a;
    return fai(std::string(T("In onda: ha ragione ", "On air: back ")) + NOMI[u(chi)], "30 min", std::string(T("Fiducia +1 con ", "Trust +1 with ")) + NOMI[u(chi)] + T(", intesa −1 fra i due. Se sbagli, ", ", rapport −1 between them. If you are wrong, ") + NOMI[u(altro)] + T(" aveva visto giusto e si perde tutto.", " had it right and everything is lost."), AMBRA);
  }
  if (id == RIUNISCILI) return fai(T("Riuniscili in privato", "Meet in private"), "1 h", T("Con la prova in mano: intesa +1, e la pista è quella giusta.", "With the evidence in hand: rapport +1, and the lead is the right one."), VERDE);
  if (id >= AL_RADAR && id < AL_RADAR + 3) {
    const int j = c_.bocca_vicina(s.nastri[u(id - AL_RADAR)].eco.luogo);
    return fai(j < 0 ? std::string(T("Destina al testimone", "Give it to the witness")) : T("Al radar: ", "To the radar: ") + luogo(c_.bocche()[u(j)]), T("subito", "now"), j < 0 ? T("Il nido è già tutto coperto: fiducia +1 con chi hai creduto.", "The nest is fully covered: trust +1 with whoever you believed.") : T("Definitivo: copre la galleria più vicina, ma non aiuterà il prossimo nastro.", "Final: covers the nearest tunnel, but won’t help with the next tape."), ACQUA);
  }
  if (id >= RECUPERA && id < RECUPERA + 3) return fai(T("Recupera: ", "Recover: ") + x("eco." + n(s.nastri[u(id - RECUPERA)].tipo) + ".cosa"), "1 h 30", T("Nessuno è arrivato in tempo, ma il materiale è ancora qui da qualche parte.", "Nobody got here in time, but it is still around here somewhere."), ACQUA);
  if (id == ROGO_SPENTO) {
    const Rogo* a = c_.rogo();
    return {T("Entra nella stanza\t1 h", "Go inside\t1 h"), T("Si combatte come a casa tua, con ", "You fight it as you did at home, with ") + n(a ? a->livello : 0) + T(" focolai. Se ti ritiri, la stanza è perduta.", " fires. If you retreat, the room is lost."), [this] { entra_sala(); }, ROSSO};
  }
  if (id == AVVISA) return fai(T("Avvisa i volontari", "Alert the volunteers"), "30 min", T("Da dove sei: chi è sul posto alle 21 avrà +2 di coraggio.", "From wherever you are: whoever is on site at 21:00 gets +2 nerve."), AMBRA);
  if (id == ISOLA) return fai(T("Isola la rete", "Disconnect the power"), "30 min", T("Niente scosse quando entri, e +2 di coraggio per chi è sul posto.", "No shocks when you go in, and +2 nerve for whoever is on site."), AMBRA);
  if (id >= VOCE) {
    const int op = (id - VOCE) % 100;
    if (op == VERIFICA) return fai(T("Verifica sul posto", "Check the scene"), "30 min", T("Da qui si capisce com’è andata davvero.", "From here you can tell what really happened."), ACQUA);
    if (op == IN_ONDA) return fai(T("Informa tutto il paese", "Tell the whole town"), "30 min", T("In onda da KBUG: tutti sapranno la versione vera, e chi ne aveva un’altra ci ripenserà.", "On air from KBUG: everyone learns the true account, and whoever had another will think again."), VERDE);
    if (op < CHIARISCI) return fai(T("Chiedi la fonte", "Ask for the source"), "30 min", T("Saprai da chi l’ha saputo. Se c’era di persona, vale come riscontro.", "You will learn who told them. If they were there, it counts as verification."), ACQUA);
    return fai(T("Chiarisci in privato", "Clear it up in private"), "30 min", T("Hai il riscontro: un passo verso la confidenza, e niente più gelosia. Crederà meno a chi l’aveva raccontata male.", "You have the facts: one step closer, and no more jealousy. They will trust the bad source less."), VERDE);
  }
  if (id >= RISCUOTI) return fai(T("Chiedi un ricambio", "Call in a favor"), "30 min", T("Ti deve un favore: un ricambio, al prezzo di un po’ della sua energia.", "They owe you a favor: a spare part, at the cost of some of their energy."), VERDE);
  const int i = id % 50, tipo = id - i;
  const Abitante& r = s.gente[u(i)];
  switch (tipo) {
    case ASCOLTA: return fai(T("Ascolta", "Listen"), "30 min", r.scritto < 0 ? T("Umore +1, un passo verso la confidenza. Avrà un biglietto da affidarti: tre giorni per consegnarlo.", "Mood +1, one step closer. There is a note to entrust to you: three days to deliver it.") : T("Umore +1, un passo verso la confidenza.", "Mood +1, one step closer."), VERDE);
    case DAGLI_UNA_MANO: return fai(T("Dai una mano", "Lend a hand"), "1 h", T("Il progetto avanza di due, e fate un passo verso la confidenza.", "The project moves two steps ahead, and you grow one step closer."), VERDE);
    case SEGRETO: return fai(T("Chiedi che cosa nasconde", "Ask what’s being hidden"), "30 min", (i < 5 ? T("Fiducia +1. ", "Trust +1. ") : std::string()) + T("Poi scegli: tacere fino alle 21 di domani e avere un ricambio, o riferirlo a ", "Then you choose: keep quiet until 21:00 tomorrow for a spare part, or tell ") + gente(profilo(i).rivale) + ".", VIOLA);
    case TRADISCI: return fai(T("Rivela il segreto di ", "Reveal the secret of ") + gente(i), "30 min", T("Due passi avanti con ", "Two steps closer to ") + gente(r.conflitto) + T(". Con ", ". With ") + gente(i) + T(" avrai chiuso per sempre.", " you will be finished for good."), ROSSO);
    default: return fai(T("Consegna il biglietto di ", "Deliver the note from ") + gente(i), "30 min", T("Li riavvicina, e fa bene all’umore di tutti e due.", "Brings them closer and lifts both their moods."), VERDE);
  }
}

std::vector<Gioco::Voce> Gioco::voci_paese() {
  std::vector<Voce> v;
  const Stato& s = c_.stato();
  const auto q = c_.gesti();
  const auto mostra = [&](int l, const std::string& nota) { if (c_.in_valle()) v.push_back({T("Mostra sulla carta", "Show on the map"), nota, [this, l] { guarda(l); }, CREMA}); };
  switch (scheda_) {
    case Scheda::gente: {
      for (int k = 0; k < static_cast<int>(s.lasciti.size()); ++k) if (const Lascito& f = s.lasciti[u(k)]; f.erede == persona_ && f.stato != Lascito::lavora && !pista_sua_) { for (const int id : c_.mosse_lascito(k)) if ((id - LASCITO) % 10 == CONFORTA || (id - LASCITO) % 10 == MANTIENI) v.push_back(voce_lascito(id)); v.push_back({T("Il turno di notte", "The night shift"), x("turno." + n(k) + ".nome") + ".", [this, k] { apri_paese(Scheda::lasciti); lascito_ = k; }, f.stato == Lascito::disperso ? AMBRA : CREMA}); break; }
      for (const int id : q) if (id == RISCUOTI + persona_ || id == INVITA + persona_) v.push_back(voce_paese(id));
      if (s.gente[u(persona_)].fascicolo.aperto && !pista_sua_) v.push_back({T("Il suo fascicolo", "Their file"), T("La fotografia, la lettera, l’alibi e l’oggetto.", "The photograph, the letter, the alibi and the item."), [this] { apri_paese(Scheda::prove, persona_); }, CREMA});
      for (int j = static_cast<int>(s.ombre.size()) - 1; j >= 0; --j) if (const Ombra& f = s.ombre[u(j)]; !f.chiusa && (f.testimone == persona_ || f.accusato == persona_ || f.segugio == persona_)) { v.push_back({T("L’inchiesta sulle scorte", "The supplies case"), f.testimone == persona_ ? T("Ha fatto un nome.", "Named a name.") : f.accusato == persona_ ? T("È sotto accusa.", "Stands accused.") : T("Sta indagando per conto suo.", "Is on the case."), [this, j] { apri_paese(Scheda::ombre); ombra_ = j; }, CREMA}); break; }
      for (const int id : q) if (id >= ASCOLTA && id < ROGO_SPENTO) {
        const int i = id % 50, tipo = id - i, davanti = tipo == TRADISCI ? s.gente[u(i)].conflitto : tipo == CONSEGNA ? profilo(i).rivale : i;
        if (i == persona_ || davanti == persona_) v.push_back(voce_paese(id));
      }
      const int l = c_.dove_abitante(persona_);
      if (const auto& w = s.gente[u(persona_)].voci; !w.empty() && !pista_sua_) v.push_back({T("Che cosa ha sentito dire\t", "What they have heard\t") + n(static_cast<long>(w.size())), T("La sua versione dei fatti, e da chi l’ha saputa.", "Their version of events, and who told them."), [this, k = w.back().notizia] { apri_notizia(k, persona_); }, CREMA});
      if (pista_sua_ && (c_.episodi() & PISTE) && s.gente[u(persona_)].trama.esito == Trama::aperta && !c_.indizio_trovato(persona_)) if (const int k = s.gente[u(persona_)].trama.indizio; c_.in_valle()) v.push_back({T("L’indizio sulla carta", "The lead on the map"), luogo(k) + T(": basta passarci.", ": just pass through."), [this, k] { guarda(k); }, ACQUA});
      if (l != s.luogo) mostra(l ? l : c_.tratta(persona_).a, l ? luogo(l) : T("In viaggio verso ", "On the way to ") + luogo(c_.tratta(persona_).a));
      break;
    }
    case Scheda::legami:
      for (const int id : q) if (id < CERCA_PROVA) v.push_back(voce_paese(id));
      if (c_.in_valle()) v.push_back({T("Ascolta KBUG", "Listen to KBUG"), T("Le chiamate di oggi.", "Today’s calls."), [this] { vista_ = da_paese_; apri_radio(); }, CREMA});
      break;
    case Scheda::nastri: {
      if (s.nastri.empty()) break;
      const Nastro& f = s.nastri[u(nastro_)];
      const bool ultimo = u(nastro_) + 1 == s.nastri.size();
      for (const int id : q) if ((ultimo && id >= CERCA_PROVA && id < AL_RADAR) || id == AL_RADAR + nastro_ || id == RECUPERA + nastro_) v.push_back(voce_paese(id));
      if (!f.modo && !f.prova && f.vero >= 0 && s.luogo != f.luogo) mostra(f.luogo, T("Qui si può cercare la prova: ", "Evidence can be found at: ") + luogo(f.luogo) + ".");
      if (f.eco.giorno >= 0 && !f.eco.pronto && s.luogo != f.eco.luogo) mostra(f.eco.luogo, luogo(f.eco.luogo) + ".");
      break;
    }
    case Scheda::voci: {
      if (s.notizie.empty()) break;
      accorda_voci();
      const int k = VOCE + 100 * notizia_;
      for (const int id : {k + dicitore_, k + CHIARISCI + dicitore_, k + VERIFICA, k + IN_ONDA}) if (c_.si_puo_dire(id)) v.push_back(voce_paese(id));
      const Notizia& f = s.notizie[u(notizia_)];
      if (c_.in_valle() && f.trasmessa < 0) {
        const int l = c_.dove_abitante(dicitore_), meta = f.verificata >= 0 ? 28 : f.luogo;
        if (l != s.luogo) v.push_back({T("Raggiungi ", "Reach ") + gente(dicitore_), l ? luogo(l) : T("In viaggio verso ", "On the way to ") + luogo(c_.tratta(dicitore_).a), [this, l = l ? l : c_.tratta(dicitore_).a] { guarda(l); }, CREMA});
        if (meta && meta != s.luogo && meta != l) v.push_back({f.verificata >= 0 ? T("Vai in onda da KBUG", "Go on air from KBUG") : T("Cerca riscontri sul posto", "Look for evidence on site"), luogo(meta), [this, meta] { guarda(meta); }, CREMA});
      }
      v.push_back({T("Apri la scheda di ", "Open the file on ") + gente(dicitore_), T("Umore, legami, pista e ricordi.", "Mood, bonds, lead and memories."), [this] { apri_paese(Scheda::gente, dicitore_); }, CREMA});
      break;
    }
    case Scheda::roghi: {
      for (const int id : q) if (id == ROGO_SPENTO || id == AVVISA || id == ISOLA) v.push_back(voce_paese(id));
      if (const Rogo* a = c_.rogo()) { const auto [l, padrone] = sale()[u(a->sala)]; if (l != s.luogo) mostra(l, luogo(l) + "."); v.push_back({gente(padrone), T("Chi ci lavora.", "Who works there."), [this, padrone] { apri_paese(Scheda::gente, padrone); }, CREMA}); }
      if (c_.in_valle()) v.push_back({T("Ascolta KBUG", "Listen to KBUG"), T("Le chiamate di oggi.", "Today’s calls."), [this] { vista_ = da_paese_; apri_radio(); }, CREMA});
      break;
    }
    case Scheda::prove: case Scheda::ombre: voci_carte(v); break;
    case Scheda::lasciti: voci_lasciti(v); break;
    case Scheda::giornale: break;
  }
  return v;
}

void Gioco::premi_paese(Tasto k) {
  const auto v = voci_paese();
  const int m = static_cast<int>(v.size()), passo = (k == Tasto::giu || k == Tasto::destra) - (k == Tasto::su || k == Tasto::sinistra);
  const bool lato = k == Tasto::sinistra || k == Tasto::destra;
  if (passo) {
    if (scheda_ == Scheda::gente) { persona_ = (persona_ + passo * (lato ? 19 : 1) + ABITANTI) % ABITANTI; scelta_ = 0; messaggio_ = false; }
    else if (scheda_ == Scheda::voci && lato) apri_notizia(notizia_ + passo);
    else if (scheda_ == Scheda::voci) {
      if (c_.stato().notizie.empty()) return;
      const auto q = albero(notizia_);
      const auto i = static_cast<int>(std::find_if(q.begin(), q.end(), [&](const Ramo& r) { return r.chi == dicitore_; }) - q.begin()), quanti = static_cast<int>(q.size());
      dicitore_ = q[u((i + passo + quanti) % quanti)].chi; scelta_ = 0; messaggio_ = false;
    }
    else if (scheda_ == Scheda::prove && lato) { const auto q = archivio_prove(); if (q.empty()) return; const int m1 = static_cast<int>(q.size()), i = static_cast<int>(std::find(q.begin(), q.end(), fascicolo_) - q.begin()); fascicolo_ = q[u((i + passo + m1) % m1)]; scelta_ = 0; messaggio_ = false; }
    else if (scheda_ == Scheda::lasciti && lato) { lascito_ = std::clamp(lascito_ + passo, 0, std::max(0, static_cast<int>(c_.stato().lasciti.size()) - 1)); scelta_ = 0; messaggio_ = false; }
    else if (scheda_ == Scheda::ombre && lato) { ombra_ = std::clamp(ombra_ + passo, 0, std::max(0, static_cast<int>(c_.stato().ombre.size()) - 1)); scelta_ = 0; messaggio_ = false; }
    else if (scheda_ == Scheda::nastri && lato) { nastro_ = std::clamp(nastro_ + passo, 0, std::max(0, static_cast<int>(c_.stato().nastri.size()) - 1)); scelta_ = 0; messaggio_ = false; }
    else if (scheda_ == Scheda::giornale) { if (ultimo_numero() >= 0) numero_ = std::clamp(numero_ + passo, 0, ultimo_numero()); }
    else if (m) scelta_ = (scelta_ + passo + m) % m;
    return;
  }
  switch (k) {
    case Tasto::esc: vista_ = da_paese_; scelta_ = 0; messaggio_ = false; return;
    case Tasto::pausa: { const auto q = schede(); const auto i = std::find(q.begin(), q.end(), scheda_); apri_paese(i + 1 == q.end() ? q.front() : *(i + 1)); return; }
    case Tasto::taccuino: if (scheda_ == Scheda::gente && (c_.episodi() & PISTE)) { pista_sua_ = !pista_sua_; scelta_ = 0; messaggio_ = false; suoni_.push_back("suono/click"); } return;
    case Tasto::mappa: if (c_.in_valle()) apri_valle(); else { vista_ = Vista::scena; scelta_ = 0; } return;
    case Tasto::radio: if (c_.in_valle()) { vista_ = da_paese_; apri_radio(); } return;
    case Tasto::usa: if (m) scelta_ = (scelta_ + 1) % m; messaggio_ = false; return;
    case Tasto::guida: {                            // il prossimo fra quelli che sono qui
      if (scheda_ == Scheda::voci && !c_.stato().notizie.empty()) {
        const auto q = albero(notizia_);
        const auto i = std::find_if(q.begin(), q.end(), [&](const Ramo& r) { return r.chi == dicitore_; });
        const auto qui = [&](const Ramo& r) { return c_.dove_abitante(r.chi) == c_.stato().luogo; };
        auto j = std::find_if(i == q.end() ? i : i + 1, q.end(), qui);
        if (j == q.end()) j = std::find_if(q.begin(), q.end(), qui);
        if (j != q.end()) { dicitore_ = j->chi; scelta_ = 0; messaggio_ = false; }
        return;
      }
      if (scheda_ != Scheda::gente) return;
      const auto q = presenti(c_.stato().luogo);
      if (q.empty()) return;
      const auto i = std::find_if(q.begin(), q.end(), [&](int j) { return j > persona_; });
      persona_ = i == q.end() ? q.front() : *i; scelta_ = 0; messaggio_ = false;
      return;
    }
    default: break;
  }
  const int i = k == Tasto::invio ? scelta_ : k >= Tasto::n1 && k <= Tasto::n9 ? static_cast<int>(k) - static_cast<int>(Tasto::n1) : -1;
  if (scheda_ == Scheda::giornale && i >= 0 && u(i) < articoli_.size()) { apri_paese(Scheda::gente, articoli_[u(i)].chi); return; }
  if (i >= 0 && i < m) { const auto f = v[u(i)].fai; f(); }
}

// ---- Le pagine -------------------------------------------------------------------------------------------------------

void Gioco::linguette(Tela& t) {
  const Stato& s = c_.stato();
  t.rettangolo(0, 0, LARGO, 30, NOTTE); t.rettangolo(0, 30, LARGO, 1, AMBRA);
  medio_.scrivi(t, 12, 7, T("Giorno ", "Day ") + n(s.giorno + 1) + "/15", AMBRA);
  medio_.scrivi(t, 116, 7, orologio(minuto_mostrato()), CREMA);
  const auto quali = schede();
  const int passo = quali.size() > 8 ? 71 : quali.size() > 6 ? 78 : quali.size() > 4 ? 92 : 122, largo = passo - 5;
  for (std::size_t i = 0; i < quali.size(); ++i) {
    const Scheda k = quali[i];
    const char* nome = k == Scheda::gente ? T("Gente", "People") : k == Scheda::legami ? T("Legami", "Bonds") : k == Scheda::nastri ? T("Nastri", "Tapes") : k == Scheda::voci ? T("Voci", "Rumors") : k == Scheda::roghi ? T("Roghi", "Fires") : k == Scheda::prove ? T("Prove", "Files") : k == Scheda::ombre ? T("Ombre", "Shadows") : k == Scheda::lasciti ? T("Turni", "Shifts") : T("Giornale", "Paper");
    const bool qui = k == scheda_, allarme = (k == Scheda::roghi && c_.in_valle() && c_.rogo()) || (k == Scheda::lasciti && c_.in_valle() && std::any_of(s.lasciti.begin(), s.lasciti.end(), [](const Lascito& f) { return f.stato == Lascito::disperso; }));
    const int px = 190 + static_cast<int>(i) * passo;
    t.rettangolo(px, 5, largo, qui ? 26 : 22, qui ? TASTO_VIVO : TASTO);
    t.cornice(px, 5, largo, qui ? 26 : 23, qui ? AMBRA : allarme ? ROSSO : BORDO);
    if (qui) t.rettangolo(px + 1, 30, largo - 2, 1, TASTO_VIVO);
    medio_.al_centro(t, px + largo / 2 - (allarme ? 6 : 0), 9, nome, qui ? BIANCO : CREMA);
    if (allarme) mappa_.icona(t, px + largo - 13, 11, k == Scheda::roghi ? Carta::fiamma : Carta::sos);
    zone_.push_back({px, 4, largo, 26, [this, k] { apri_paese(k); }, -1});
  }
  if (quali.size() < 7) piccolo_.scrivi(t, 754, 9, T("{P} pagina", "{P} page"), SPENTO);
  bottone(t, LARGO - 128, 5, 116, 22, {T("{Esc} Chiudi", "{Esc} Close"), "", [this] { vista_ = da_paese_; scelta_ = 0; messaggio_ = false; }, CREMA}, -1, false);
}

void Gioco::vista_paese(Tela& t, Tavolozza& p) {
  nastro_ = std::clamp(nastro_, 0, std::max(0, static_cast<int>(c_.stato().nastri.size()) - 1));
  switch (scheda_) {
    case Scheda::gente: pagina_gente(t); break;
    case Scheda::legami: pagina_legami(t); break;
    case Scheda::nastri: pagina_nastri(t); break;
    case Scheda::voci: pagina_voci(t); break;
    case Scheda::roghi: pagina_roghi(t, p); break;
    case Scheda::prove: pagina_prove(t, p); break;
    case Scheda::ombre: pagina_ombre(t); break;
    case Scheda::giornale: pagina_giornale(t); break;
    case Scheda::lasciti: pagina_lasciti(t, p); break;
  }
  linguette(t);
}

void Gioco::pagina_gente(Tela& t) {
  const Stato& s = c_.stato();
  const Abitante& r = s.gente[u(persona_)];
  const Profilo& p = profilo(persona_);
  const bool finita = s.fase == Fase::conclusa;
  scena_.disegna(t, quadro());

  // a sinistra l'elenco: chi è qui, chi viaggia, chi ti ha affidato qualcosa
  constexpr int EX = 12, EY = 38, EW = 312, EH = 336;
  t.rettangolo(EX, EY, EW, EH, NOTTE); t.cornice(EX, EY, EW, EH, BORDO);
  int finiti = 0;
  const int riga_mouse = mx_ >= EX && mx_ < EX + EW && my_ >= EY + 6 && my_ < EY + 6 + 19 * 16 ? (mx_ - EX) / (EW / 2) * 19 + (my_ - EY - 6) / 16 : -1;
  for (int i = 0; i < ABITANTI; ++i) {
    const Abitante& q = s.gente[u(i)];
    const int px = EX + 5 + i / 19 * 154, py = EY + 6 + i % 19 * 16, l = c_.dove_abitante(i);
    finiti += q.finito >= 0;
    if (i == persona_) t.rettangolo(px - 2, py - 1, 152, 16, TASTO_VIVO); else if (i == riga_mouse) t.rettangolo(px - 2, py - 1, 152, 16, TASTO);
    const Colore umore = q.umore <= -2 ? ROSSO : q.umore < 0 ? AMBRA : q.umore < 2 ? ACQUA : VERDE;
    t.rettangolo(px, py + 3, 7, 7, BUIO); t.rettangolo(px + 1, py + 4, 5, 5, umore);
    piccolo_.scrivi(t, px + 11, py, gente(i), i == persona_ ? BIANCO : l == s.luogo && !finita ? VERDE : l ? CREMA : SPENTO);
    int ix = px + 139;
    if (c_.lettera_per(i)) { mappa_.icona(t, ix, py + 2, Carta::busta); ix -= 10; }
    if (q.tradito) for (int k = 0; k < 7; ++k) { t.pixel(ix + 1 + k, py + 3 + k, ROSSO); t.pixel(ix + 7 - k, py + 3 + k, ROSSO); t.pixel(ix + 2 + k, py + 3 + k, ROSSO); t.pixel(ix + 8 - k, py + 3 + k, ROSSO); }
    else if (q.confidato >= 0) { t.rettangolo(ix + 2, py + 6, 6, 5, VIOLA); t.cornice(ix + 3, py + 3, 4, 4, VIOLA); }       // un lucchetto
    zone_.push_back({px - 2, py - 1, 152, 16, [this, i] { persona_ = i; scelta_ = 0; messaggio_ = false; }, -1});
  }
  t.rettangolo(EX + 6, EY + 313, EW - 12, 1, BORDO);
  piccolo_.scrivi(t, EX + 7, EY + 317, finita ? T("Progetti finiti: ", "Projects done: ") + n(finiti) + "/38" : n(static_cast<long>(presenti(s.luogo).size())) + T(" qui ({G})", " here ({G})"), finita ? CREMA : VERDE);
  if (!finita) piccolo_.a_destra(t, EX + EW - 7, EY + 317, T("progetti finiti ", "projects done ") + n(finiti) + "/38", SPENTO);

  // a destra la scheda
  constexpr int SX = 636, SW = 312, AX = SX + 10, AW = SW - 20;
  t.rettangolo(SX, EY, SW, EH, NOTTE); t.cornice(SX, EY, SW, EH, BORDO);
  int y = EY + 5;
  grande_.scrivi(t, AX, y, gente(persona_), AMBRA); y += 27;
  const int l = c_.dove_abitante(persona_);
  const Tratta& q = c_.tratta(persona_);
  const std::string dove = !l ? T("In viaggio → ", "Travelling → ") + luogo(q.a) + ", " + orologio(q.arriva) : luogo(l) + (l == q.da && q.a != l && c_.adesso() < q.parte ? ". " + orologio(q.parte) + " → " + luogo(q.a) : "");
  y = piccolo_.paragrafo(t, AX, y, AW, finita ? T("Di solito: ", "Usually: ") + luogo(p.luoghi[0]) : dove, l == s.luogo && !finita ? VERDE : CREMA, 2) + 3;
  if (pista_sua_ && (c_.episodi() & PISTE)) faccia_pista(t, AX, y, AW, EY + EH - 3);
  else faccia_vita(t, AX, y, AW, EY + EH - 3);
  if (c_.episodi() & PISTE) for (const int k : {0, 1}) {            // le due facce della scheda
    const int px = SX + SW - 96 + k * 46;
    t.rettangolo(px, EY + 5, 43, 19, pista_sua_ == k ? TASTO_VIVO : TASTO); t.cornice(px, EY + 5, 43, 19, pista_sua_ == k ? AMBRA : BORDO);
    piccolo_.al_centro(t, px + 21, EY + 7, k ? T("Pista", "Lead") : T("Vita", "Life"), pista_sua_ == k ? BIANCO : CREMA);
    zone_.push_back({px, EY + 5, 43, 19, [this, k] { pista_sua_ = k; scelta_ = 0; messaggio_ = false; }, -1});
  }

  // sotto: che cosa dice, e che cosa puoi fare
  scena_.velo(t, 380, 160);
  t.rettangolo(0, 380, LARGO, 1, AMBRA);
  y = 386;
  std::string esito;
  if (messaggio_) for (std::size_t i = visti_; i < s.eventi.size(); ++i) if (const auto testo = riga(s.eventi[i]); !testo.empty()) esito += (esito.empty() ? "" : " ") + testo;
  if (!esito.empty()) y = piccolo_.paragrafo(t, 16, y, 508, esito, ACQUA, 2) + 2;
  const bool chiuso = r.tradito;
  const std::string detto = chiuso ? T("È inutile che bussi. Lo so con chi hai parlato.", "Don’t bother knocking. I know who you told.") : battuta(persona_);
  if (finita && (c_.episodi() & EREDITA)) { medio_.scrivi(t, 16, y, T("Che ne è stato", "What became of them"), AMBRA); y = medio_.paragrafo(t, 16, y + 20, 508, epilogo(persona_), CREMA, (536 - y - 20) / medio_.h()); }
  else y = medio_.paragrafo(t, 16, y, 508, T("«", "“") + detto + T("»", "”"), CREMA, 3) + 2;
  const auto ieri = std::find_if(r.diario.rbegin(), r.diario.rend(), [&](const Memoria& m) { return m.giorno == s.giorno - 1 && (m.cosa == Cosa::scontro || m.cosa == Cosa::aiutato || m.cosa == Cosa::soccorso || m.cosa == Cosa::fuga || m.cosa == Cosa::lettera); });
  if (ieri != r.diario.rend() && !chiuso && !finita) {
    const std::string chi = ieri->chi < 0 ? "" : gente(ieri->chi), posto = ieri->luogo ? luogo(ieri->luogo) : "";
    y = piccolo_.paragrafo(t, 16, y, 508, ieri->cosa == Cosa::scontro ? T("«Ieri ", "“Yesterday ") + chi + T(" ha capito benissimo che cosa volevo dire.»", " knew exactly what I meant.”")
        : ieri->cosa == Cosa::aiutato ? T("«Ieri ", "“Yesterday ") + chi + T(" ha lasciato tutto per darmi una mano. Me lo ricorderò.»", " dropped everything to help me. I won’t forget that.”")
        : ieri->cosa == Cosa::soccorso ? std::string(T("«Ieri la radio continuava a chiamare. Quanto dovevo aspettare prima di muovermi?»", "“The radio kept calling yesterday. How long was I supposed to wait?”"))
        : ieri->cosa == Cosa::fuga ? T("«Ho lasciato tutto lì: ", "“I left everything behind: ") + posto + T(". Stanotte ho dormito con le scarpe.»", ". Slept in my shoes last night.”")
                                   : T("«Ho riletto tre volte il biglietto di ", "“I’ve read the note from ") + chi + T(". Forse è ora che ci parliamo.»", " three times. Maybe we should talk.”"), CREMA, 2) + 2;
  }
  const bool raccontato = finita && (c_.episodi() & EREDITA);
  if (r.confidato >= 0 && y < 520 && !raccontato) y = piccolo_.paragrafo(t, 16, y, 508, T("In confidenza: ", "In confidence: ") + gente(persona_, 2) + (r.mantenuto < 0 && !chiuso && !finita ? (s.giorno > r.confidato ? T(" Taci fino alle 21 di stasera.", " Keep quiet until 21:00 tonight.") : T(" Taci fino alle 21 di domani.", " Keep quiet until 21:00 tomorrow.")) : ""), VIOLA, std::max(1, (538 - y) / 15)) + 2;
  if (r.scritto >= 0 && y < 522 && !raccontato) {
    const std::string stato = r.consegnato >= 0 ? std::string(T("Consegnato", "Delivered")) : c_.lettera_per(persona_) && !finita ? T("Da consegnare entro il giorno ", "To deliver by day ") + n(std::min(15, r.scritto + 3)) : std::string(T("Mai consegnato", "Never delivered"));
    mappa_.icona(t, 16, y + 2, Carta::busta);
    piccolo_.paragrafo(t, 30, y, 494, T("Per ", "For ") + gente(p.rivale) + ". " + stato + (r.consegnato < 0 && !c_.lettera_per(persona_) ? std::string(".") : std::string(T(": «", ": “")) + gente(persona_, 5) + T("»", "”")), c_.lettera_per(persona_) && !finita ? AMBRA : SPENTO, std::max(1, (538 - y) / 15));
  }
  const auto v = voci_paese();
  if (!v.empty()) elenco(t, v);
  else if (!finita) medio_.paragrafo(t, 540, 390, 404, chiuso ? T("Con te non parla più.", "Not on speaking terms with you.") : T("Ripassa più tardi: fra impegni e partenze oggi non c’è altro tempo insieme.", "Try again later: between duties and departures there is no more time together today."), SPENTO);
}

void Gioco::faccia_vita(Tela& t, int AX, int y, int AW, int fondo) {
  const Stato& s = c_.stato();
  const Abitante& r = s.gente[u(persona_)];
  const bool finita = s.fase == Fase::conclusa;
  // umore ed energia
  constexpr std::array<const char*, 7> IT{"A pezzi", "Inquietudine", "Di malumore", "Tranquillità", "Di buon umore", "Fiducia", "Al settimo cielo"}, EN{"Shaken", "Uneasy", "Irritable", "Calm", "Cheerful", "Hopeful", "Elated"};
  const Colore cu = r.umore <= -2 ? ROSSO : r.umore < 0 ? AMBRA : r.umore < 2 ? ACQUA : VERDE;
  piccolo_.scrivi(t, AX, y, T(IT[u(r.umore + 3)], EN[u(r.umore + 3)]), cu);
  for (int k = -3; k <= 3; ++k) { const int h = 4 + std::abs(k) * 2; t.rettangolo(AX + 132 + (k + 3) * 6, y + (k < 0 ? 7 : 7 - h), 5, k ? h : 2, k == 0 ? Colore{SPENTO} : (k < 0 ? r.umore <= k : r.umore >= k) ? cu : Colore{TASTO_VIVO}); }
  piccolo_.a_destra(t, AX + 248, y, T("energia", "energy"), SPENTO);
  for (int k = 0; k < 5; ++k) t.rettangolo(AX + 253 + k * 8, y + 2, 6, 9, k < r.energia ? (r.energia <= 1 ? ROSSO : AMBRA) : TASTO_VIVO);
  y += 18;
  if (c_.episodi() & CLIMA) {                          // tensione, coraggio, cuore
    const std::array<std::tuple<const char*, int, int, Colore>, 3> cose{{{T("Tensione", "Tension"), r.animo.tensione, 6, r.animo.tensione >= 4 ? Colore{ROSSO} : Colore{AMBRA}}, {T("Coraggio", "Courage"), r.animo.coraggio, 6, ACQUA}, {T("Cuore", "Heart"), r.animo.cuore, 5, VERDE}}};
    int px = AX;
    for (const auto& [nome, v, massimo, c] : cose) { px = piccolo_.scrivi(t, px, y, nome, SPENTO) + 4; for (int k = 0; k < massimo; ++k) t.rettangolo(px + k * 5, y + 3, 4, 8, k < v ? c : Colore{TASTO_VIVO}); px += massimo * 5 + 9; }
    y += 17;
  }
  if (!finita) y = piccolo_.paragrafo(t, AX, y, AW, T("Oggi: ", "Today: ") + intento(persona_), CREMA, 2) + 3;
  // il progetto
  t.rettangolo(AX, y, AW, 1, BORDO); y += 4;
  const int fatto = std::min(r.progresso, r.meta);
  piccolo_.scrivi(t, AX, y, T("Progetto", "Project"), SPENTO);
  for (int k = 0; k < r.meta; ++k) t.rettangolo(AX + 74 + k * 14, y + 3, 12, 7, k < fatto ? (r.finito >= 0 ? VERDE : ACQUA) : TASTO_VIVO);
  if (r.finito >= 0) piccolo_.a_destra(t, AX + AW, y, T("g. ", "d. ") + n(r.finito + 1), VERDE);
  y = piccolo_.paragrafo(t, AX, y + 15, AW, r.finito >= 0 ? gente(persona_, 3) : gente(persona_, 0) + ".", r.finito >= 0 ? VERDE : CREMA, 3) + 3;
  // i legami: il più caro e il più amaro, si aprono con un clic
  t.rettangolo(AX, y, AW, 1, BORDO); y += 3;
  std::vector<int> altri;
  for (const auto& [j, v] : r.legami) altri.push_back(j);
  std::stable_sort(altri.begin(), altri.end(), [&](int a, int b) { return c_.simpatia(persona_, a) > c_.simpatia(persona_, b); });
  for (const int k : {0, 1}) {
    const int j = k ? altri.back() : altri.front(), v = c_.simpatia(persona_, j), px = AX + k * 142;
    const bool sopra = mx_ >= px && mx_ < px + 144 && my_ >= y && my_ < y + 17;
    if (sopra) t.rettangolo(px - 2, y, 146, 17, TASTO_VIVO);
    const Colore c = v > 0 ? VERDE : v < 0 ? ROSSO : SPENTO;
    if (v >= 0) { t.rettangolo(px, y + 4, 3, 4, c); t.rettangolo(px + 4, y + 4, 3, 4, c); t.rettangolo(px + 1, y + 7, 5, 2, c); t.rettangolo(px + 2, y + 9, 3, 1, c); t.pixel(px + 3, y + 10, c); }
    else for (int i = 0; i < 7; ++i) t.rettangolo(px + 3 + (i % 3 == 0 ? -1 : i % 3 == 1 ? 1 : 0), y + 3 + i, 2, 1, c);
    piccolo_.scrivi(t, px + 11, y + 1, gente(j) + " " + segno(v), sopra ? BIANCO : CREMA);
    zone_.push_back({px - 2, y, 146, 17, [this, j] { persona_ = j; scelta_ = 0; messaggio_ = false; }, -1});
  }
  y += 19;
  if (c_.episodi() & VISITE) {                       // parenti, colleghi, e una vecchia fiamma che si scopre solo conoscendosi
    int px = AX;
    for (const Vicino& q : c_.cerchia(persona_)) {
      if (q.tipo == 2 && r.confidato < 0 && r.casa.giorno < 0 && std::none_of(r.diario.begin(), r.diario.end(), [](const Memoria& m) { return m.cosa == Cosa::appuntamento; })) continue;
      const std::string nome = gente(q.chi);
      const int w = piccolo_.misura(nome) + 12;
      if (px + w > AX + AW) break;
      const bool sopra = mx_ >= px && mx_ < px + w && my_ >= y && my_ < y + 15;
      t.disco(px + 3, y + 8, 3, q.tipo == 0 ? Colore{AMBRA} : q.tipo == 1 ? Colore{ACQUA} : Colore{ROSSO});
      piccolo_.scrivi(t, px + 10, y, nome, sopra ? BIANCO : CREMA);
      zone_.push_back({px, y, w, 15, [this, j = q.chi] { persona_ = j; scelta_ = 0; messaggio_ = false; }, -1});
      px += w + 10;
    }
    if (px > AX) y += 17;
    if (r.scosso >= 0) y = piccolo_.paragrafo(t, AX, y, AW, T("Resta il peso del giorno ", "Still carries day ") + n(r.scosso + 1) + T(": serve una mano, o il diario letto insieme.", ": lend a hand, or read the diary together."), ROSSO, 2) + 2;
  }
  const bool chiuso = r.tradito;
  const int o = c_.opinione(persona_), vicini = std::max(0, r.confidenza + (o > 0) - (o < 0));       // quello che ha sentito dire avvicina o allontana
  piccolo_.scrivi(t, AX, y, T("Con te", "With you"), SPENTO);
  piccolo_.scrivi(t, AX + 74, y, chiuso ? T("fiducia tradita", "trust betrayed") : r.mantenuto >= 0 ? T("parola mantenuta", "word kept") : r.confidato >= 0 ? T("custodisci un segreto", "you hold a secret") : vicini >= 2 ? T("ha qualcosa da dirti", "has something to say") : r.confidenza ? T("vi conoscete", "acquainted") : T("ancora niente", "nothing yet"), chiuso ? ROSSO : r.confidato >= 0 ? VIOLA : r.confidenza ? VERDE : SPENTO);
  if (!chiuso && r.confidato < 0) for (int k = 0; k < 2; ++k) t.rettangolo(AX + AW - 18 + k * 9, y + 3, 7, 7, k < vicini ? VERDE : TASTO_VIVO);
  y += 17;
  // i ricordi, dal più recente
  t.rettangolo(AX, y, AW, 1, BORDO); y += 3;
  if (r.diario.empty()) piccolo_.paragrafo(t, AX, y, AW, T("Nessun ricordo ancora: la giornata finisce alle 21.", "No memories yet: the day ends at 21:00."), SPENTO, 2);
  for (auto m = r.diario.rbegin(); m != r.diario.rend(); ++m) {
    const auto righe = piccolo_.righe(ricordo(persona_, *m), AW - 26);
    if (y + static_cast<int>(righe.size()) * 14 > fondo) break;
    piccolo_.scrivi(t, AX, y, n(m->giorno + 1), AMBRA);
    for (const auto& testo : righe) { piccolo_.scrivi(t, AX + 26, y, testo, SPENTO); y += 14; }
    y += 1;
  }
}

void Gioco::pagina_legami(Tela& t) {
  const Stato& s = c_.stato();
  const Bollettino& b = s.contea.oggi;
  t.rettangolo(0, 0, LARGO, ALTO, NOTTE);
  // il cerchio dei cinque: ogni filo dice come stanno fra loro
  constexpr std::array<std::pair<int, int>, 5> POSTI{{{262, 84}, {446, 190}, {384, 354}, {140, 354}, {78, 190}}};
  const auto tinta = [](int v) { return v <= -2 ? static_cast<Colore>(ROSSO) : v == -1 ? static_cast<Colore>(ACCENTI + 6) : v == 0 ? static_cast<Colore>(BORDO) : v == 1 ? static_cast<Colore>(ACQUA) : static_cast<Colore>(VERDE); };
  t.rettangolo(12, 38, 500, 400, BUIO); t.cornice(12, 38, 500, 400, BORDO);
  for (const Coppia& p : s.coppie) {
    const auto [ax, ay] = POSTI[u(p.a)];
    const auto [bx, by] = POSTI[u(p.b)];
    const float lungo = std::hypot(static_cast<float>(bx - ax), static_cast<float>(by - ay)), nx = static_cast<float>(ay - by) / lungo, ny = static_cast<float>(bx - ax) / lungo;
    const bool oggi = !b.finito && b.luoghi.size() == 2 && std::min(b.squadra, b.riserva) == p.a && std::max(b.squadra, b.riserva) == p.b;
    const int grosso = std::abs(p.intesa) + 1;
    for (int k = 0; k < static_cast<int>(lungo); ++k) {
      const float f = static_cast<float>(k) / lungo;
      if (p.intesa < 0 && k / 7 % 2 == 0) continue;                         // i rapporti tesi sono fili spezzati
      if (p.intesa == 0 && k % 5) continue;
      const float trema = p.intesa <= -2 ? static_cast<float>((k / 7 + battito_ / 4) % 3 - 1) : 0;
      const int x0 = static_cast<int>(static_cast<float>(ax) + f * static_cast<float>(bx - ax) + nx * trema), y0 = static_cast<int>(static_cast<float>(ay) + f * static_cast<float>(by - ay) + ny * trema);
      if (oggi) for (int j = -4; j <= 4; ++j) if (std::abs(j) == 4 && k % 4 < 2) t.pixel(x0 + static_cast<int>(nx * static_cast<float>(j)), y0 + static_cast<int>(ny * static_cast<float>(j)), AMBRA);
      t.rettangolo(x0, y0, grosso, grosso, tinta(p.intesa));
    }
    if (p.debitore >= 0) {                                                   // il favore va da chi lo deve a chi lo aspetta
      const auto [dx, dy] = POSTI[u(p.debitore)];
      const auto [cx, cy] = POSTI[u(p.debitore == p.a ? p.b : p.a)];
      for (int k = 0; k < 4; ++k) {
        const float f = std::fmod(static_cast<float>(battito_) * .012f + static_cast<float>(k) * .25f, 1.f);
        const int x0 = static_cast<int>(static_cast<float>(dx) + f * static_cast<float>(cx - dx)), y0 = static_cast<int>(static_cast<float>(dy) + f * static_cast<float>(cy - dy));
        t.rettangolo(x0 - 3, y0 - 3, 8, 8, BUIO); t.rettangolo(x0 - 2, y0 - 2, 6, 6, VIOLA); t.rettangolo(x0 - 1, y0 - 1, 2, 2, CREMA);
      }
    }
  }
  for (const Coppia& p : s.coppie) if (p.intesa) {
    const int cx = (POSTI[u(p.a)].first + POSTI[u(p.b)].first) / 2, cy = (POSTI[u(p.a)].second + POSTI[u(p.b)].second) / 2;      // a metà le diagonali non si incrociano mai
    t.rettangolo(cx - 13, cy - 8, 26, 17, BUIO); t.cornice(cx - 13, cy - 8, 26, 17, tinta(p.intesa));
    piccolo_.al_centro(t, cx, cy - 7, segno(p.intesa), tinta(p.intesa));
  }
  for (int i = 0; i < 5; ++i) {
    const auto [px, py] = POSTI[u(i)];
    const bool squadra = i == b.squadra && !b.finito, riserva = i == b.riserva && !b.finito;
    t.rettangolo(px - 46, py - 40, 92, 96, NOTTE); t.cornice(px - 46, py - 40, 92, 96, squadra ? AMBRA : riserva ? ACQUA : BORDO);
    scena_.ritratto(t, px - 42, py - 36, i);
    piccolo_.scrivi(t, px - 41, py + 39, NOMI[u(i)], squadra ? AMBRA : riserva ? ACQUA : CREMA);
    for (int k = 0; k < 4; ++k) t.rettangolo(px + 12 + k * 8, py + 43, 6, 6, k < s.fiducia[u(i)] ? ACQUA : TASTO_VIVO);
    zone_.push_back({px - 46, py - 40, 92, 96, [this, i] { apri_paese(Scheda::gente, i); }, -1});
  }
  const std::array<const char*, 5> nomi{T("rottura", "rift"), T("attrito", "friction"), T("neutrale", "neutral"), T("intesa", "rapport"), T("complicità", "close")};
  int px = 20;
  for (int k = 0; k < 5; ++k) { t.rettangolo(px, 424, 9, 5, tinta(k - 2)); px = piccolo_.scrivi(t, px + 13, 419, nomi[u(k)], SPENTO) + 11; }
  t.rettangolo(px, 423, 6, 6, VIOLA); piccolo_.scrivi(t, px + 10, 419, T("favore", "favor"), SPENTO);
  int y = 446;
  std::string esito;
  if (messaggio_) for (std::size_t i = visti_; i < s.eventi.size(); ++i) if (const auto testo = riga(s.eventi[i]); !testo.empty()) esito += (esito.empty() ? "" : " ") + testo;
  if (!esito.empty()) medio_.paragrafo(t, 16, y, 496, esito, ACQUA, 5);
  else medio_.paragrafo(t, 16, y, 496, T("Quando le chiamate sono due, la seconda tocca alla riserva. Più va d’accordo con la squadra, meno fiducia serve perché si muova; chi deve un favore parte senza chiedere niente.", "When there are two calls, the second goes to the backup. The better they get along with the crew, the less trust it takes; whoever owes a favor just goes."), SPENTO, 5);

  constexpr int X = 540;
  medio_.scrivi(t, X, 40, T("La seconda linea di oggi", "Today’s second line"), AMBRA);
  const Coppia& p = c_.coppia(b.squadra, b.riserva);
  y = 62;
  if (b.finito || s.fase == Fase::conclusa) y = medio_.paragrafo(t, X, y, 404, T("Turno concluso.", "Shift over."), SPENTO);
  else if (b.luoghi.size() < 2) y = medio_.paragrafo(t, X, y, 404, T("Oggi una sola chiamata: se ne occupa ", "Only one call today, handled by ") + std::string(NOMI[u(b.squadra)]) + ".", CREMA, 2);
  else {
    y = medio_.paragrafo(t, X, y, 404, std::string(NOMI[u(b.squadra)]) + T(" di turno, ", " on duty, ") + NOMI[u(b.riserva)] + T(" di riserva: ", " as backup: ") + stato_riserva(b.riserva) + ".", CREMA, 3) + 3;
    const std::array<const char*, 5> voci{T("«Tengo il microfono aperto. Se senti due colpi, parti.»", "“I’ll leave the mic open. Two taps and you go.”"), T("«Vedo la pista dal parabrezza. Dimmi solo dove devo atterrare.»", "“I can see the strip through the windshield. Just tell me where to land.”"),
        T("«Ho segnato la strada sulla carta. Ci vediamo al bivio.»", "“I marked the road on the map. Meet you at the fork.”"), T("«Il motore perde olio, ma scommetto che arrivo prima di te.»", "“She’s leaking oil, but I bet I still beat you there.”"), T("«Ho messo via i campioni. Oggi mi porto la borsa del pronto soccorso.»", "“I put the samples away. Today I’m packing a first aid kit.”")};
    y = medio_.paragrafo(t, X, y, 404, std::string(NOMI[u(b.riserva)]) + ": " + (b.parlato ? voci[u(b.riserva)] : p.debitore == b.riserva ? T("«Mi hai tirato fuori dai guai. Stavolta vado io.»", "“You got me out of a jam. This one’s mine.”")
        : p.intesa < 0 ? T("«Prima voglio sapere chi mi copre la via di ritorno.»", "“First tell me who’s covering my way back.”") : p.intesa > 0 ? T("«Conosco quella voce anche in mezzo alle scariche.»", "“I’d know that voice through any amount of static.”") : T("«Prova, uno, due. Mi ricevi?»", "“Testing, one, two. Do you read me?”")), ACQUA, 2);
  }
  y += 10;
  t.rettangolo(X, y, 404, 1, BORDO); y += 6;
  medio_.scrivi(t, X, y, T("Che cosa si ricordano", "What they remember"), AMBRA);
  piccolo_.a_destra(t, X + 404, y + 1, T("favori restituiti ", "favors repaid ") + n(s.favori), SPENTO); y += 21;
  if (s.note.empty()) piccolo_.paragrafo(t, X, y, 404, T("Ancora niente. Chi torna nel posto da cui un altro si è ritirato si guadagna un favore.", "Nothing yet. Whoever returns to a place another fled from earns a favor."), SPENTO);
  for (auto q = s.note.rbegin(); q != s.note.rend(); ++q) {
    const auto righe = piccolo_.righe(racconta(*q), 404 - 26);
    if (y + static_cast<int>(righe.size()) * 14 > 380) break;
    piccolo_.scrivi(t, X, y, n(q->giorno + 1), AMBRA);
    for (const auto& r : righe) { piccolo_.scrivi(t, X + 26, y, r, CREMA); y += 14; }
    y += 3;
  }
  if (const auto v = voci_paese(); !v.empty()) elenco(t, v);
}

void Gioco::pagina_nastri(Tela& t) {
  const Stato& s = c_.stato();
  scena_.disegna(t, quadro());
  if (s.nastri.empty()) { t.rettangolo(0, 0, LARGO, ALTO, NOTTE); medio_.scrivi(t, 16, 50, T("Nessun nastro.", "No tapes."), SPENTO); return; }
  const Nastro& f = s.nastri[u(nastro_)];
  const Eco& e = f.eco;
  const std::string k = "nastro." + n(f.tipo);
  scena_.bobine(t, f.modo && f.giusta, 14, 42);
  // il nastro
  const int alto = f.modo ? 300 : f.prova ? 220 : 58 + medio_.h() * static_cast<int>(medio_.righe(x(k + ".x"), 492).size());
  t.rettangolo(14, 232, 512, alto, NOTTE); t.cornice(14, 232, 512, alto, BORDO);
  constexpr int X = 24, W = 492;
  int y = 238;
  grande_.scrivi(t, X, y, x(k + ".t"), AMBRA); y += 28;
  y = medio_.paragrafo(t, X, y, W, x(k + ".x"), CREMA) + 3;
  piccolo_.scrivi(t, X, y, T("Luogo della prova: ", "Evidence site: ") + luogo(f.luogo) + (c_.occupato(f.luogo) && s.fase != Fase::conclusa ? T(", occupato dalla colonia", ", taken by the colony") : ""), SPENTO); y += 17;
  if (f.prova) y = medio_.paragrafo(t, X, y, W, std::string(f.prova == PROVA_NASTRO ? T("Dal nastro precedente. ", "From the previous tape. ") + legame_nastri(nastro_ - 1) + " " : f.prova == INDAGINE_LORO ? T("Hanno indagato insieme. ", "They investigated together. ") : f.prova == CHIEDI_JACKIE ? T("Jackie conferma. ", "Jackie confirms. ") : T("La prova. ", "The evidence. ")) + x(k + ".prova." + n(f.vero)), VERDE, 4) + 3;
  if (f.modo) {
    const std::array<const char*, 3> scorte{T("cariche", "charges"), T("ricambi", "parts"), T("acquedotto", "waterworks")};
    const std::string come = f.modo == DECIDONO ? T("Hanno deciso da soli: ", "They decided on their own: ") : f.modo == RIUNISCILI ? T("Accordo in privato: ", "A private agreement: ") : T("In onda: ", "On air: ");
    y = medio_.paragrafo(t, X, y, W, T("Giorno ", "Day ") + n(f.giorno + 1) + ". " + come + T("ha ragione ", "backed ") + NOMI[u(f.scelta ? f.b : f.a)] + ". " + (f.giusta ? x(k + ".bene." + n(f.vero)) : x(k + ".male") + (f.prova ? "" : " " + x(k + ".prova." + n(f.vero)))), f.giusta ? VERDE : ROSSO, 5) + 2;
    piccolo_.scrivi(t, X, y, T("Intesa ", "Rapport ") + segno(f.intesa) + ", " + scorte[u(f.tipo)] + " " + segno(f.guadagno), CREMA); y += 18;
    // la scia
    if (e.giorno < 0) { if (s.fase != Fase::conclusa) y = piccolo_.paragrafo(t, X, y, W, T("Domattina la seconda chiamata di KBUG verrà da qui.", "Tomorrow morning KBUG’s second call will come from this."), AMBRA); }
    else {
      const std::string chi = e.esito == Esito::attesa ? T("Entro le ", "By ") + n(s.contea.oggi.scadenza) + ":00" : e.esito == Esito::tu ? T("Ci sei andato tu", "You went") : e.esito == Esito::perso ? T("Nessuno è arrivato", "Nobody came") : e.esito == Esito::vicino ? T("Ci ha pensato chi era già lì", "Handled by someone already there") : T("Ci ha pensato la squadra", "Handled by the crew");
      const int resta = std::max(1, (528 - y) / 15);
      y = piccolo_.paragrafo(t, X, y, W, T("La scia, giorno ", "The trail, day ") + n(e.giorno + 1) + ", " + luogo(e.luogo) + ". " + (resta > 4 ? x("eco." + n(f.tipo) + "." + (f.giusta ? "0" : "1")) + " " : "") + chi + ". " +
          (e.uso ? riga_paese({e.speso, 0, Fatto::scia, {nastro_, 2}}) : e.esito == Esito::perso && !e.pronto ? riga_paese({e.giorno, 0, Fatto::scia, {nastro_, 0}}) : x("eco." + n(f.tipo) + ".cosa") + (e.radar ? T(": destinazione radar.", ": bound for the radar.") : T(": servirà al prossimo nastro.", ": it will help with the next tape."))), e.uso ? ACQUA : e.esito == Esito::perso ? ROSSO : AMBRA, resta);
    }
  }
  // a destra: quale nastro, e le due voci
  constexpr int DX = 540, DW = 404;
  for (int i = 0; i < 3; ++i) {
    const int px = DX + i * 137;
    const bool c_e = u(i) < s.nastri.size();
    t.rettangolo(px, 42, 130, 22, c_e && i == nastro_ ? TASTO_VIVO : TASTO); t.cornice(px, 42, 130, 22, c_e && i == nastro_ ? AMBRA : BORDO);
    const Colore c = !c_e ? BORDO : !s.nastri[u(i)].modo ? AMBRA : s.nastri[u(i)].giusta ? VERDE : ROSSO;
    t.rettangolo(px + 7, 50, 7, 7, c);
    piccolo_.scrivi(t, px + 20, 46, c_e ? T("Nastro ", "Tape ") + n(i + 1) : T("dal giorno ", "from day ") + n(5 * i + 1), c_e ? CREMA : BORDO);
    if (c_e) zone_.push_back({px, 42, 130, 22, [this, i] { nastro_ = i; scelta_ = 0; messaggio_ = false; }, -1});
  }
  if (f.vero < 0) { t.rettangolo(DX, 72, DW, 60, NOTTE); medio_.paragrafo(t, DX + 10, 80, DW - 20, T("Il nastro è rovinato. La seconda copia arriva all’alba del giorno 7.", "The tape is damaged. A second copy arrives at dawn on day 7."), SPENTO); }
  else for (const int i : {0, 1}) {
    const int chi = i ? f.b : f.a, cy = 72 + i * 92;
    const bool creduto = f.modo && f.scelta == i;
    t.rettangolo(DX, cy, DW, 86, NOTTE); t.cornice(DX, cy, DW, 86, creduto ? (f.giusta ? VERDE : ROSSO) : BORDO);
    scena_.ritratto(t, DX + 6, cy + 6, chi);
    medio_.scrivi(t, DX + 98, cy + 7, NOMI[u(chi)], creduto ? (f.giusta ? VERDE : ROSSO) : AMBRA);
    if (f.prova || f.modo) piccolo_.a_destra(t, DX + DW - 10, cy + 8, f.vero == i ? T("dice il vero", "is right") : T("si sbaglia", "is wrong"), f.vero == i ? VERDE : SPENTO);
    medio_.paragrafo(t, DX + 98, cy + 28, DW - 106, x(k + (i ? ".b" : ".a")), CREMA, 3);
  }
  int cy = 260;
  if (f.vero >= 0) {
    t.rettangolo(DX, cy, DW, 114, NOTTE); t.cornice(DX, cy, DW, 114, BORDO);
    cy = piccolo_.paragrafo(t, DX + 10, cy + 5, DW - 20, std::string(T("Fra ", "Between ")) + NOMI[u(f.a)] + T(" e ", " and ") + NOMI[u(f.b)] + T(" l’intesa è ", " rapport is ") + segno(c_.coppia(f.a, f.b).intesa) + ".", CREMA) + 3;
    if (!f.modo) piccolo_.paragrafo(t, DX + 10, cy, DW - 20, T("Dare ragione in onda piace a uno e offende l’altro. Con la prova puoi riunirli in privato. Se non fai niente, decidono loro alle 21 del giorno ", "Backing one on air pleases one and offends the other. With evidence you can bring them together in private. If you do nothing, they decide at 21:00 on day ") + n(f.scadenza + 1) + (f.prova ? "." : T(": se vanno d’accordo, la sera prima cercano la prova.", ": if they get along, they look for evidence the night before.")), SPENTO, 6);
    else piccolo_.paragrafo(t, DX + 10, cy, DW - 20, T("Quello che si recupera seguendo la scia chiarisce il nastro successivo, oppure apre una galleria sul radar del nido.", "Whatever you recover along the trail clears up the next tape, or opens a tunnel on the nest radar."), SPENTO, 6);
  }
  if (const auto v = voci_paese(); !v.empty()) { t.rettangolo(DX - 6, 382, DW + 14, 154, NOTTE); elenco(t, v); }
}

// ---- Il giornale -----------------------------------------------------------------------------------------------------

int Gioco::ultimo_numero() const { return c_.stato().fase == Fase::conclusa ? c_.stato().giorno : c_.stato().giorno - 1; }

// Una notizia per genere: soccorsi, progetti finiti, liti, aiuti, fughe, lavori. Ogni persona compare una volta sola
void Gioco::impagina(int giorno) {
  const Stato& s = c_.stato();
  articoli_.clear();
  std::set<int> usati;
  for (int giro = 0; giro < 3; ++giro) for (const Cosa cosa : {Cosa::vivo, Cosa::lutto, Cosa::promessa, Cosa::rivelato, Cosa::confidenza, Cosa::salvo, Cosa::domato, Cosa::perso, Cosa::recupero, Cosa::fuliggine, Cosa::soccorso, Cosa::finito, Cosa::patto, Cosa::rottura, Cosa::scontro, Cosa::aiuta, Cosa::fuga, Cosa::lavoro})   // si ripassa finché la pagina è piena
    for (int k = 0; articoli_.size() < 6 && k < ABITANTI; ++k) {
      const int i = static_cast<int>((static_cast<std::uint32_t>(k + giorno * 11) + s.seme) % ABITANTI);
      if (usati.contains(i)) continue;
      const auto& d = s.gente[u(i)].diario;
      const auto m = std::find_if(d.begin(), d.end(), [&](const Memoria& q) { return q.giorno == giorno && q.cosa == cosa; });
      if (m == d.end() || (m->chi >= 0 && usati.contains(m->chi))) continue;
      const int l = scena_.disegnato(i) && m->luogo ? m->luogo : profilo(i).luoghi[0];
      articoli_.push_back({i, *m, scena_.fotografia(i, a_.luogo(l).fondo)});
      usati.insert(i);
      if (m->chi >= 0) usati.insert(m->chi);
      break;
    }
  stampato_ = giorno; stampato_seme_ = s.seme;
}

void Gioco::pagina_giornale(Tela& t) {
  const Stato& s = c_.stato();
  constexpr auto inchiostro = [](int i) { return static_cast<Colore>(INCHIOSTRO + i); };
  for (int y = 31; y < ALTO; ++y) for (int x0 = 0; x0 < LARGO; ++x0) {                   // carta da giornale: grana, e i bordi più scuri
    const auto h = (static_cast<std::uint32_t>(x0) * 374761393u + static_cast<std::uint32_t>(y) * 668265263u) * 1274126177u;
    const int bordo = std::min({x0, LARGO - 1 - x0, ALTO - 1 - y});
    t.pixel(x0, y, inchiostro(15 - (h >> 28 == 0) - (static_cast<float>(bordo) < 14 * retino(x0, y))));
  }
  const auto testo = [&](const Carattere& c, int px, int py, int w, const std::string& r, int tinta, int massimo) {
    auto v = c.righe(r, w);
    if (static_cast<int>(v.size()) > massimo) { v.resize(u(massimo)); v.back() += "…"; }
    for (const auto& q : v) { c.scrivi(t, px, py, q, inchiostro(tinta), false); py += c.h(); }
    return py;
  };
  const auto al_centro = [&](const Carattere& c, int px, int py, const std::string& r, int tinta) { c.scrivi(t, px - c.misura(r) / 2, py, r, inchiostro(tinta), false); };
  if (ultimo_numero() < 0) {
    al_centro(grande_, LARGO / 2, 200, "Lizard Breath Star", 0);
    al_centro(medio_, LARGO / 2, 240, T("Il primo numero esce domattina.", "The first issue comes out tomorrow morning."), 4);
    return;
  }
  numero_ = std::clamp(numero_, 0, ultimo_numero());
  if (stampato_ != numero_ || stampato_seme_ != s.seme) impagina(numero_);

  // la testata: il carattere da 24 pixel, triplicato con le diagonali pulite
  {
    static const std::string NOME = "Lizard Breath Star";
    const int w = grande_.misura(NOME), h = grande_.h();
    Tela bozza;
    grande_.scrivi(bozza, 0, 0, NOME, 1, false);
    std::vector<std::uint8_t> px(static_cast<std::size_t>(w * h));
    for (int y = 0; y < h; ++y) for (int x0 = 0; x0 < w; ++x0) px[u(y * w + x0)] = bozza.riga(y)[x0];
    const auto g = triplica(px, w, h);
    const int x0 = (LARGO - w * 3) / 2;
    for (int y = 0; y < h * 3; ++y) for (int i = 0; i < w * 3; ++i) if (g[u(y * w * 3 + i)]) t.pixel(x0 + i, 32 + y, inchiostro(0));
  }
  t.rettangolo(16, 104, LARGO - 32, 3, inchiostro(0)); t.rettangolo(16, 124, LARGO - 32, 1, inchiostro(0));
  piccolo_.scrivi(t, 20, 108, T("Anno 1951 · N. ", "1951 · No. ") + n(numero_ + 1), inchiostro(2), false);
  al_centro(piccolo_, LARGO / 2, 108, T("Cronaca locale del giorno ", "Local news of day ") + n(numero_ + 1), 2);
  const std::string prezzo = T("Cinque centesimi", "Five cents");
  piccolo_.scrivi(t, LARGO - 20 - piccolo_.misura(prezzo), 108, prezzo, inchiostro(2), false);
  // le notizie grosse della giornata: raid, ronde, colonia
  std::string ultime;
  for (const Evento& e : s.eventi) if (e.giorno == numero_ && (e.fatto == Fatto::notte || (e.fatto == Fatto::ronda && (e.dati[2] == TIENE || e.dati[2] == CEDE)) || (e.fatto == Fatto::colonia && e.dati[1] == CEDE) || (e.fatto == Fatto::radio && e.dati[0] == 4) || e.fatto == Fatto::vicino)) if (const auto r = riga(e); !r.empty()) ultime += (ultime.empty() ? "" : r.back() == '.' && ultime.back() == '.' ? " " : " · ") + r;
  if (ultime.empty()) ultime = T("Notte tranquilla in tutta la valle.", "A quiet night across the valley.");
  testo(medio_, 20, 128, LARGO - 40, ultime, 0, 2);
  t.rettangolo(16, 163, LARGO - 32, 1, inchiostro(0));

  // sei articoli su tre colonne, con la fotografia retinata
  constexpr int CW = 300, FH = 88;
  for (std::size_t i = 0; i < articoli_.size(); ++i) {
    const Articolo& q = articoli_[i];
    const int px = 16 + static_cast<int>(i % 3) * 314, py = 168 + static_cast<int>(i / 3) * 172;
    if (i % 3) t.rettangolo(px - 8, py, 1, 166, inchiostro(9));
    const auto [scuro, chiaro] = std::minmax_element(q.foto.begin(), q.foto.end());
    const float buio = *scuro, ampio = std::max(40.f, static_cast<float>(*chiaro) - buio);
    for (int y = 0; y < FH; ++y) for (int x0 = 0; x0 < CW; ++x0) {
      const float l = (static_cast<float>(q.foto[u((y + 48) * 320 + x0 + 10)]) - buio) / ampio;
      t.pixel(px + x0, py + y, inchiostro(std::clamp(static_cast<int>(std::pow(l, .82f) * 14.f + retino(x0, y) * 2.f - .6f), 0, 14)));
    }
    t.cornice(px, py, CW, FH, inchiostro(1));
    const bool sopra = mx_ >= px && mx_ < px + CW && my_ >= py && my_ < py + 168;
    int y = py + FH + 2;
    piccolo_.scrivi(t, px, y, q.cosa.luogo ? maiuscole(luogo(q.cosa.luogo)) : T("IN VIAGGIO", "ON THE ROAD"), inchiostro(6), false);
    const std::string num = n(static_cast<long>(i) + 1);
    piccolo_.scrivi(t, px + CW - piccolo_.misura(num), y, num, inchiostro(6), false);
    y += 13;
    medio_.scrivi(t, px, y, gente(q.chi), inchiostro(0), false); medio_.scrivi(t, px + 1, y, gente(q.chi), inchiostro(0), false);
    if (sopra) t.rettangolo(px, y + 15, medio_.misura(gente(q.chi)) + 1, 1, inchiostro(0));
    y += 17;
    const std::string storia = q.cosa.cosa == Cosa::lavoro ? T("Il progetto di oggi: ", "Today’s project: ") + gente(q.chi, 0) + "."
        : q.cosa.cosa == Cosa::aiuta ? ricordo(q.chi, q.cosa) + T(" Il progetto: ", " The project: ") + gente(q.cosa.chi, 0) + "."
        : q.cosa.cosa == Cosa::patto || q.cosa.cosa == Cosa::rottura ? ricordo(q.chi, q.cosa) + " " + x("trama." + n(s.gente[u(q.chi)].trama.tema) + ".0") : ricordo(q.chi, q.cosa);
    testo(piccolo_, px, y, CW, storia, 2, 3);
    zone_.push_back({px, py, CW, 168, [this, chi = q.chi] { apri_paese(Scheda::gente, chi); }, -1});
  }
  // i piccoli annunci: chi ha quasi finito e cerca due braccia
  t.rettangolo(16, 509, LARGO - 32, 1, inchiostro(0));
  std::vector<int> quasi;
  for (int i = 0; i < ABITANTI; ++i) if (s.gente[u(i)].finito < 0 && !s.gente[u(i)].tradito) quasi.push_back(i);
  std::stable_sort(quasi.begin(), quasi.end(), [&](int a, int b) { const auto &q = s.gente[u(a)], &r = s.gente[u(b)]; return q.meta - q.progresso < r.meta - r.progresso; });
  if (numero_ == ultimo_numero() && s.fase != Fase::conclusa) for (int k = 0; k < 2 && u(k) < quasi.size(); ++k) {
    const int i = quasi[u(k)], px = 20 + k * 410;
    testo(piccolo_, px, 511, 396, T("CERCASI AIUTO. ", "HELP WANTED. ") + gente(i, 0) + ". " + gente(i) + ", " + luogo(profilo(i).luoghi[0]) + ".", 1, 2);
    zone_.push_back({px, 510, 396, 29, [this, i] { apri_paese(Scheda::gente, i); }, -1});
  } else piccolo_.scrivi(t, 20, 517, T("Numero arretrato dall’archivio di Norma.", "Back issue from Norma’s archive."), inchiostro(6), false);
  if (numero_ > 0) bottone(t, LARGO - 116, 513, 46, 22, {" ←", "", [this] { --numero_; }, CREMA}, -1, false);
  if (numero_ < ultimo_numero()) bottone(t, LARGO - 64, 513, 46, 22, {" →", "", [this] { ++numero_; }, CREMA}, -1, false);
}
