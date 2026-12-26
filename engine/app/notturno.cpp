// Quello che resta, il bollettino e le uscite dopo il coprifuoco, visti da Gioco: la pagina del turno di notte con i tre che non dormono, il tempo
// di oggi e chi cambia programma, Main Street di notte, il taccuino, e che cosa ne è stato di ciascuno.
#include <algorithm>
#include <cmath>

#include "app/gioco.hpp"

using namespace nucleo;
using namespace grafica;

namespace {
std::size_t u(int i) { return static_cast<std::size_t>(i); }
std::string n(long v) { return std::to_string(v); }
std::string orologio(int m) { return (m < 600 ? "0" : "") + n(m / 60) + ":" + (m % 60 < 10 ? "0" : "") + n(m % 60); }
std::string punto(std::string s) { return s + (s.empty() || s.back() == '.' ? "" : "."); }
constexpr std::array<int, 3> SPOSTA{90, 215, 36};                        // quanto si sposta ogni stanza perché l'oggetto resti fuori dal pannello
}  // namespace

// ---- Il turno di notte -----------------------------------------------------------------------------------------------

Gioco::Voce Gioco::voce_lascito(int id) {
  const Stato& s = c_.stato();
  const int k = (id - LASCITO) / 10;
  const Lascito& f = s.lasciti[u(k)];
  const std::string chi = x("turno." + n(k) + ".nome"), erede = gente(f.erede);
  const auto fai = [&](std::string nome, const char* quanto, std::string nota, Colore c) { return Voce{std::move(nome) + "\t" + quanto, std::move(nota), [this, id] { muovi_paese(id); }, c}; };
  switch ((id - LASCITO) % 10) {
    case CERCA_IN_CASA: return fai(T("Cerca nella casa", "Search the house"), "1 h", T("Sei sul posto: basta entrare e chiamare.", "You are here: go in and call out."), VERDE);
    case MANDA_SQUADRA: return fai(T("Manda i soccorsi", "Send a rescue crew"), "30 min", T("Una squadra parte da KBUG. Costa 1 ricambio.", "A crew leaves from KBUG. It costs 1 part."), AMBRA);
    case RACCOGLI: return fai(T("Prendi: ", "Take: ") + x("turno." + n(k) + ".cosa"), "30 min", T("Racconta qualcosa di chi l’ha lasciato. E di qualcun altro.", "It says something about whoever left it. And about someone else."), ACQUA);
    case CONFORTA: return fai(T("Ascolta il rimorso", "Hear the regret"), "30 min", erede + T(": umore +2, un passo verso la confidenza. Se dava la colpa a ", ": mood +2, one step closer. Any grudge against ") + gente(f.rivale) + T(", il rancore si attenua.", " softens."), VERDE);
    case MANTIENI: return fai(T("Mantieni la promessa", "Keep the promise"), "30 min", T("Il ricordo va a ", "The keepsake goes to ") + erede + T(", e il segreto resta fra voi. Li riavvicina a ", ", and the secret stays between you. It mends things with ") + punto(gente(f.rivale)), VERDE);
    default: return fai(T("Pubblica il segreto", "Publish the secret"), "30 min", (s.contea.ricambi < 6 ? T("Lo Star paga con un ricambio. ", "The Star pays with a part. ") : T("Scorte già piene: nessun compenso. ", "Your stores are full: no payment. ")) + erede + T(" non te lo perdonerà.", " will not forgive you."), ROSSO);
  }
}

void Gioco::voci_lasciti(std::vector<Voce>& v) {
  const Stato& s = c_.stato();
  if (s.lasciti.empty()) return;
  const Lascito& f = s.lasciti[u(lascito_)];
  for (const int id : c_.mosse_lascito(lascito_)) v.push_back(voce_lascito(id));
  const auto mostra = [&](int l, const std::string& nota) { if (c_.in_valle() && l != s.luogo) v.push_back({l == 33 ? T("Lo Star sulla carta", "The Star on the map") : l == f.casa ? T("La casa sulla carta", "The home on the map") : T("Il posto sulla carta", "The place on the map"), nota, [this, l] { guarda(l); }, CREMA}); };
  if (f.stato == Lascito::lavora) {
    const Rogo* a = c_.in_valle() ? c_.rogo() : nullptr;
    if (a && a->sala == lascito_) v.push_back({T("L’incendio di oggi", "Today’s fire"), T("Avvisa i volontari, e chi è di turno farà in tempo a uscire.", "Alert the volunteers, and whoever is on shift gets out in time."), [this] { apri_paese(Scheda::roghi); }, ROSSO});
    else mostra(sale()[u(lascito_)].luogo, T("Dove lavora di notte.", "Where the night shift is."));
  } else if (!f.fine && (f.stato == Lascito::disperso || f.preso < 0)) mostra(f.casa, f.stato == Lascito::disperso ? T("L’ultimo posto dove cercare.", "The last place to look.") : T("Qui c’è ancora qualcosa da recuperare.", "Something is still waiting here."));
  else if (!f.fine) mostra(33, T("Lo Star comprerebbe volentieri la storia.", "The Star would gladly buy the story."));
  v.push_back({gente(f.erede) + "\t" + (c_.in_valle() && c_.dove_abitante(f.erede) == s.luogo ? T("è qui", "is here") : ""), (f.stato == Lascito::disperso ? T("Chi aspetta notizie.", "Waiting for news.") : T("La persona più vicina a ", "The person closest to ") + punto(x("turno." + n(lascito_) + ".nome"))) + (s.fase == Fase::conclusa ? "" : T(" Oggi: ", " Today: ") + punto(intento(f.erede))), [this, i = f.erede] { apri_paese(Scheda::gente, i); }, CREMA});
}

void Gioco::pagina_lasciti(Tela& t, Tavolozza& p) {
  const Stato& s = c_.stato();
  if (s.lasciti.empty()) { t.rettangolo(0, 0, LARGO, ALTO, NOTTE); return; }
  lascito_ = std::clamp(lascito_, 0, static_cast<int>(s.lasciti.size()) - 1);
  const Lascito& f = s.lasciti[u(lascito_)];
  const std::string k = "turno." + n(lascito_), chi = x(k + ".nome"), erede = gente(f.erede), rivale = gente(f.rivale);
  const bool finita = s.fase == Fase::conclusa;
  interno_.apri(lascito_, f.stato == Lascito::morto, c_.cielo(21));
  const Interno::Riquadro q = Interno::ricordo(lascito_, SPOSTA[u(lascito_)]);
  const auto mosse = c_.mosse_lascito(lascito_);
  const bool si = std::find(mosse.begin(), mosse.end(), LASCITO + 10 * lascito_ + RACCOGLI) != mosse.end();
  interno_.vuota(t, SPOSTA[u(lascito_)], f.preso >= 0, si || q.ha(mx_, my_));
  interno_.colori(p);
  if (f.preso >= 0) {                                // il cartellino di chi l'ha portato via
    const std::string r = !f.fine ? T("Nella tua borsa", "In your bag") : f.fine == MANTIENI ? T("Restituito", "Returned") : T("Venduto allo Star", "Sold to the Star");
    const int w = piccolo_.misura(r) + 26, cx = std::clamp(q.x + q.w / 2, w / 2 + 8, 628 - w / 2), y = std::min(q.y + q.h / 2, 505);
    t.rettangolo(cx - w / 2 + 3, y + 3, w, 22, BUIO); t.rettangolo(cx - w / 2, y, w, 22, CREMA); t.cornice(cx - w / 2, y, w, 22, SPENTO);
    t.rettangolo(cx - w / 2 + 6, y + 9, 4, 4, ROSSO);
    piccolo_.scrivi(t, cx - w / 2 + 17, y + 4, r, NOTTE);
  }

  constexpr int SX = 636, SY = 38, SW = 312, SH = ALTO - SY - 8, AX = SX + 10, AW = SW - 20;
  zone_.push_back({q.x, q.y, std::min(q.w, SX - 6 - q.x), q.h, [this, si, id = LASCITO + 10 * lascito_ + RACCOGLI] { if (si) muovi_paese(id); else avvisa(x("turno." + n(lascito_) + ".cosa")); }, -1});
  // in basso a sinistra: com'è andata, o la voce di chi lavora qui
  std::string esito;
  if (messaggio_) for (std::size_t i = visti_; i < s.eventi.size(); ++i) if (const auto r = riga(s.eventi[i]); !r.empty()) esito += (esito.empty() ? "" : " ") + r;
  if (messaggio_ && esito.empty() && !s.registro.empty() && s.registro.back() >= LASCITO) esito = f.come == Lascito::squadra ? T("La squadra ha risposto alla radio.", "The crew answered by radio.") : T("Hai trovato una via di uscita.", "You found a way out.");
  const std::string voce = !esito.empty() ? esito : f.stato == Lascito::morto ? x(k + ".perso") : T("«", "“") + x(k + ".voce") + T("»", "”");
  {
    const int alto = static_cast<int>(medio_.righe(voce, 590).size()) * medio_.h() + 12;
    interno_.ombra(t, 0, 36, SX - 6, alto);
    medio_.paragrafo(t, 14, 42, 590, voce, !esito.empty() ? ACQUA : CREMA);
  }

  t.rettangolo(SX, SY, SW, SH, NOTTE); t.cornice(SX, SY, SW, SH, BORDO);
  const auto stato_di = [](const Lascito& w) { return w.stato == Lascito::lavora ? Colore{ACQUA} : w.stato == Lascito::disperso ? Colore{AMBRA} : w.stato == Lascito::salvo ? Colore{VERDE} : Colore{ROSSO}; };
  for (int i = 0; i < static_cast<int>(s.lasciti.size()); ++i) {
    const int px = AX + i * 98;
    const std::string nome = x("turno." + n(i) + ".nome");
    t.rettangolo(px, SY + 7, 94, 20, i == lascito_ ? TASTO_VIVO : TASTO); t.cornice(px, SY + 7, 94, 20, i == lascito_ ? AMBRA : BORDO);
    t.rettangolo(px + 6, SY + 14, 7, 7, stato_di(s.lasciti[u(i)]));
    piccolo_.scrivi(t, px + 20, SY + 9, nome.substr(0, nome.find(' ')), i == lascito_ ? BIANCO : CREMA);
    zone_.push_back({px, SY + 7, 94, 20, [this, i] { lascito_ = i; scelta_ = 0; messaggio_ = false; }, -1});
  }
  int y = SY + 33;
  grande_.scrivi(t, AX, y, chi, AMBRA); y += 27;
  constexpr std::array<const char*, 4> IT{"Di turno", "Ricerche in corso", "In salvo", "In memoria"}, EN{"On duty", "Missing", "Safe", "In memory"};
  medio_.scrivi(t, AX, y, T(IT[u(f.stato)], EN[u(f.stato)]), stato_di(f)); 
  if (f.saputo >= 0) piccolo_.a_destra(t, AX + AW, y + 1, T("giorno ", "day ") + n(f.saputo + 1), SPENTO);
  y += 19;
  y = piccolo_.paragrafo(t, AX, y, AW, T("Turno: ", "Shift: ") + luogo(sale()[u(lascito_)].luogo) + T(". Casa: ", ". Home: ") + punto(luogo(f.casa)), SPENTO, 2) + 5;
  t.rettangolo(AX, y, AW, 1, BORDO); y += 5;
  const auto v = voci_paese();
  const int cima = SY + SH - 36 - static_cast<int>(v.size()) * 21;
  const auto scrive = [&](const Carattere& c, const std::string& r, Colore tinta) { const int righe = (cima - 4 - y) / c.h(); if (righe > 0) y = c.paragrafo(t, AX, y, AW, r, tinta, righe) + 4; };
  switch (f.stato) {
    case Lascito::lavora:
      scrive(medio_, finita ? T("Il fuoco non è mai arrivato fin qui.", "The fire never reached this place.") : T("In caso di incendio avvisa i volontari: il preavviso permette di uscire anche se la stanza va perduta.", "If a fire breaks out, alert the volunteers: with a warning everyone gets out, even if the room is lost."), CREMA);
      break;
    case Lascito::disperso:
      scrive(medio_, T("La stanza è bruciata e nessuno ha notizie. C’è tempo fino alle 21 del giorno ", "The room burned down and there is no news. You have until 21:00 on day ") + n(f.termine + 1) + T(": vai a cercare di persona, o manda una squadra.", ": search in person, or send a crew."), CREMA);
      if (f.viaggio == s.giorno) scrive(piccolo_, erede + T(" sta provando a raggiungere la casa.", " is trying to reach the house."), VERDE);
      if (!s.contea.ricambi) scrive(piccolo_, T("Per la squadra serve un ricambio.", "The crew needs one part."), ROSSO);
      if (s.luogo == f.casa && !c_.accessibile(f.casa)) scrive(piccolo_, T("L’accesso alla casa è bloccato.", "The way to the house is blocked."), ROSSO);
      break;
    case Lascito::salvo:
      scrive(medio_, x(k + ".salvo"), CREMA);
      scrive(piccolo_, f.come == Lascito::avviso ? T("È bastata una telefonata in tempo.", "One call in time was enough.") : f.come == Lascito::fuoco ? T("Il fuoco è stato domato in tempo.", "The fire was put out in time.") : f.come == Lascito::amico ? erede + T(" ha fatto tutta la strada fin là, senza aiuto.", " went all the way there without help.") : f.come == Lascito::squadra ? std::string(T("La squadra ha risposto alla radio.", "The crew answered by radio.")) : std::string(T("Hai trovato tu la via di uscita.", "You found the way out.")), VERDE);
      break;
    case Lascito::morto:
      if (f.conforto >= 0) scrive(medio_, T("«", "“") + x(k + ".rimorso") + T("» ", "” ") + punto(erede), CREMA);
      else scrive(medio_, erede + T(" ha appena avuto la notizia. Non ne parla con nessuno.", " got the news. They won’t talk about it to anyone."), CREMA);
      if (f.rancore >= 0) scrive(piccolo_, T("Dà la colpa a ", "Blames ") + punto(rivale), ROSSO);
      if (f.ripreso >= 0) scrive(piccolo_, T("Dal giorno ", "Since day ") + n(f.ripreso + 1) + T(" ha ritrovato la forza di riprendere il progetto.", " has found the strength to return to the project."), VERDE);
      break;
  }
  if (f.preso >= 0) {
    t.rettangolo(AX, y, AW, 1, BORDO); y += 5;
    scrive(piccolo_, x(k + ".cosa"), AMBRA);
    if (!f.fine) scrive(medio_, T("«", "“") + rivale + " " + punto(x(k + ".segreto")) + T(" Promettimi che ne parlerai solo con ", " Promise you’ll tell only ") + punto(erede) + T("»", "”"), VIOLA);
    else scrive(medio_, f.fine == MANTIENI ? erede + T(" conserva il ricordo. Hai mantenuto la promessa.", " keeps the memento. You kept the promise.") : std::string(T("Il segreto è uscito sullo Star.", "The secret ran in the Star.")) + (f.compenso ? T(" Compenso: 1 ricambio.", " Payment: 1 part.") : ""), f.fine == MANTIENI ? VERDE : ROSSO);
  }
  scelta_ = std::clamp(scelta_, 0, std::max(0, static_cast<int>(v.size()) - 1));
  for (int i = 0; i < static_cast<int>(v.size()); ++i) bottone_valle(t, AX, cima + i * 21, AW, 19, v[u(i)], i);
  if (!v.empty()) piccolo_.paragrafo(t, AX, SY + SH - 33, AW, v[u(scelta_)].nota, SPENTO, 2);
}

// Che cosa ne è stato: si legge a partita finita, persona per persona
std::string Gioco::epilogo(int i) const {
  const Stato& s = c_.stato();
  const Abitante& r = s.gente[u(i)];
  std::string e = r.finito >= 0 ? gente(i, 3) : T("È rimasto un progetto sul tavolo. ", "One plan stayed on the table. ") + punto(gente(i, 0));
  const auto metti = [&](const std::string& q) { e += " " + punto(q); };
  for (int k = 0; k < static_cast<int>(s.lasciti.size()); ++k) if (const Lascito& f = s.lasciti[u(k)]; f.erede == i) {
    const std::string chi = x("turno." + n(k) + ".nome");
    if (f.stato == Lascito::morto) metti(T("Ha perso ", "Lost ") + chi);
    if (f.come == Lascito::amico) metti(T("Ha riportato a casa ", "Brought home ") + chi);
    if (f.fine == MANTIENI) metti(T("Conserva ancora il ricordo di ", "Still keeps a memento of ") + chi);
    else if (f.fine == STAMPA) metti(T("Non compra più lo Star", "No longer buys the Star"));
    else if (f.rancore >= 0) metti(T("Resta un conto aperto con ", "There is unfinished business with ") + gente(f.rivale));
    else if (f.conforto >= 0) metti(T("Ricorda il silenzio del Doc mentre raccontava del rogo", "Remembers Doc listening in silence to the story of the fire"));
  }
  if (const Fascicolo& f = r.fascicolo; f.aperto) {
    if (f.chiuso == A_WELLS) metti(T("Wells ha usato il reperto per la ronda di ", "Wells used the exhibit for the watch at ") + luogo(f.meta));
    if (f.chiuso == RESTITUISCI) metti(T("Ha riavuto un oggetto che credeva perduto", "Got back a keepsake once thought lost"));
    if (f.chiuso == RICATTA) metti(T("Il ricatto ha diviso due persone", "Blackmail drove two people apart"));
  }
  for (const Ombra& f : s.ombre) if (f.chiusa) {
    if (f.accusato == i) metti(f.chiusa == MEDIA ? T("Ha accettato un accordo sulle scorte", "Agreed to settle the dispute over supplies") : f.mente ? T("Lo Star ha pubblicato la smentita", "The Star cleared their name") : T("Il registro dei camion ha fatto il giro del paese", "The truck log made the rounds in town"));
    if (f.segugio == i && f.chiusa_da == i) metti(f.chiusa == PUBBLICA ? T("Ha firmato l’inchiesta sui camion", "Signed the story about the trucks") : T("Ha evitato uno scandalo sulle scorte", "Averted a scandal over supplies"));
  }
  int avvisi = 0, taciuti = 0, rivelati = 0;
  for (const Notte& q : s.notti) for (const Convegno& p : q.convegni) if (p.a == i) { avvisi += p.avvisato; taciuti += p.scelta == CUSTODISCI; rivelati += p.scelta == RIVELA; }
  if (rivelati) metti(T("Lo Star ha raccontato dove passava le notti", "The Star told everyone where the nights were spent"));
  else if (taciuti) metti(T("Nessuno ha mai saputo dei suoi incontri a tarda sera", "Nobody ever heard about the late meetings"));
  else if (avvisi) metti(T("Una sera ha dato retta al Doc ed è rimasto tutto com’era", "One night took Doc’s advice, and nothing came of it"));
  if (r.tradito) metti(T("Non ha perdonato il Doc", "Never forgave Doc"));
  else if (r.mantenuto >= 0) metti(T("Il segreto affidato al Doc è rimasto al sicuro", "Doc kept the secret safe"));
  if (r.trama.esito == Trama::patto || r.trama.esito == Trama::rottura) metti((r.trama.esito == Trama::patto ? T("Ha stretto un patto con ", "Made a pact with ") : T("Ha rotto con ", "Fell out with ")) + gente(r.trama.compagno));
  return e;
}

// ---- Il tempo --------------------------------------------------------------------------------------------------------

std::string Gioco::nome_cielo(Cielo k) const {
  constexpr std::array<const char*, 4> IT{"Sereno", "Vento", "Polvere", "Temporale"}, EN{"Clear", "Wind", "Dust", "Storm"};
  return T(IT[u(static_cast<int>(k))], EN[u(static_cast<int>(k))]);
}

void Gioco::icona_cielo(Tela& t, int px, int py, Cielo k) const {
  constexpr std::array<std::array<std::string_view, 13>, 4> FIGURE{{
      {"       a       ", "  a    a    a  ", "   a       a   ", "     aaaaa     ", "    aawwwaa    ", "    awwwaaa    ", " aa awwaaaa aa ", "    aaaaaaa    ", "    aaaaaaa    ", "     aaaaa     ", "   a       a   ", "  a    a    a  ", "       a       "},
      {"               ", "       qqq     ", "      q   q    ", "          q    ", " qqqqqqqqqq    ", "               ", "  qqqqqqqqqqq  ", "             q ", "  qqqqqqq    q ", "         q qqq ", "         q     ", "      q q      ", "       q       "},
      {"               ", " a  aa   a  aa ", "  aa  aaa  a   ", "               ", " aaaa  aa aaaa ", "a    aa  a     ", "               ", " aa  aaaa  aaa ", "   aa    aa    ", "               ", "  aaa aa  aaa  ", " a   a  aa   a ", "               "},
      {"     cccc      ", "   ccwwwwcc    ", "  cwwwwwwwwcc  ", " cwwwwwwwwwwwc ", " cccccccccccccc", "  cccccccccccc ", "      aa       ", " q   aa   q    ", "q   aaaaa q  q ", "   q  aa q  q  ", "  q  aa    q   ", "    aa  q      ", "    a  q       "}}};
  const auto& f = FIGURE[u(static_cast<int>(k))];
  for (int j = 0; j < 13; ++j) for (int i = 0; i < 15; ++i) if (const char c = f[u(j)][u(i)]; c != ' ') t.pixel(px + i, py + j, c == 'a' ? AMBRA : c == 'q' ? ACQUA : c == 'w' ? BIANCO : SPENTO);
}

std::vector<int> Gioco::cambi_programma() const {
  std::vector<int> v;
  const Stato& s = c_.stato();
  for (int i = 0; i < static_cast<int>(s.gente.size()); ++i) if (std::any_of(s.gente[u(i)].diario.begin(), s.gente[u(i)].diario.end(), [&](const Memoria& m) { return m.giorno == s.giorno && (m.cosa == Cosa::rinvio || m.cosa == Cosa::rinuncia); })) v.push_back(i);
  return v;
}

// Sopra il microfono di Dusty: mattina, pomeriggio, sera
void Gioco::bollettino(Tela& t) {
  if (!(c_.episodi() & CLIMA)) return;
  constexpr int X = 330, Y = 330, W = 300;
  t.rettangolo(X, Y, W, 44, NOTTE); t.cornice(X, Y, W, 44, BORDO);
  for (const int k : {0, 1, 2}) {
    const int ora = std::array{9, 15, 21}[u(k)], px = X + 4 + k * 98;
    const Cielo q = c_.cielo(ora);
    const bool adesso = minuto_mostrato() / 60 >= ora && (k == 2 || minuto_mostrato() / 60 < ora + 6);
    if (adesso) t.rettangolo(px, Y + 4, 96, 36, TASTO_VIVO);
    if (k) t.rettangolo(px - 1, Y + 6, 1, 32, BORDO);
    icona_cielo(t, px + 6, Y + 6, q);
    medio_.scrivi(t, px + 28, Y + 5, n(ora) + ":00", adesso ? AMBRA : SPENTO);
    piccolo_.scrivi(t, px + 6, Y + 23, nome_cielo(q), q >= Cielo::polvere ? AMBRA : CREMA);
  }
}

Gioco::Voce Gioco::voce_tempo() {
  const Cielo q = c_.cielo(15);
  const auto v = cambi_programma();
  std::string nota = q >= Cielo::polvere ? T("Le partenze di lavoro ritardano di ", "Work trips leave ") + n(q == Cielo::temporale ? 25 : 15) + T(" minuti. ", " minutes late. ") : std::string(T("Nessun ritardo per il maltempo. ", "No delays from the weather. "));
  if (!v.empty()) {
    nota += T("Hanno cambiato programma: ", "Changed plans: ");
    for (std::size_t i = 0; i < v.size() && i < 3; ++i) nota += (i ? ", " : "") + gente(v[i]);
    nota = v.size() > 3 ? nota + T(" e altri ", " and ") + n(static_cast<long>(v.size()) - 3) + T(".", " more.") : punto(nota);
  }
  return {T("Il tempo di oggi: ", "Today’s weather: ") + nome_cielo(q) + "\t" + (v.empty() ? "" : n(static_cast<long>(v.size()))), nota, [this, v] { if (v.empty()) return; vista_ = da_radio_; apri_paese(Scheda::gente, v[u(battito_) % v.size()]); }, q >= Cielo::polvere ? AMBRA : CREMA};
}

// Quello che ti dice chi rivedi: l'ultima cosa grossa che gli è capitata
std::string Gioco::ritrovo(int i) const {
  const Stato& s = c_.stato();
  const Abitante& r = s.gente[u(i)];
  const auto poi = [&](Cosa k) { return std::any_of(r.diario.begin(), r.diario.end(), [&](const Memoria& m) { return m.giorno > r.casa.giorno && m.cosa == k; }); };
  if (std::any_of(s.lasciti.begin(), s.lasciti.end(), [&](const Lascito& f) { return f.erede == i && f.stato == Lascito::morto; })) return T("Ho lasciato il suo posto a tavola. Non riesco a togliere il piatto.", "I still set a place at the table. I can’t bring myself to take the plate away.");
  if (poi(Cosa::perso)) return T("La cenere è arrivata fin qui. Stamattina ho lavato i vetri due volte.", "The ash reached this far. I washed the windows twice this morning.");
  if (poi(Cosa::finito)) return gente(i, 3);
  if (poi(Cosa::fuga)) return T("Da quando ho visto quelle mandibole tengo la valigia accanto alla porta.", "Ever since I saw those jaws I keep a bag by the door.");
  if (r.animo.tensione >= 4) return T("Mi sveglio a ogni camion di passaggio. Per un attimo sembra che il pavimento si muova.", "Every passing truck wakes me up. For a second I feel the floor move.");
  if (poi(Cosa::aiuta)) return T("Ho passato il pomeriggio a dare una mano. È bello che qualcuno conti su di me.", "I spent the afternoon lending a hand. It feels good to be needed.");
  return T("Ti ricordi che cosa volevo fare? ", "Remember my plan? ") + punto(gente(i, 0));
}

// ---- Dopo il coprifuoco ----------------------------------------------------------------------------------------------

Gioco::Voce Gioco::voce_esci() {
  const bool si = c_.stato().uscita;
  return {si ? T("Stasera esci\tannulla", "Going out tonight\tcancel") : T("Esci dopo le 21", "Go out after 21:00"), T("Main Street dopo il coprifuoco: finestre accese, incontri nascosti, formiche nei vicoli. Se fai tardi, domattina parti dopo.", "Main Street after curfew: lit windows, secret meetings, ants in the alleys. Stay out late and you start late tomorrow."),
          [this] { if (c_.scegli(ESCI)) suoni_.push_back("suono/click"); }, si ? VERDE : VIOLA};
}

std::string Gioco::nome_finestra(int k) const { return std::array{T("Pensione", "Hotel"), T("Star", "Star"), T("Pub", "Pub"), T("KBUG", "KBUG")}[u(k)]; }

std::string Gioco::confidenza(const Convegno& p) const {
  const Trama& q = c_.stato().gente[u(p.a)].trama;
  return p.tipo ? T("«", "“") + x("trama." + n(q.tema) + ".1") + " " + punto(gente(q.compagno)) + T("»", "”") : std::string(T("«Alla fiera non guardarmi. Lascia la chiave sotto il terzo gradino, come sempre.»", "“Don’t look at me at the fair. Leave the key under the third step, as always.”"));
}

std::string Gioco::riga_notte(const Notte& q, const Riga& r) const {
  if (r.formiche) return T("Formiche nel vicolo. La fuga ti costerà 30 minuti di riposo.", "Ants in the alley. Getting away costs you 30 minutes of rest.");
  if (r.id >= IN_AUTO && r.id < A_PIEDI + 4) return (r.id < A_PIEDI ? T("In auto: ", "By car: ") : T("A piedi: ", "On foot: ")) + punto(nome_finestra((r.id - IN_AUTO) % 4));
  if (r.id == ATTENDI) return T("Passano dieci minuti.", "Ten minutes pass.");
  if (r.id == CENTRALINO) return T("Il centralino ti ha dato gli orari.", "The operator gave you the times.");
  if (r.id == FAI_IL_PIENO) return T("Hai fatto rifornimento.", "You refueled.");
  const Convegno& p = q.convegni[u(r.quale)];
  if (r.id == METTI_IN_GUARDIA || r.id == METTI_IN_GUARDIA + 1) return gente(p.a) + T(", al telefono: «Ricevuto, Doc. Spengo la luce. Stasera non esco.»", ", on the phone: “Understood, Doc. Lights out. I’m staying in.”");
  if (r.id == PEDINA) return T("Hai seguito ", "You followed ") + gente(p.a) + T(" fino a: ", " to: ") + punto(nome_finestra(p.verso));
  if (r.id == ORIGLIA) return p.scoperto ? gente(p.a) + T(" ti ha visto alla finestra. La voce girerà.", " spotted you at the window. Word will spread.") : gente(p.a) + T(" e ", " and ") + gente(p.b) + ", " + nome_finestra(p.verso) + ". " + confidenza(p);
  return (r.id < RIVELA ? T("Hai tenuto per te il segreto di ", "You kept the secret of ") : T("Hai consegnato allo Star il segreto di ", "You gave the Star the secret of ")) + punto(gente(p.a));
}

std::vector<Passo> Gioco::ordine_notte() const {
  auto v = c_.passi_notturni();                      // prima quello che si può fare qui, poi le attese, il rientro e infine gli spostamenti
  const auto peso = [](const Passo& p) { return p.id >= IN_AUTO && p.id < A_PIEDI + 4 ? 5 : p.id == RIENTRA ? 4 : p.id == ATTENDI ? 2 : p.id == FAI_IL_PIENO ? 3 : p.id == CENTRALINO ? 1 : 0; };
  std::stable_sort(v.begin(), v.end(), [&](const Passo& a, const Passo& b) { return peso(a) < peso(b); });
  return v;
}

std::vector<Gioco::Voce> Gioco::voci_notte() {
  std::vector<Voce> v;
  const Stato& s = c_.stato();
  const Notte& q = *s.notte;
  for (const Passo& o : ordine_notte()) {
    const bool strada = o.id >= IN_AUTO && o.id < A_PIEDI + 4;
    const std::string tempo = "\t" + (o.minuti ? n(o.minuti) + (strada ? "'" : " min") : std::string());
    const auto metti = [&](std::string nome, std::string nota, Colore c) { v.push_back({std::move(nome) + tempo, std::move(nota), [this, id = o.id] { muovi_notte(id); }, c}); };
    const Convegno* p = o.quale >= 0 ? &q.convegni[u(o.quale)] : nullptr;
    const std::string chi = p ? gente(p->a) : "";
    if (o.id >= IN_AUTO && o.id < A_PIEDI) metti(T("Auto", "Drive"), nome_finestra(o.id - IN_AUTO) + T(", in auto. Benzina: ", ", by car. Gas: ") + n(o.benzina) + "/8.", CREMA);
    else if (o.id >= A_PIEDI && o.id < A_PIEDI + 4) { const bool m = o.id - A_PIEDI == q.agguato && !q.morso; metti(T("Piedi", "Walk"), nome_finestra(o.id - A_PIEDI) + (m ? T(", a piedi. Attenzione: qualcosa si muove nel vicolo, e scappare costa 30 minuti di riposo.", ", on foot. Careful: something is moving in the alley, and escaping costs 30 minutes of rest.") : T(", a piedi. Non consumi benzina.", ", on foot. No gas used.")), m ? ROSSO : CREMA); }
    else if (o.id == RIENTRA) metti(T("Rientra e dormi", "Go home to bed"), q.stanchezza() ? T("Domattina avrai ", "Tomorrow morning you lose ") + n(q.stanchezza()) + T(" minuti in meno.", " minutes.") : std::string(T("Se torni adesso, domattina sei in piedi alle 9. Dalle 22:40 perdi 30 minuti, dalle 23:30 un’ora.", "Go now and you are up at 9:00. From 22:40 you lose 30 minutes, from 23:30 an hour.")), AMBRA);
    else if (o.id == ATTENDI) metti(T("Aspetta", "Wait"), T("Resta nell’ombra e guarda le finestre.", "Stay in the shadows and watch the windows."), CREMA);
    else if (o.id == CENTRALINO) metti(T("Chiama il centralino", "Call the operator"), T("Ti dirà chi si incontra stasera, dove e quando.", "They will tell you who meets tonight, where and when."), ACQUA);
    else if (o.id == FAI_IL_PIENO) metti(s.contea.taniche ? T("Usa una tanica: pieno", "Use a can: full tank") : T("Un ricambio per benzina: +3", "Trade a part for gas: +3"), T("Serbatoio: ", "Tank: ") + n(s.serbatoio) + "/8.", CREMA);
    else if (o.id == PEDINA) metti(T("Pedina ", "Follow ") + chi, T("Parti quando si muove, e arrivi insieme senza farti vedere. Poi potrai origliare al sicuro.", "Leave when they do and arrive unseen. Then you can listen in safely."), VERDE);
    else if (o.id == ORIGLIA) metti(p->seguito ? T("Origlia, al sicuro", "Listen in, safely") : T("Origlia, rischio 25%", "Listen in, 25% risk"), p->seguito ? T("Nessuno sa che sei qui.", "Nobody knows you are here.") : T("Se ti vedono perdi la loro fiducia, un po’ di sonno, e la voce gira.", "If they spot you, you lose their trust, some sleep, and word gets around."), p->seguito ? VERDE : AMBRA);
    else if (o.id < CUSTODISCI) metti(T("Avvisa ", "Warn ") + chi, T("Annulla l’appuntamento e si fida di più. ", "Calls it off and trusts you more. ") + gente(p->b) + T(" aspetterà per niente.", " will wait for nothing."), ACQUA);
    else if (o.id < RIVELA) metti(T("Tieni il segreto: ", "Keep it secret: ") + chi, T("Un passo verso la confidenza, e i due si avvicinano.", "One step closer, and the two grow closer."), VERDE);
    else metti(T("Allo Star: ", "To the Star: ") + chi, s.giorno < GIORNI - 1 ? T("La ronda di domani è avvisata, +2 una volta. Con te non parlerà più.", "Tomorrow’s watch is warned, +2 once. You lose all their trust.") : T("Domani non ci sarà una ronda. Con te non parlerà più.", "There is no watch tomorrow. You lose all their trust."), ROSSO);
  }
  return v;
}

bool Gioco::muovi_notte(int id) {
  const int da = c_.stato().notte->dove;
  if (!c_.scegli(id)) return false;
  scelta_ = 0;
  if (id == RIENTRA) { viale_.ferma(); vista_ = Vista::scena; suoni_.push_back("suono/elbell"); return true; }
  const Notte& q = *c_.stato().notte;
  const Riga& r = q.righe.back();
  if (q.dove != da) viale_.parti(da, id >= A_PIEDI && id < A_PIEDI + 4, r.formiche);
  suoni_.push_back(r.formiche ? "suono/ants" : q.dove != da ? (id >= A_PIEDI && id < A_PIEDI + 4 ? "suono/click" : "suono/skid") : id == CENTRALINO || (id >= METTI_IN_GUARDIA && id < CUSTODISCI) ? "suono/elbell" : id == ORIGLIA ? "suono/voice1" : id == FAI_IL_PIENO ? "suono/met" : id == ATTENDI ? "suono/tick" : "suono/click");
  return true;
}

void Gioco::apri_notti() { da_notti_ = vista_ == Vista::notti ? da_notti_ : vista_; vista_ = Vista::notti; scelta_ = 0; suoni_.push_back("suono/click"); }

void Gioco::premi_notte(Tasto k) {
  const auto v = voci_notte();
  const int m = static_cast<int>(v.size());
  switch (k) {
    case Tasto::su: case Tasto::sinistra: scelta_ = (scelta_ + m - 1) % m; return;
    case Tasto::giu: case Tasto::destra: scelta_ = (scelta_ + 1) % m; return;
    case Tasto::esc: vista_ = Vista::menu; scelta_ = 0; return;
    case Tasto::taccuino: apri_notti(); return;
    case Tasto::aiuto: vista_ = Vista::aiuto; pagina_aiuto_ = 3; return;
    case Tasto::lingua: opzione(Impostazioni::lingua, t_.italiano); return;
    case Tasto::pannello: nascosto_ = !nascosto_; return;
    case Tasto::salva: avvisa(salva() ? T("Partita salvata", "Game saved") : T("Salvataggio non riuscito", "Could not save")); return;
    case Tasto::carica: avvisa(carica() ? T("Partita caricata", "Game loaded") : T("Nessuna partita valida", "No valid save")); return;
    case Tasto::spazio: muovi_notte(ATTENDI); return;
    default: break;
  }
  const int i = k == Tasto::invio ? scelta_ : k >= Tasto::n1 && k <= Tasto::n9 ? static_cast<int>(k) - static_cast<int>(Tasto::n1) : -1;
  if (i >= 0 && i < m) { const auto f = v[u(i)].fai; f(); }
}

void Gioco::disegna_notte(Tela& t, Tavolozza& p) {
  const Stato& s = c_.stato();
  const Notte& q = *s.notte;
  Viale::Sera sera;
  sera.dove = q.dove; sera.cielo = c_.cielo(21); sera.agguato = q.morso ? -1 : q.agguato;
  for (int k = 0; k < 4; ++k) sera.chiusa[u(k)] = !c_.accessibile(FINESTRE[u(k)]);
  for (const Convegno& w : q.convegni) {             // chi si vede controluce a quest'ora
    if (w.avvisato || q.ora >= w.fino) continue;
    sera.ospiti.push_back({q.ora < w.parte ? w.da : w.verso, w.a});
    sera.ospiti.push_back({w.verso, w.b});
    if (q.ora >= w.parte && q.ora < w.arriva) sera.ospiti.erase(sera.ospiti.end() - 2);      // per strada
  }
  viale_.disegna(t, sera);
  viale_.colori(p);
  if (nascosto_) return;
  // l'insegna di ogni casa, e chi si riconosce alla finestra
  const auto targa = [&](int cx, int y, const std::string& r, Colore c, bool viva) { const int w = piccolo_.misura(r) + 12; cx = std::clamp(cx, w / 2 + 2, LARGO - w / 2 - 2); t.rettangolo(cx - w / 2, y, w, 16, viva ? TASTO_VIVO : NOTTE); t.cornice(cx - w / 2, y, w, 16, viva ? AMBRA : BORDO); piccolo_.al_centro(t, cx, y + 1, r, c); };
  std::array<int, 4> usate{};
  for (const Viale::Ospite& o : sera.ospiti) {
    const auto [cx, cy] = Viale::finestra(o.finestra, usate[u(o.finestra)]++);
    if (q.chiamato || o.finestra == q.dove) targa(cx, cy - (usate[u(o.finestra)] == 2 ? 44 : 26), gente(o.chi), CREMA, false);
  }
  const auto passi = ordine_notte();
  const auto v = voci_notte();
  scelta_ = std::clamp(scelta_, 0, static_cast<int>(v.size()) - 1);
  const int id = passi[u(scelta_)].id, meta = id >= IN_AUTO && id < A_PIEDI + 4 ? (id - IN_AUTO) % 4 : -1;
  for (int k = 0; k < 4; ++k) {
    const int cx = std::array{132, 375, 617, 852}[u(k)];
    targa(cx, 256, nome_finestra(k) + (sera.chiusa[u(k)] ? T(": sbarrato", ": boarded up") : ""), sera.chiusa[u(k)] ? SPENTO : k == q.dove ? AMBRA : BIANCO, k == meta || k == q.dove);
  }
  // in alto l'ora, la benzina, la stanchezza; sotto, l'ultima cosa successa e la nota della voce scelta
  t.rettangolo(0, 0, LARGO, 30, NOTTE); t.rettangolo(0, 30, LARGO, 1, AMBRA);
  int px = medio_.scrivi(t, 12, 7, T("Dopo il coprifuoco", "After curfew"), AMBRA) + 16;
  px = medio_.scrivi(t, px, 7, T("Notte ", "Night ") + n(q.giorno + 1) + "/15", SPENTO) + 16;
  px = medio_.scrivi(t, px, 7, orologio(1260 + q.ora), CREMA) + 14;
  icona_cielo(t, px, 8, c_.cielo(21));
  px = piccolo_.scrivi(t, px + 22, 8, nome_cielo(c_.cielo(21)), SPENTO) + 22;
  px = piccolo_.scrivi(t, px, 8, T("Benzina", "Gas"), CREMA) + 6;
  for (int k = 0; k < 8; ++k) t.rettangolo(px + k * 8, 10, 6, 11, k < s.serbatoio ? (s.serbatoio <= 2 ? ROSSO : VERDE) : BORDO);
  px += 78;
  piccolo_.scrivi(t, px, 8, q.stanchezza() ? T("Domattina −", "Tomorrow −") + n(q.stanchezza()) + " min" : std::string(T("Domattina in orario", "On time tomorrow")), q.stanchezza() ? ROSSO : SPENTO);
  bottone(t, LARGO - 124, 5, 112, 21, {T("{J} Taccuino", "{J} Notebook"), "", [this] { apri_notti(); }, CREMA}, -1, false);
  const bool mezzanotte = q.ora >= 170;
  const std::string ultima = !q.righe.empty() ? riga_notte(q, q.righe.back()) : sera.ospiti.empty() ? T("Le finestre di Main Street sono buie.", "The windows on Main Street are dark.") : T("Qualcuno non dorme. Le luci delle finestre si accendono una alla volta.", "Someone is awake. One by one, the windows light up.");
  const std::string detto = mezzanotte ? T("È quasi mezzanotte. ", "It is almost midnight. ") + ultima : ultima, nota = v[u(scelta_)].nota;
  const int alto = static_cast<int>(medio_.righe(detto, 452).size()) * medio_.h() + static_cast<int>(piccolo_.righe(nota, 452).size()) * piccolo_.h() + 14;
  t.rettangolo(12, 38, 472, alto, NOTTE); t.cornice(12, 38, 472, alto, BORDO);
  const int y = medio_.paragrafo(t, 22, 43, 452, detto, CREMA) + 3;
  piccolo_.paragrafo(t, 22, y, 452, nota, ACQUA);
  // in basso: gli spostamenti sotto ogni casa, poi il resto
  t.rettangolo(0, 461, LARGO, 79, NOTTE); t.rettangolo(0, 461, LARGO, 1, AMBRA);
  int altre = 0;
  std::array<bool, 4> ci_va{};
  for (int i = 0; i < static_cast<int>(v.size()); ++i) {
    const int cosa = passi[u(i)].id;
    if (cosa >= IN_AUTO && cosa < A_PIEDI + 4) { const int k = (cosa - IN_AUTO) % 4; ci_va[u(k)] = true; bottone_valle(t, 8 + k * 238 + (cosa >= A_PIEDI ? 116 : 0), 465, 113, 17, {v[u(i)].nome, "", v[u(i)].fai, v[u(i)].tinta}, i); continue; }
    bottone_valle(t, 8 + altre / 3 * 317, 485 + altre % 3 * 18, 311, 17, v[u(i)], i);
    ++altre;
  }
  for (int k = 0; k < 4; ++k) {
    if (!ci_va[u(k)]) piccolo_.al_centro(t, 8 + k * 238 + 114, 466, k == q.dove ? T("Sei qui", "You are here") : sera.chiusa[u(k)] ? T("Sbarrato", "Boarded up") : T("Troppo tardi, o senza benzina", "Too late, or no gas"), k == q.dove ? AMBRA : SPENTO);
    const int prima = [&] { for (int i = 0; i < static_cast<int>(passi.size()); ++i) if (passi[u(i)].id == IN_AUTO + k || passi[u(i)].id == A_PIEDI + k) return i; return -1; }();
    zone_.push_back({std::array{12, 262, 498, 736}[u(k)], 130, 220, 290, [this, prima, k] { if (prima >= 0) scelta_ = prima; else if (c_.stato().notte && k == c_.stato().notte->dove) scelta_ = 0; }, -1});
  }
}

// Com'è stata la mattina dopo, da leggere al risveglio
std::string Gioco::mattina_dopo() const {
  const Stato& s = c_.stato();
  if (s.notti.empty() || s.registro.empty() || s.registro.back() != RIENTRA) return {};
  const Notte& q = s.notti.back();
  std::string r;
  if (s.fase != Fase::conclusa && q.stanchezza()) r = T("Ti alzi tardi: ", "You sleep in: ") + n(q.stanchezza()) + T(" minuti in meno stamattina.", " minutes lost this morning.");
  if (q.soffiata) r += (r.empty() ? "" : " ") + std::string(T("Lo Star ha avvisato la ronda: +2.", "The Star alerted the watch: +2."));
  return r;
}

void Gioco::vista_notti(Tela& t) {
  const Stato& s = c_.stato();
  titolo(t, T("Taccuino notturno", "Night notebook"));
  std::vector<const Notte*> notti;
  if (s.notte) notti.push_back(&*s.notte);
  for (auto i = s.notti.rbegin(); i != s.notti.rend(); ++i) notti.push_back(&*i);
  if (notti.empty()) { medio_.paragrafo(t, 24, 60, 700, T("Nessuna uscita ancora. Dalla carta scegli «Esci dopo le 21»: quando la giornata finisce, le finestre di Main Street si accendono.", "No nights out yet. On the map choose “Go out after 21:00”: when the day ends, the windows on Main Street light up."), SPENTO); return; }
  int col = 0, y = 52;
  constexpr int W = 448;
  const auto scrive = [&](const std::string& testo, int rientro, Colore c, const std::string& ora = {}) {
    const auto r = piccolo_.righe(testo, W - rientro);
    if (y + static_cast<int>(r.size()) * 14 > ALTO - 10) { if (col) return false; col = 1; y = 52; }
    const int px = 16 + col * 476;
    if (!ora.empty()) piccolo_.scrivi(t, px, y, ora, AMBRA);
    for (const auto& q : r) { piccolo_.scrivi(t, px + rientro, y, q, c); y += 14; }
    y += 2;
    return true;
  };
  for (const Notte* q : notti) {
    if (y > ALTO - 70) { if (col) break; col = 1; y = 52; }
    medio_.scrivi(t, 16 + col * 476, y, T("Notte ", "Night ") + n(q->giorno + 1) + ", " + orologio(1260 + q->ora), ACQUA);
    if (q->stanchezza()) piccolo_.a_destra(t, 16 + col * 476 + W, y + 1, "−" + n(q->stanchezza()) + T(" min al mattino", " min next morning"), ROSSO);
    y += 20;
    for (const Convegno& p : q->convegni) {
      if (!(q->chiamato || p.seguito || p.ascoltato || p.scoperto || p.avvisato)) continue;
      const std::string fine = p.avvisato ? T("annullato", "called off") : p.scelta == RIVELA ? T("consegnato allo Star", "given to the Star") : p.scelta == CUSTODISCI ? T("segreto custodito", "secret kept") : p.scoperto ? T("ti hanno visto", "you were spotted") : p.ascoltato ? T("ascoltato", "overheard") : "";
      if (!scrive(gente(p.a) + T(" e ", " and ") + gente(p.b) + ": " + orologio(1260 + p.arriva) + "–" + orologio(1260 + p.fino) + ", " + nome_finestra(p.verso) + (p.da != p.verso ? T(". Parte alle ", ". Leaves at ") + orologio(1260 + p.parte) + T(" da: ", " from: ") + nome_finestra(p.da) : "") + (fine.empty() ? "." : "; " + fine + "."), 0, p.scelta == RIVELA || p.scoperto ? ROSSO : p.avvisato ? SPENTO : VERDE)) return;
      if (p.ascoltato && !scrive(confidenza(p), 16, VIOLA)) return;
    }
    if (q->soffiata && !scrive(T("Lo Star ha avvisato la ronda: +2.", "The Star alerted the watch: +2."), 0, ACQUA)) return;
    for (auto r = q->righe.rbegin(); r != q->righe.rend(); ++r) if (r->id != ATTENDI && !scrive(r->id == ORIGLIA && !q->convegni[u(r->quale)].scoperto ? T("Hai origliato alla finestra.", "You listened at the window.") : riga_notte(*q, *r), 46, CREMA, orologio(1260 + r->ora))) return;
    y += 10;
  }
}

void Gioco::aiuto_notte(Tela& t) {
  int y = 54;
  for (const char* r : {
         T("Tre persone lavorano di notte dove può scoppiare un incendio: Otis alla radio, Ruth al giornale, Iris in laboratorio. Se avvisi i volontari, escono in tempo. Se la stanza brucia senza preavviso hai un giorno per cercarle di persona o mandare una squadra; ogni tanto ci pensa chi vuole loro bene.", "Three people work nights where a fire may break out: Otis at the radio, Ruth at the paper, Iris at the lab. Alert the volunteers and they get out in time. If the room burns without warning you have one day to search in person or send a crew; now and then someone who loves them goes instead."),
         T("Chi resta attraversa il lutto: prima il silenzio, poi forse un colpevole, infine il progetto ripreso. Nella casa vuota c’è un oggetto con il segreto di qualcun altro. Puoi portarlo a chi aspetta, o venderlo allo Star.", "Those left behind grieve: first silence, then perhaps someone to blame, finally back to the project. In the empty house lies an object with someone else’s secret. You can bring it to whoever is waiting, or sell it to the Star."),
         T("KBUG annuncia il tempo di mattina, pomeriggio e sera. Polvere e temporali ritardano le partenze di lavoro. Ogni persona accumula tensione, coraggio e cuore: chi è troppo teso rinuncia ai viaggi, chi ha coraggio soccorre, chi ha cuore telefona.", "KBUG announces the weather for morning, afternoon and evening. Dust and storms delay work trips. Everyone builds up tension, courage and heart: the tense cancel trips, the brave go to the rescue, the warm-hearted call."),
         T("Da chi hai già visitato si può tornare. Resta ad ascoltare per sciogliere la tensione. Le stanze cambiano con quello che succede: valigie pronte, cenere, un nastro nero, una tacca per ogni sera.", "You can return to anyone you have visited. Stay and listen to ease the tension. The rooms change with events: packed bags, ash, a black ribbon, a notch for every evening."),
         T("Dalla carta, o durante una visita, scegli di uscire dopo le 21. Il centralino dice chi si incontra e quando. Se segui qualcuno prima che parta, origli al sicuro; se arrivi dopo, una volta su quattro ti vedono. Poi decidi: taci, o racconti tutto allo Star, che avvisa la ronda.", "On the map, or during a visit, choose to go out after 21:00. The operator tells you who meets and when. Follow someone before they leave and you listen in safely; arrive later and one time in four they see you. Then decide: keep quiet, or tell the Star, which alerts the watch."),
         T("L’auto consuma benzina: 8 tacche, da riempire con una tanica o un ricambio. A piedi è gratis, ma lento, e in un vicolo ci sono le formiche. Dalle 22:40 perdi 30 minuti la mattina dopo, dalle 23:30 un’ora.", "The car burns gas: 8 notches, refilled with a can or a part. Walking is free but slow, and one alley has ants in it. From 22:40 you lose 30 minutes the next morning, from 23:30 an hour.")
       }) y = medio_.paragrafo(t, 24, y, 912, r, CREMA) + 8;
  y += 6;
  int i = 0;
  for (const auto& [k, d] : std::initializer_list<std::pair<const char*, const char*>>{
         {T("{Frecce}, {Invio}", "{Arrows}, {Enter}"), T("scegli ed esegui", "choose and confirm")}, {T("{Spazio}", "{Space}"), T("aspetta dieci minuti", "wait ten minutes")}, {"{J}", T("taccuino notturno", "night notebook")}, {"{H}", T("guarda la strada", "watch the street")}}) {
    medio_.scrivi(t, 24 + i % 2 * 460, y, k, AMBRA); medio_.scrivi(t, 184 + i % 2 * 460, y, d, CREMA);
    if (i++ % 2) y += 20;
  }
}
