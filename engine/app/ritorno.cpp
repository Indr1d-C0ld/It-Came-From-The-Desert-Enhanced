// La strada del ritorno vista da Gioco: si parte dal furgone, si raggiunge il contatto rimasto fuori, lo si riporta indietro.
// Ognuno dei cinque ha il suo guaio, il suo modo di aiutare e la sua firma sul sedile, che resta fra una partita e l'altra.
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>

#include "app/gioco.hpp"

using namespace nucleo;
using namespace grafica;

namespace {
std::string n(long v) { return std::to_string(v); }
std::size_t u(int i) { return static_cast<std::size_t>(i); }
constexpr int BATTITO = 8;                                        // passi di gioco per ogni passo del Doc, in tempo reale
struct Rimasto { const char *nome, *guaio_it, *guaio_en, *dono_it, *dono_en, *vista_it, *vista_en, *bene_it, *bene_en, *male_it, *male_en; };
constexpr std::array<Rimasto, 5> RIMASTI{{
    {"Dusty", "Il furgone di KBUG ha l’antenna tranciata. Dusty trasmette ancora, a bassa voce, dal sedile di dietro.", "The KBUG van lost its antenna. Dusty is still on the air, whispering from the back seat.",
     "Quando la raggiungi, la portante della radio stordisce le formiche per cinque passi.", "Once you reach Dusty, the radio carrier stuns the ants for five steps.",
     "«Alzo la portante. Non sentiranno altro. Corri!»", "“Carrier’s up. They can’t hear a thing. Run!”",
     "«Siamo di nuovo in onda. Titolo di stasera: il Doc guida malissimo.»", "“We’re back on the air. Tonight’s headline: Doc is a terrible driver.”",
     "Sulla frequenza di KBUG resta solo un fruscio. Poi qualcuno, lontano, riprende a parlare.", "Only static on the KBUG frequency. Then, far away, someone starts talking again."},
    {"Louie", "Il biplano ha una ruota nella sabbia. Louie ha giurato di non lasciarlo alle formiche.", "The biplane has a wheel in the sand. Louie swore not to leave it to the ants.",
     "Quando lo raggiungi, ti passa un razzo in più dal cruscotto dell’aereo.", "Once you reach Louie, you get an extra flare from the plane’s dashboard.",
     "«Nel cruscotto c’era un razzo del ’44. Se funziona, bene. Se no, corri.»", "“There was a ’44 flare in the dash. If it works, great. If not, run.”",
     "«Domani torno a prendere l’aereo. Tu porta il caffè.»", "“Tomorrow I’m coming back for the plane. You bring coffee.”",
     "All’alba la ruota è ancora nella sabbia. Louie arriva a piedi, con l’elica sottobraccio.", "At dawn the wheel is still in the sand. Louie walks in, propeller under one arm."},
    {"Ken", "La volante è ferma di traverso, coi lampeggianti accesi. Ken tiene indietro lo sciame con una sedia pieghevole.", "The patrol car sits sideways, lights flashing. Ken is holding the swarm back with a folding chair.",
     "Quando lo raggiungi, ti copre le spalle: il primo morso non conta.", "Once you reach Ken, your back is covered: the first bite doesn’t count.",
     "«Stai davanti, Doc. La prima che si avvicina è mia.»", "“You take point, Doc. The first one that gets close is mine.”",
     "«Verbale: due persone, un furgone, nessuna multa. Per stavolta.»", "“For the record: two people, one truck, no ticket. This time.”",
     "I lampeggianti girano ancora sulla strada vuota. Ken rientra a mezzanotte, senza cappello.", "The lights still turn on the empty road. Ken gets back at midnight, without the hat."},
    {"Biff", "Biff è tornato per il generatore. Adesso ci è salito sopra e fa segnali con una torcia.", "Biff went back for the generator. Now he’s standing on it, signaling with a flashlight.",
     "Quando lo raggiungi, accende i fari: le formiche perdono la pista e vedono la metà.", "Once you reach Biff, the lights come on: the ants lose your trail and see half as far.",
     "«Chiudi gli occhi, Doc. Tre, due, uno, luce!»", "“Shut your eyes, Doc. Three, two, one, light!”",
     "«Il generatore pesa troppo. Però ho preso la torcia buona.»", "“The generator was too heavy. But I got the good flashlight.”",
     "Il generatore continua a girare da solo fino a notte fonda. Biff segue la sua luce e torna a casa.", "The generator runs on alone deep into the night. Biff follows its light home."},
    {"Wells", "Le casse dei campioni non entravano in macchina. Wells è rimasto a fare la guardia al barattolo che pulsa.", "The sample crates didn’t fit in the car. Wells stayed behind to guard the jar that beats.",
     "Quando lo raggiungi, rompe una fiala di feromone che le attira per dieci passi. I razzi durano di più.", "Once you reach Wells, a pheromone vial breaks open and draws them for ten steps. Your flares last longer too.",
     "«Feromone d’allarme. Non respirare e non fare domande.»", "“Alarm pheromone. Don’t breathe and don’t ask.”",
     "«Il campione è rimasto calmo per tutto il viaggio. Il mio polso, no.»", "“The specimen stayed calm the whole way. My pulse didn’t.”",
     "Le casse sono vuote, il barattolo no. Wells rientra a piedi e non vuole parlarne.", "The crates are empty, the jar is not. Wells walks back and won’t talk about it."},
}};
}  // namespace

// ---- Entrata e uscita ----------------------------------------------------------------------------------------------

Soccorso Gioco::chiamata() const {                                // seme e contatto vengono dalla pellicola e dal giorno
  const Stato& s = c_.stato();
  const Breccia& b = *c_.incursione();
  return Soccorso((s.seme + static_cast<std::uint32_t>(s.giorno) * 7919u) % 1000000u, b.zona, b.chi);
}

void Gioco::entra_ritorno(bool libero) {
  if (!libero && !c_.soccorso()) return;
  libera_ = libero; pausa_ = album_aperto_ = false; vista_ = Vista::scena; scelta_ = 0; rientro_ = 0; a_tempo_ = false; via_.clear(); meta_ritorno_.reset(); tenuti_.clear();
  if (!libero) { suoni_.push_back("suono/elbell"); return; }
  ++libere_;
  const int s = static_cast<int>((c_.stato().seme * 1664525u + static_cast<std::uint32_t>(libere_) * 977u) % 1000000u);
  scelte_ritorno_ = {s % 3, s % 5, 4, Valle::giorno, 0, s};
  prepara_ritorno();
}

void Gioco::prepara_ritorno() {
  const auto& q = scelte_ritorno_;
  soccorso_.emplace(static_cast<std::uint32_t>(q[5]), q[0], q[1], q[2]);
  pista_.riparti(*soccorso_);
}

void Gioco::parti_ritorno(bool a_tempo) {
  if (!libera_) { soccorso_.emplace(chiamata()); pista_.riparti(*soccorso_); }
  a_tempo_ = a_tempo; rientro_ = 1; mancano_ = BATTITO * 3; scelta_ = 0; guida_ritorno_ = false; via_.clear(); meta_ritorno_.reset(); detto_t_ = 0; tenuti_.clear();
  suoni_.push_back("suono/click");
}

void Gioco::lascia_ritorno(int esito) {
  if (esito && soccorso_ && rientro_ == 1) segna_firme();          // anche chi rinuncia finisce nel registro
  soccorso_.reset(); rientro_ = -1; pausa_ = album_aperto_ = false; scelta_ = 0; via_.clear(); meta_ritorno_.reset(); tenuti_.clear();
  if (!std::exchange(libera_, false) && esito) scegli(esito);
}

// ---- Le firme sul sedile -------------------------------------------------------------------------------------------

void Gioco::segna_firme() {
  const Stato_soccorso& s = soccorso_->stato();
  Firma& f = firme_[u(soccorso_->chi())];
  ++f.uscite; f.razzi += static_cast<int>(soccorso_->cronaca().lanci.size()); f.ferite += static_cast<int>(soccorso_->cronaca().ferite.size());
  if (s.esito == SOCCORSO_RIUSCITO) { ++f.salvi; f.illesi += s.salute == 3; if (!f.record || s.turno < f.record) f.record = s.turno; }
  if (file_.empty()) return;
  const std::string nuovo = file_ + ".firme.nuovo";
  {
    std::ofstream o(nuovo);
    o << "firme57 1\n";
    for (const Firma& q : firme_) o << q.uscite << ' ' << q.salvi << ' ' << q.illesi << ' ' << q.record << ' ' << q.razzi << ' ' << q.ferite << '\n';
    if (!o.flush()) return;
  }
  std::error_code e;
  std::filesystem::rename(nuovo, file_ + ".firme", e);
}

void Gioco::leggi_firme() {
  if (file_.empty()) return;
  std::ifstream f(file_ + ".firme");
  std::string firma; int versione = 0;
  if (!(f >> firma >> versione) || firma != "firme57" || versione != 1) return;
  std::array<Firma, 5> lette;
  for (Firma& q : lette) for (int* v : {&q.uscite, &q.salvi, &q.illesi, &q.record, &q.razzi, &q.ferite}) if (!(f >> *v) || *v < 0 || *v > 100000000) return;
  firme_ = lette;
}

// ---- La corsa ------------------------------------------------------------------------------------------------------

bool Gioco::ordina_ritorno(int o) {
  if (rientro_ != 1 || pausa_ || soccorso_->stato().esito) return false;
  pista_.affretta();
  if (!soccorso_->posso(o)) { suoni_.push_back("suono/tick"); return false; }
  const Stato_soccorso prima = soccorso_->stato();
  soccorso_->ordina(o);
  const Stato_soccorso& s = soccorso_->stato();
  pista_.ordine(prima, *soccorso_, a_tempo_ ? BATTITO : Pista::DURATA);
  mancano_ = BATTITO;
  if (!via_.empty() && via_.front() == o) via_.erase(via_.begin()); else via_.clear();
  if (o == Soccorso::RAZZO) suoni_.push_back("suono/wooosh");
  if (s.insieme && !prima.insieme) { detto_t_ = 110; suoni_.push_back("suono/elbell"); meta_ritorno_.reset(); }
  if (s.salute < prima.salute || (prima.copertura && !s.copertura)) { suoni_.push_back(s.salute < prima.salute ? "suono/hurt1" : "suono/met"); meta_ritorno_.reset(); }
  for (int i = 0; i < s.quante; ++i) if (s.formiche[u(i)].aggancio && !prima.formiche[u(i)].aggancio) { suoni_.push_back("suono/ants"); break; }
  return true;
}

// Chi clicca indica un posto: il Doc ci va da solo, un passo alla volta, e si ferma se il prossimo fa male
int Gioco::verso_ritorno() const {
  if (!meta_ritorno_) return -1;
  const Posto p = soccorso_->stato().doc;
  const int x = meta_ritorno_->x - p.x, y = meta_ritorno_->y - p.y;
  const int a = std::abs(x) >= 6 ? (x > 0 ? 1 : 3) : -1, b = std::abs(y) >= 6 ? (y > 0 ? 2 : 0) : -1;
  const int primo = std::abs(x) >= std::abs(y) ? a : b, secondo = primo == a ? b : a;
  for (const int o : {primo, secondo}) if (o >= 0 && soccorso_->posso(o) && !soccorso_->rischio(o)) return o;
  return -1;
}

void Gioco::passo_ritorno() {
  if (rientro_ == 0 && !libera_) { scena_.passo(quadro()); return; }
  if (pausa_ || album_aperto_) return;
  if (detto_t_) --detto_t_;
  pista_.passo(suoni_);
  ++tempo_libero_;
  if (rientro_ == 1 && !pista_.occupato()) {
    if (const int e = soccorso_->stato().esito) {
      segna_firme(); rientro_ = 2; pista_.chiudi(e == SOCCORSO_RIUSCITO);
      suoni_.push_back(e == SOCCORSO_RIUSCITO ? "suono/elbell" : "suono/ants");
      return;
    }
    if (guida_ritorno_ && via_.empty() && (!a_tempo_ || soccorso_->stato().turno % 3 == 0)) via_ = soccorso_->piano();
    if (a_tempo_) {                                               // in tempo reale chi non cammina resta fermo, e loro no
      if (--mancano_ > 0) return;
      const int v = !tenuti_.empty() ? tenuti_.back() : verso_ritorno();
      if (v < 0) meta_ritorno_.reset();
      ordina_ritorno(v >= 0 && soccorso_->posso(v) ? v : int{Soccorso::FERMO});
    } else if (!tenuti_.empty() && ++tenuto_t_ > 9) {             // il tasto tenuto continua a camminare, ma non addosso a una formica
      if (const int v = tenuti_.back(); soccorso_->posso(v) && !soccorso_->rischio(v)) ordina_ritorno(v);
    } else if (meta_ritorno_) {
      if (const int v = verso_ritorno(); v >= 0) ordina_ritorno(v); else meta_ritorno_.reset();
    }
  } else if (rientro_ == 1 && a_tempo_) mancano_ = 1;
  else if (rientro_ == 2 && pista_.chiuso()) { rientro_ = 3; scelta_ = 0; }
}

std::vector<Gioco::Voce> Gioco::voci_ritorno() {
  std::vector<Voce> v;
  const auto metti = [&](std::string s, std::function<void()> f, Colore c = CREMA) { v.push_back({std::move(s), "", std::move(f), c}); };
  const auto altra = [this] { scelte_ritorno_[5] = static_cast<int>((static_cast<std::uint32_t>(scelte_ritorno_[5]) * 1664525u + 1013u) % 1000000u); prepara_ritorno(); };
  if (rientro_ == 0) {
    if (libera_) {
      auto& q = scelte_ritorno_;
      const auto gira = [this](std::size_t k, int modulo, int da = 0) { return [this, k, modulo, da] { scelte_ritorno_[k] = da + (scelte_ritorno_[k] - da + 1) % modulo; prepara_ritorno(); suoni_.push_back("suono/click"); }; };
      metti(T("Zona: ", "Area: ") + area(q[0]), gira(0, 3));
      metti(std::string(T("Da salvare: ", "To rescue: ")) + RIMASTI[u(q[1])].nome, gira(1, 5));
      metti(T("Formiche: ", "Ants: ") + n(q[2]), gira(2, 5, 2));
      metti(std::string(T("Ora: ", "Time: ")) + std::array{T("alba", "dawn"), T("giorno", "day"), T("tramonto", "sunset"), T("notte, con la torcia", "night, with a flashlight")}[u(q[3])], gira(3, 4));
      metti(std::string(T("Tempo: ", "Weather: ")) + (q[4] ? T("tempesta di sabbia", "sandstorm") : T("sereno", "clear")), gira(4, 2));
      metti(T("Altra pellicola: ", "Another reel: ") + n(q[5]), [this, altra] { altra(); suoni_.push_back("suono/click"); });
    }
    metti(T("Parti · a passi: loro si muovono quando ti muovi tu", "Go · step by step: they move when you do"), [this] { parti_ritorno(false); }, AMBRA);
    metti(T("Parti · in tempo reale: tieni premute le frecce", "Go · real time: hold the arrow keys"), [this] { parti_ritorno(true); }, AMBRA);
    metti(libera_ ? T("Indietro", "Back") : T("Torna al distretto", "Back to the district"), [this] { lascia_ritorno(0); });
    return v;
  }
  if (rientro_ == 3) {
    if (libera_) {
      metti(T("Rifai la stessa strada", "Retry the same road"), [this] { prepara_ritorno(); parti_ritorno(a_tempo_); });
      metti(T("Altro soccorso", "Another rescue"), [this, altra] { rientro_ = 0; scelta_ = 0; altra(); });
      metti(T("Torna al gioco", "Return to the game"), [this] { lascia_ritorno(0); });
    } else metti(T("Torna alla campagna", "Return to campaign"), [this] { lascia_ritorno(soccorso_->stato().esito); });
    return v;
  }
  metti(T("Riprendi", "Resume"), [this] { pausa_ = false; });
  metti(T("Impostazioni", "Settings"), [this] { apri_impostazioni(); });
  if (!libera_) {
    metti(T("Salva", "Save"), [this] { avvisa(salva() ? T("Soccorso salvato", "Rescue saved") : T("Salvataggio non riuscito", "Could not save")); });
    metti(T("Carica", "Load"), [this] { avvisa(carica() ? T("Partita caricata", "Game loaded") : T("Nessuna partita valida", "No valid save")); });
  }
  metti(T("Le firme sul sedile", "Signatures on the seat"), [this] { album_aperto_ = true; pausa_ = false; });
  metti("Italiano / English", [this] { opzione(Impostazioni::lingua, t_.italiano); });
  if (libera_) metti(T("Lascia il soccorso", "Leave the rescue"), [this] { lascia_ritorno(0); });
  else if (soccorso_->registro().empty()) metti(T("Torna al distretto", "Back to the district"), [this] { lascia_ritorno(0); });
  else metti(T("Rinuncia: stasera il distretto perde 1", "Give up: the district loses 1 tonight"), [this] { lascia_ritorno(SOCCORSO_PERSO); }, ROSSO);
  return v;
}

void Gioco::premi_ritorno(Tasto k) {
  if (album_aperto_) { if (k == Tasto::esc || k == Tasto::pausa || k == Tasto::invio || k == Tasto::spazio || k == Tasto::taccuino) album_aperto_ = false; return; }
  if (rientro_ == 0 || rientro_ == 3 || pausa_) {
    if (pausa_ && (k == Tasto::esc || k == Tasto::pausa)) { pausa_ = false; return; }
    if (k == Tasto::taccuino) { album_aperto_ = true; return; }
    const auto v = voci_ritorno();
    const int m = static_cast<int>(v.size());
    scelta_ = std::clamp(scelta_, 0, m - 1);
    if (k == Tasto::giu) scelta_ = (scelta_ + 1) % m;
    if (k == Tasto::su) scelta_ = (scelta_ + m - 1) % m;
    const int i = rientro_ == 0 && k == Tasto::esc ? m - 1 : k == Tasto::invio ? scelta_ : k >= Tasto::n1 && k <= Tasto::n9 ? static_cast<int>(k) - static_cast<int>(Tasto::n1) : -1;
    if (i >= 0 && i < m) { const auto f = v[u(i)].fai; f(); }
    return;
  }
  if (rientro_ == 2) { if (k == Tasto::invio || k == Tasto::spazio || k == Tasto::esc) { rientro_ = 3; scelta_ = 0; } return; }
  const int v = k == Tasto::su ? 0 : k == Tasto::destra ? 1 : k == Tasto::giu ? 2 : k == Tasto::sinistra ? 3 : -1;
  if (v >= 0) { meta_ritorno_.reset(); tenuto_t_ = 0; if (!a_tempo_) ordina_ritorno(v); return; }                    // in tempo reale contano i tasti tenuti
  switch (k) {
    case Tasto::spazio: case Tasto::invio: case Tasto::getto: ordina_ritorno(Soccorso::RAZZO); break;
    case Tasto::usa: if (!a_tempo_) ordina_ritorno(Soccorso::FERMO); break;
    case Tasto::guida: guida_ritorno_ = !guida_ritorno_; via_.clear(); break;
    case Tasto::segnale: a_tempo_ = !a_tempo_; mancano_ = BATTITO * 2; meta_ritorno_.reset(); tenuti_.clear(); break;
    case Tasto::taccuino: album_aperto_ = true; break;
    case Tasto::esc: case Tasto::pausa: pausa_ = true; scelta_ = 0; tenuti_.clear(); break;
    case Tasto::salva: if (!libera_) avvisa(salva() ? T("Soccorso salvato", "Rescue saved") : T("Salvataggio non riuscito", "Could not save")); break;
    case Tasto::carica: avvisa(carica() ? T("Partita caricata", "Game loaded") : T("Nessuna partita valida", "No valid save")); break;
    default: break;
  }
}

void Gioco::clic_ritorno(int px, int py) {
  if (album_aperto_) { album_aperto_ = false; return; }
  if (rientro_ == 2) { rientro_ = 3; scelta_ = 0; return; }
  if (rientro_ != 1 || pausa_ || py < Pista::Y0 || py >= Pista::Y1) return;
  const Posto q = pista_.punto(px, py);
  const auto maglia = [](int v, int da, int a) { return std::clamp(da + (v - da + 6) / 12 * 12, da, a); };
  meta_ritorno_ = Posto{maglia(q.x, Soccorso::X0, Soccorso::X1), maglia(q.y, Soccorso::Y0, Soccorso::Y1)};
}

// ---- Disegno -------------------------------------------------------------------------------------------------------

void Gioco::disegna_firme(Tela& t) {
  t.rettangolo(0, 0, LARGO, ALTO, NOTTE);
  grande_.scrivi(t, 24, 12, T("Le firme sul sedile", "Signatures on the seat"), AMBRA);
  Firma tot;
  for (const Firma& f : firme_) { tot.uscite += f.uscite; tot.salvi += f.salvi; tot.illesi += f.illesi; }
  medio_.a_destra(t, LARGO - 24, 18, T("Uscite ", "Runs ") + n(tot.uscite) + T(" · ritorni a casa ", " · brought home ") + n(tot.salvi) + T(" · senza un graffio ", " · unscathed ") + n(tot.illesi), CREMA);
  for (int i = 0; i < 5; ++i) {
    const int y = 52 + i * 88;
    const Firma& f = firme_[u(i)];
    const Rimasto& r = RIMASTI[u(i)];
    t.rettangolo(24, y, 912, 82, TASTO); t.cornice(24, y, 912, 82, f.illesi ? AMBRA : BORDO);
    scena_.ritratto(t, 32, y + 6, i);
    grande_.scrivi(t, 124, y + 5, r.nome, f.salvi ? AMBRA : SPENTO);
    piccolo_.paragrafo(t, 124, y + 33, 420, T(r.dono_it, r.dono_en), f.salvi ? CREMA : SPENTO, 3);
    const std::array<std::pair<const char*, std::string>, 6> dati{{{T("Uscite", "Runs"), n(f.uscite)}, {T("Ritorni a casa", "Brought home"), n(f.salvi)}, {T("Senza un graffio", "Unscathed"), n(f.illesi)}, {T("Via più corta", "Shortest trip"), f.record ? n(f.record) + T(" passi", " steps") : "–"}, {T("Razzi sparati", "Flares fired"), n(f.razzi)}, {T("Morsi presi", "Bites taken"), n(f.ferite)}}};
    for (std::size_t k = 0; k < dati.size(); ++k) {
      const int x = 566 + static_cast<int>(k % 2) * 186, ry = y + 9 + static_cast<int>(k / 2) * 23;
      piccolo_.scrivi(t, x, ry, dati[k].first, SPENTO); piccolo_.a_destra(t, x + 172, ry, dati[k].second, f.uscite ? CREMA : SPENTO);
    }
  }
  medio_.scrivi(t, 24, 502, T("Contano anche i soccorsi liberi. {J} o {Esc} per chiudere.", "Free rescues count too. {J} or {Esc} to close."), SPENTO);
}

std::pair<std::string, Colore> Gioco::avviso_ritorno() const {
  const Stato_soccorso& s = soccorso_->stato();
  const Rimasto& r = RIMASTI[u(soccorso_->chi())];
  if (rientro_ >= 2) return s.esito == SOCCORSO_RIUSCITO ? std::pair{std::string(T(r.bene_it, r.bene_en)), Colore{VERDE}} : std::pair{std::string(T(r.male_it, r.male_en)), Colore{ROSSO}};
  if (detto_t_) return {std::string(r.nome) + ": " + T(r.vista_it, r.vista_en), ACQUA};
  const int resta = Soccorso::PASSI - s.turno, casa = (std::abs(s.doc.x - s.base.x) + std::abs(s.doc.y - s.base.y)) / 12, la = (std::abs(s.doc.x - s.amico.x) + std::abs(s.doc.y - s.amico.y)) / 12, serve = s.insieme ? casa : la + (std::abs(s.amico.x - s.base.x) + std::abs(s.amico.y - s.base.y)) / 12;
  const auto passi = [&](int v) { return n(v) + (v == 1 ? T(" passo", " step") : T(" passi", " steps")); };
  if (resta < serve + 8) return {T("Il buio arriva fra ", "Dark falls in ") + passi(resta) + (resta < serve ? T(", e ormai non bastano.", ", and that’s no longer enough.") : T(". Te ne servono almeno ", ". You need at least ") + n(serve) + "."), ROSSO};
  const auto dietro = std::count_if(s.formiche.begin(), s.formiche.begin() + s.quante, [](const Inseguitrice& a) { return a.aggancio; });
  const std::string dove = s.insieme ? T("Il furgone è a ", "The truck is ") + passi(casa) + T(". ", " away. ") : std::string(r.nome) + T(" è a ", " is ") + passi(la) + T(". ", " away. ");
  if (s.storditi) return {dove + T("Sono stordite: muoviti.", "They’re stunned: move."), VERDE};
  if (s.dura) return {dove + T("Seguono il razzo ancora per ", "They’ll follow the flare for another ") + passi(s.dura) + ".", VERDE};
  if (!dietro) return {dove + T("Nessuna ti ha ancora visto.", "None of them has seen you yet."), CREMA};
  return {dove + (dietro == 1 ? std::string(T("Una formica ti segue.", "One ant is after you.")) : n(dietro) + T(" formiche ti seguono.", " ants are after you.")) + (s.scudo ? T(" Ancora un attimo di respiro.", " A moment’s breathing space.") : ""), AMBRA};
}

void Gioco::disegna_ritorno(Tela& t, Tavolozza& p, float frazione) {
  if (album_aperto_) { disegna_firme(t); return; }
  const auto voci = voci_ritorno();
  if (rientro_ == 0 && !libera_) {
    const Breccia& b = *c_.incursione();
    const Rimasto& r = RIMASTI[u(b.chi)];
    scena_.disegna(t, quadro());
    scena_.velo(t, 0, 28); t.rettangolo(0, 27, LARGO, 1, AMBRA);
    medio_.scrivi(t, 12, 5, T("La strada del ritorno", "The Road Back"), AMBRA);
    medio_.a_destra(t, LARGO - 12, 5, area(b.zona), SPENTO);
    scena_.velo(t, 330, ALTO - 330); t.rettangolo(0, 330, LARGO, 1, AMBRA);
    scena_.ritratto(t, 16, 340, b.chi);
    int y = medio_.paragrafo(t, 108, 338, LARGO - 124, T("Uno sciame ha superato la prima linea. ", "A swarm broke through the first line. ") + std::string(T(r.guaio_it, r.guaio_en)), CREMA, 2) + 3;
    y = medio_.paragrafo(t, 108, y, LARGO - 124, T(r.dono_it, r.dono_en), ACQUA, 2) + 3;
    medio_.paragrafo(t, 108, y, LARGO - 124, T("Riesci: fiducia +1 e il distretto è salvo. Fallisci: stasera −1. Non costa turni.", "Succeed: trust +1 and the district is safe. Fail: −1 tonight. Takes no time."), SPENTO, 1);
    scelta_ = std::clamp(scelta_, 0, static_cast<int>(voci.size()) - 1);
    for (int i = 0; i < static_cast<int>(voci.size()); ++i) bottone(t, 16, 432 + i * 35, LARGO - 32, 30, voci[u(i)], i, true);
    return;
  }
  const Stato_soccorso& s = soccorso_->stato();
  const int ora = libera_ ? scelte_ritorno_[3] : Valle::giorno;
  valle_.colori(p, ora);
  const bool fermo = rientro_ == 1 && !pausa_;
  pista_.disegna(t, *soccorso_, fermo && guida_ritorno_ ? via_ : std::vector<int>{}, fermo && !a_tempo_, {ora, libera_ ? ora == Valle::tramonto : c_.stato().ora == 15, libera_ ? scelte_ritorno_[4] != 0 : c_.stato().turno().tempesta != 0}, pausa_ ? 0 : frazione);

  t.rettangolo(0, 0, LARGO, 28, NOTTE); t.rettangolo(0, 27, LARGO, 1, AMBRA);
  t.rettangolo(0, Pista::Y1, LARGO, ALTO - Pista::Y1, NOTTE); t.rettangolo(0, Pista::Y1, LARGO, 1, AMBRA);
  int px = medio_.scrivi(t, 12, 5, T("La strada del ritorno", "The Road Back"), AMBRA) + 16;
  px = medio_.scrivi(t, px, 5, area(s.zona), CREMA) + 16;
  constexpr std::array<int, 9> CUORE{0x0c6, 0x1ef, 0x1ff, 0x1ff, 0x1ff, 0x0fe, 0x07c, 0x038, 0x010};
  for (int k = 0; k < 3; ++k) for (int j = 0; j < 9; ++j) for (int i = 0; i < 9; ++i) if (CUORE[u(j)] >> (8 - i) & 1) t.pixel(px + k * 13 + i, 9 + j, k < s.salute ? ROSSO : BORDO);
  if (s.copertura) t.cornice(px - 3, 5, 44, 17, ACQUA);
  px += 56;
  for (int k = 0; k < std::max(2, s.razzi); ++k) { const Colore c = k < s.razzi ? AMBRA : BORDO; t.rettangolo(px + k * 11, 9, 5, 3, k < s.razzi ? static_cast<Colore>(BIANCO) : c); t.rettangolo(px + k * 11, 12, 5, 8, c); }
  px += std::max(2, s.razzi) * 11 + 14;
  const int resta = Soccorso::PASSI - s.turno;
  px = medio_.scrivi(t, px, 5, T("Passi ", "Steps ") + n(resta), resta < 20 ? ROSSO : CREMA) + 10;
  t.rettangolo(px, 10, 162, 8, TASTO); t.rettangolo(px + 1, 11, resta * 2, 6, resta < 20 ? ROSSO : VERDE);
  medio_.a_destra(t, LARGO - 12, 5, avviso_t_ ? avviso_ : libera_ ? T("Soccorso libero", "Free rescue") : T("Giorno ", "Day ") + n(c_.stato().giorno + 1) + "  " + (c_.stato().ora == 9 ? "09:00" : "15:00"), SPENTO);

  const std::array<std::string, 6> ordini{T("{↑} Nord", "{↑} North"), T("{→} Est", "{→} East"), T("{↓} Sud", "{↓} South"), T("{←} Ovest", "{←} West"), T("{Spazio} Razzo", "{Space} Flare"), T("{E} Aspetta", "{E} Wait")};
  for (int o = 0, bx = 8; o < 6; ++o) {
    const int w = o < 4 ? 112 : 168;
    const bool si = fermo && soccorso_->posso(o), male = si && !a_tempo_ && o < 4 && soccorso_->rischio(o);
    t.rettangolo(bx, 462, w - 4, 26, si && o == provato_ ? TASTO_VIVO : TASTO);
    t.cornice(bx, 462, w - 4, 26, si && guida_ritorno_ && !via_.empty() && via_.front() == o ? ACQUA : male ? ROSSO : BORDO);
    medio_.scrivi(t, bx + 8, 467, ordini[u(o)], !si ? SPENTO : male ? ROSSO : o == 4 ? AMBRA : CREMA);
    if (o == 4) medio_.a_destra(t, bx + w - 12, 467, "×" + n(s.razzi), SPENTO);
    if (rientro_ == 1) zone_.push_back({bx, 462, w - 4, 26, [this, o] { meta_ritorno_.reset(); ordina_ritorno(o); }, 100 + o});
    bx += w;
  }
  const auto tasto = [&](int i, std::string nome, Tasto k, Colore c) { bottone(t, 8 + i * 196, 491, 192, 24, {std::move(nome), "", [this, k] { premi_ritorno(k); }, c}, -1, false); };
  tasto(0, std::string("{G} ") + T("Via sicura", "Safe path"), Tasto::guida, guida_ritorno_ ? ACQUA : CREMA);
  tasto(1, std::string("{R} ") + (a_tempo_ ? T("Tempo reale", "Real time") : T("A passi", "Step by step")), Tasto::segnale, a_tempo_ ? ACQUA : CREMA);
  tasto(2, std::string("{J} ") + T("Firme", "Signatures"), Tasto::taccuino, CREMA);
  tasto(3, std::string("{P} ") + T("Pausa", "Pause"), Tasto::pausa, CREMA);
  pista_.radar(t, *soccorso_, 820, 459);
  const auto [avviso, tinta] = avviso_ritorno();
  medio_.paragrafo(t, 12, 519, 800, avviso, tinta, 1);

  if (rientro_ == 0) {
    zone_.clear();
    const int W = 540, X = 350, H = 58 + static_cast<int>(voci.size()) * 34, Y = Pista::Y0 + (Pista::Y1 - Pista::Y0 - H) / 2;
    t.rettangolo(X, Y, W, H, NOTTE); t.cornice(X, Y, W, H, AMBRA);
    grande_.scrivi(t, X + 18, Y + 10, T("Soccorso libero", "Free rescue"), AMBRA);
    scelta_ = std::clamp(scelta_, 0, static_cast<int>(voci.size()) - 1);
    for (int i = 0; i < static_cast<int>(voci.size()); ++i) bottone(t, X + 18, Y + 46 + i * 34, W - 36, 29, voci[u(i)], i, true);
    const Rimasto& r = RIMASTI[u(scelte_ritorno_[1])];
    const int BY = 118;                                           // a sinistra chi si va a prendere
    t.rettangolo(24, BY, 308, 236, NOTTE); t.cornice(24, BY, 308, 236, BORDO);
    t.rettangolo(36, BY + 12, 78, 72, TASTO); t.cornice(36, BY + 12, 78, 72, BORDO);                 // i ritratti hanno i colori delle scene: qui si vede com'è da lassù
    pista_.persona(t, 75, static_cast<float>(BY + 48), static_cast<float>(tempo_libero_) * .03f, static_cast<float>(tempo_libero_) * .25f, scelte_ritorno_[1], 3);
    grande_.scrivi(t, 128, BY + 16, r.nome, AMBRA);
    medio_.scrivi(t, 128, BY + 48, T("Ritorni a casa: ", "Brought home: ") + n(firme_[u(scelte_ritorno_[1])].salvi), SPENTO);
    const int y = piccolo_.paragrafo(t, 36, BY + 94, 284, T(r.guaio_it, r.guaio_en), CREMA, 4) + 6;
    piccolo_.paragrafo(t, 36, y, 284, T(r.dono_it, r.dono_en), ACQUA, 4);
    return;
  }
  if (!pausa_ && rientro_ != 3) return;
  zone_.clear();
  const int W = 720, X = (LARGO - W) / 2, H = (rientro_ == 3 ? 294 : 92) + static_cast<int>(voci.size()) * 34, Y = Pista::Y0 + (Pista::Y1 - Pista::Y0 - H) / 2;
  t.rettangolo(X, Y, W, H, NOTTE); t.cornice(X, Y, W, H, AMBRA);
  int y = Y + 44;
  if (rientro_ == 3) {
    const Cronaca_soccorso& q = soccorso_->cronaca();
    const Rimasto& r = RIMASTI[u(soccorso_->chi())];
    const bool bene = s.esito == SOCCORSO_RIUSCITO;
    grande_.scrivi(t, X + 20, Y + 10, bene ? r.nome + std::string(s.salute == 3 ? T(" è a casa, senza un graffio", " is home without a scratch") : T(" è a casa", " is home")) : s.salute ? T("È calato il buio", "Darkness fell") : T("Lo sciame passa", "The swarm gets through"), bene ? VERDE : ROSSO);
    pista_.mappa(t, *soccorso_, X + W - 341, y + 2);
    piccolo_.scrivi(t, X + W - 341, y + 206, T("Andata in ambra, ritorno in verde", "Outward in amber, return in green"), SPENTO);
    const int largo = W - 382;
    int ry = medio_.paragrafo(t, X + 20, y, largo, libera_ ? (bene ? T("Un’altra firma sul sedile.", "One more signature on the seat.") : T("Il sedile resta vuoto.", "The seat stays empty.")) : bene ? T("Fiducia +1. Lo sciame non passa.", "Trust +1. The swarm is stopped.") : T("Stasera il distretto perde 1.", "The district loses 1 tonight."), bene ? AMBRA : CREMA, 2) + 6;
    const std::array<std::pair<const char*, std::string>, 7> dati{{{T("Passi", "Steps"), n(s.turno) + T(", minimo ", ", minimum ") + n(soccorso_->minimo())}, {T("Incontro al passo", "Met at step"), q.incontro < 0 ? "–" : n(q.incontro)}, {T("Passi con lo sciame alle spalle", "Steps with ants on your heels"), n(q.inseguito)}, {T("Volte che ti hanno visto", "Times spotted"), n(q.agganci)},
        {T("Formica più vicina", "Closest ant"), q.sfiorato > 900 ? "–" : n(q.sfiorato / 12) + T(",", ".") + n(q.sfiorato % 12 * 10 / 12) + T(" passi", " steps")}, {T("Razzi", "Flares"), n(static_cast<long>(q.lanci.size()))}, {T("Morsi", "Bites"), n(static_cast<long>(q.ferite.size()))}}};
    for (const auto& [nome, v] : dati) { medio_.scrivi(t, X + 20, ry, nome, SPENTO); medio_.a_destra(t, X + 20 + largo, ry, v, CREMA); ry += 19; }
    medio_.paragrafo(t, X + 20, ry + 5, largo, T(bene ? r.bene_it : r.male_it, bene ? r.bene_en : r.male_en), ACQUA, 3);
    y += 238;
  } else {
    grande_.scrivi(t, X + 20, Y + 10, T("Pausa", "Paused"), AMBRA);
    y = medio_.paragrafo(t, X + 20, y, W - 40, T("{Frecce} o clic per camminare, {Spazio} lascia un razzo che le attira per nove passi. Le frecce rosse intorno al Doc dicono dove verresti morso.", "{Arrows} or click to walk, {Space} drops a flare that draws them for nine steps. Red arrows around Doc show where you would be bitten."), CREMA, 2) + 6;
  }
  scelta_ = std::clamp(scelta_, 0, static_cast<int>(voci.size()) - 1);
  for (int i = 0; i < static_cast<int>(voci.size()); ++i) bottone(t, X + 20, y + i * 34, W - 40, 29, voci[u(i)], i, true);
}
