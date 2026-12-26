// Il fronte di sabbia visto da Gioco: si schierano i carri, si danno otto ordini, passa il convoglio, si legge il rapporto.
// I nove carri della Guardia hanno nome, equipaggio e un ruolino che resta fra una partita e l'altra.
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
constexpr int TEMPO = 175;                                        // sette secondi per un ordine, in tempo reale
struct Equipaggio { const char *it, *en, *capo, *chi_it, *chi_en; std::array<std::uint16_t, 9> stemma; };
constexpr std::array<Equipaggio, 9> CARRI{{
    {"Mietitrice", "Harvester", "Dolan", "Tre generazioni di contadini. Spara dove passerebbe l’aratro.", "Three generations of farmers. Shoots where the plow would go.", {0x010, 0x054, 0x038, 0x054, 0x038, 0x054, 0x038, 0x010, 0x010}},
    {"Vecchia Betsy", "Old Betsy", "Ruiz", "Ha fatto le Ardenne. Il portellone si chiude solo a calci.", "She fought in the Ardennes. The hatch only shuts with a kick.", {0x000, 0x0c6, 0x1ef, 0x1ff, 0x1ff, 0x0fe, 0x07c, 0x038, 0x010}},
    {"Mulo", "Mule", "Hobbs", "La retromarcia è rotta dal ’49. Nessuno l’ha mai segnalato.", "Reverse gear broken since ’49. Nobody ever reported it.", {0x000, 0x0c6, 0x0c6, 0x183, 0x183, 0x183, 0x1c7, 0x0c6, 0x000}},
    {"Miss Lizard Breath", "Miss Lizard Breath", "Kowalski", "Apriva la parata del 4 luglio. I nastri sono ancora sul cannone.", "She led the Fourth of July parade. The ribbons are still on the gun.", {0x010, 0x010, 0x038, 0x1ff, 0x0fe, 0x07c, 0x0fe, 0x0c6, 0x082}},
    {"Juke-box", "Jukebox", "Tate", "Radio fissa su KBUG. Tate carica a tempo di musica.", "Radio stuck on KBUG. Tate loads to the beat.", {0x01e, 0x03e, 0x032, 0x022, 0x022, 0x066, 0x0ee, 0x0cc, 0x000}},
    {"Sceriffo", "Sheriff", "Burke", "Una multa di Ken incorniciata accanto al periscopio.", "One of Ken’s speeding tickets, framed next to the periscope.", {0x010, 0x1ff, 0x1ff, 0x0fe, 0x0fe, 0x0fe, 0x07c, 0x038, 0x010}},
    {"Rubinetto", "Faucet", "Finch", "Perde olio dal ’46. Finch dice che è il suo modo di segnare il territorio.", "Leaking oil since ’46. Finch says it’s marking its territory.", {0x010, 0x010, 0x038, 0x07c, 0x07c, 0x0fe, 0x0fe, 0x07c, 0x038}},
    {"Diga", "Dam", "Moreau", "Corazza rattoppata con lamiera della vecchia diga.", "Armor patched with sheet metal from the old dam.", {0x1ff, 0x111, 0x1ff, 0x145, 0x1ff, 0x111, 0x1ff, 0x145, 0x1ff}},
    {"Pozzo Nove", "Shaft Nine", "Novak", "Novak era minatore. Riconosce una galleria dal rumore dei cingoli.", "Novak was a miner. He can hear a tunnel under the treads.", {0x183, 0x0c6, 0x06c, 0x038, 0x038, 0x06c, 0x0c6, 0x183, 0x101}},
}};
void stemma(Tela& t, int x, int y, int quale, Colore c, int k = 2) { for (int j = 0; j < 9; ++j) for (int i = 0; i < 9; ++i) if (CARRI[u(quale)].stemma[u(j)] >> (8 - i) & 1) t.rettangolo(x + i * k, y + j * k, k, k, c); }
std::string romano(int v) { std::string r; for (const auto& [q, s] : {std::pair{10, "X"}, {9, "IX"}, {5, "V"}, {4, "IV"}, {1, "I"}}) while (v >= q) { r += s; v -= q; } return r; }
}  // namespace

std::string Gioco::nome_carro(int i, int prima) const {                       // chi viene perduto torna con un numero in più
  const int persi = ruolino_[u(i)].perduti - prima;
  return std::string(T(CARRI[u(i)].it, CARRI[u(i)].en)) + (persi && persi < 40 ? " " + romano(persi + 1) : "");
}

// ---- Entrata e uscita ----------------------------------------------------------------------------------------------

void Gioco::entra_fronte(bool libero) {
  if (!libero && !c_.convoglio()) return;
  libera_ = libero; pausa_ = album_aperto_ = false; vista_ = Vista::scena; scelta_ = 0; schiera_ = 0; suggerito_ = -1;
  if (!libero) { suoni_.push_back("suono/elbell"); return; }
  ++libere_;
  scelte_fronte_ = {static_cast<int>(c_.stato().seme % 3), 2, 0, Valle::giorno, static_cast<int>((c_.stato().seme * 1664525u + static_cast<std::uint32_t>(libere_) * 977u) % 1000000u)};
  prepara_fronte();
}

void Gioco::prepara_fronte() {
  const auto& q = scelte_fronte_;
  fronte_.emplace(static_cast<std::uint32_t>(q[4]), q[0], q[2] != 0, q[1]);
  campo_.riparti(fronte_->stato());
}

// Nella campagna il seme viene dalla pellicola e dal giorno, come nel prototipo
Fronte Gioco::battaglia() const {
  const Stato& s = c_.stato();
  return Fronte((s.seme + static_cast<std::uint32_t>(s.giorno) * 7919u) % 1000000u, s.turno().zona, s.turno().tempesta != 0, c_.jet());
}

void Gioco::schiera(bool a_tempo) {
  if (!libera_) { fronte_.emplace(battaglia()); campo_.riparti(fronte_->stato()); }
  a_tempo_ = a_tempo; schiera_ = 1; mancano_ = TEMPO; scelta_ = 0; fila_ = 1; dal_cielo_ = guida_fronte_ = false; suggerito_ = -1; provato_ = -1;
  al_meglio_ = fronte_->salvabili();
  suoni_.push_back("suono/click");
}

void Gioco::lascia_fronte(int esito) {
  if (esito && fronte_ && schiera_ == 1) segna_ruolino();                                          // la ritirata resta scritta
  fronte_.reset(); schiera_ = -1; pausa_ = album_aperto_ = false; scelta_ = 0;
  if (!std::exchange(libera_, false) && esito) scegli(esito);
}

// ---- Il ruolino ----------------------------------------------------------------------------------------------------

void Gioco::segna_ruolino() {
  const Stato_fronte& s = fronte_->stato();
  for (int i = 0; i < 3; ++i) {
    Ruolino& r = ruolino_[u(s.zona * 3 + i)];
    ++r.battaglie; r.uccise += fronte_->cronaca().uccise[u(i)]; r.morsi += fronte_->cronaca().morsi[u(i)];
    r.perduti += !s.corazza[u(i)]; r.intatti += s.esito && s.corazza[u(i)] == Fronte::CORAZZA;
  }
  if (file_.empty()) return;
  const std::string nuovo = file_ + ".carri.nuovo";
  {
    std::ofstream f(nuovo);
    f << "carri57 1\n";
    for (const Ruolino& r : ruolino_) f << r.battaglie << ' ' << r.uccise << ' ' << r.morsi << ' ' << r.perduti << ' ' << r.intatti << '\n';
    if (!f.flush()) return;
  }
  std::error_code e;
  std::filesystem::rename(nuovo, file_ + ".carri", e);
}

void Gioco::leggi_ruolino() {
  if (file_.empty()) return;
  std::ifstream f(file_ + ".carri");
  std::string firma; int versione = 0;
  if (!(f >> firma >> versione) || firma != "carri57" || versione != 1) return;
  std::array<Ruolino, 9> letti;
  for (Ruolino& r : letti) for (int* v : {&r.battaglie, &r.uccise, &r.morsi, &r.perduti, &r.intatti}) if (!(f >> *v) || *v < 0 || *v > 100000000) return;
  ruolino_ = letti;
}

// ---- La battaglia --------------------------------------------------------------------------------------------------

void Gioco::ordina_fronte(int o) {
  if (schiera_ != 1 || pausa_ || fronte_->stato().esito) return;
  campo_.affretta();                                              // chi ha fretta non aspetta la polvere
  if (!fronte_->posso(o)) { suoni_.push_back("suono/tick"); return; }
  const Stato_fronte prima = fronte_->stato();
  fronte_->ordina(o);
  campo_.ordine(prima, o, fronte_->stato());
  mancano_ = TEMPO; fila_ = o % 3; provato_ = -1; suggerito_ = -1;
  if (dal_cielo_ && !fronte_->stato().jet) dal_cielo_ = false;
}

void Gioco::passo_fronte() {
  if (schiera_ == 0 && !libera_) { scena_.passo(quadro()); return; }
  if (pausa_ || album_aperto_) return;
  campo_.passo(suoni_);
  if (schiera_ == 1 && !campo_.occupato()) {
    if (const int e = fronte_->stato().esito) {
      segna_ruolino(); schiera_ = 2; campo_.sfila(e - CONVOGLIO_SALVO);
      suoni_.push_back(e == CONVOGLIO_PERSO ? "suono/tick" : "suono/elbell");
    } else {
      if (guida_fronte_ && suggerito_ < 0) suggerito_ = fronte_->consiglio();
      // in tempo reale chi tace lascia decidere ai carri: spara il primo che può
      if (a_tempo_ && --mancano_ <= 0) for (int o = 0; o < 3; ++o) if (fronte_->posso(o)) { ordina_fronte(o); break; }
    }
  } else if (schiera_ == 2 && campo_.sfilato()) { schiera_ = 3; scelta_ = 0; }
}

std::vector<Gioco::Voce> Gioco::voci_fronte() {
  std::vector<Voce> v;
  const auto metti = [&](std::string s, std::function<void()> f, Colore c = CREMA) { v.push_back({std::move(s), "", std::move(f), c}); };
  if (schiera_ == 0) {
    if (libera_) {
      auto& q = scelte_fronte_;
      const auto gira = [this](std::size_t k, int modulo) { return [this, k, modulo] { scelte_fronte_[k] = (scelte_fronte_[k] + 1) % modulo; prepara_fronte(); suoni_.push_back("suono/click"); }; };
      metti(T("Zona: ", "Area: ") + area(q[0]), gira(0, 3));
      metti("Jet: " + n(q[1]), gira(1, 4));
      metti(std::string(T("Tempo: ", "Weather: ")) + (q[2] ? T("tempesta, rinforzi più vicini", "storm, reinforcements closer") : T("sereno", "clear")), gira(2, 2));
      metti(std::string(T("Ora: ", "Time: ")) + std::array{T("alba", "dawn"), T("giorno", "day"), T("tramonto", "sunset"), T("notte", "night")}[u(q[3])], gira(3, 4));
      metti(T("Altra pellicola: ", "Another reel: ") + n(q[4]), [this] { scelte_fronte_[4] = static_cast<int>((static_cast<std::uint32_t>(scelte_fronte_[4]) * 1664525u + 1013u) % 1000000u); prepara_fronte(); suoni_.push_back("suono/click"); });
    }
    metti(T("In marcia · a turni", "Move out · turn by turn"), [this] { schiera(false); }, AMBRA);
    metti(T("In marcia · in tempo reale, sette secondi per ordine", "Move out · real time, seven seconds per order"), [this] { schiera(true); }, AMBRA);
    metti(libera_ ? T("Indietro", "Back") : T("Torna al distretto", "Back to the district"), [this] { lascia_fronte(0); });
    return v;
  }
  if (schiera_ == 3) {
    if (libera_) {
      metti(T("Rigioca la stessa battaglia", "Replay the same battle"), [this] { prepara_fronte(); schiera(a_tempo_); });
      metti(T("Altra battaglia", "Another battle"), [this] { schiera_ = 0; scelta_ = 0; scelte_fronte_[4] = static_cast<int>((static_cast<std::uint32_t>(scelte_fronte_[4]) * 1664525u + 1013u) % 1000000u); prepara_fronte(); });
      metti(T("Torna al gioco", "Return to the game"), [this] { lascia_fronte(0); });
    } else metti(T("Torna alla campagna", "Return to campaign"), [this] { lascia_fronte(fronte_->stato().esito); });
    return v;
  }
  metti(T("Riprendi", "Resume"), [this] { pausa_ = false; });
  metti(T("Impostazioni", "Settings"), [this] { apri_impostazioni(); });
  if (!libera_) {
    metti(T("Salva", "Save"), [this] { avvisa(salva() ? T("Battaglia salvata", "Battle saved") : T("Salvataggio non riuscito", "Could not save")); });
    metti(T("Carica", "Load"), [this] { avvisa(carica() ? T("Partita caricata", "Game loaded") : T("Nessuna partita valida", "No valid save")); });
  }
  metti(T("Ruolino dei carri", "Tank roster"), [this] { album_aperto_ = true; pausa_ = false; });
  metti("Italiano / English", [this] { opzione(Impostazioni::lingua, t_.italiano); });
  if (libera_) metti(T("Lascia la battaglia", "Leave the battle"), [this] { lascia_fronte(0); });
  else if (fronte_->registro().empty()) metti(T("Torna al distretto", "Back to the district"), [this] { lascia_fronte(0); });
  else metti(T("Ritirata: il raid passa", "Retreat: the raid gets through"), [this] { lascia_fronte(CONVOGLIO_PERSO); }, ROSSO);
  return v;
}

void Gioco::premi_fronte(Tasto k) {
  if (album_aperto_) { if (k == Tasto::esc || k == Tasto::pausa || k == Tasto::invio || k == Tasto::spazio || k == Tasto::taccuino) album_aperto_ = false; return; }
  if (schiera_ == 0 || schiera_ == 3 || pausa_) {
    if (pausa_ && (k == Tasto::esc || k == Tasto::pausa)) { pausa_ = false; return; }
    if (k == Tasto::taccuino) { album_aperto_ = true; return; }
    const auto v = voci_fronte();
    const int m = static_cast<int>(v.size());
    scelta_ = std::clamp(scelta_, 0, m - 1);
    if (k == Tasto::giu) scelta_ = (scelta_ + 1) % m;
    if (k == Tasto::su) scelta_ = (scelta_ + m - 1) % m;
    const int i = schiera_ == 0 && k == Tasto::esc ? m - 1 : k == Tasto::invio ? scelta_ : k >= Tasto::n1 && k <= Tasto::n9 ? static_cast<int>(k) - static_cast<int>(Tasto::n1) : -1;
    if (i >= 0 && i < m) { const auto f = v[u(i)].fai; f(); }
    return;
  }
  if (schiera_ == 2) { if (k == Tasto::invio || k == Tasto::spazio || k == Tasto::esc) { schiera_ = 3; scelta_ = 0; } return; }
  if (k >= Tasto::n1 && k <= Tasto::n6) { ordina_fronte(static_cast<int>(k) - static_cast<int>(Tasto::n1)); return; }
  switch (k) {
    case Tasto::su: fila_ = (fila_ + 2) % 3; break;
    case Tasto::giu: fila_ = (fila_ + 1) % 3; break;
    case Tasto::sinistra: case Tasto::destra: case Tasto::getto: if (fronte_->stato().jet) dal_cielo_ = !dal_cielo_; suoni_.push_back("suono/click"); break;
    case Tasto::spazio: case Tasto::invio: ordina_fronte(fila_ + (dal_cielo_ ? 3 : 0)); break;
    case Tasto::guida: guida_fronte_ = !guida_fronte_; suggerito_ = -1; break;
    case Tasto::segnale: a_tempo_ = !a_tempo_; mancano_ = TEMPO; break;
    case Tasto::taccuino: album_aperto_ = true; break;
    case Tasto::esc: case Tasto::pausa: pausa_ = true; scelta_ = 0; break;
    case Tasto::salva: if (!libera_) avvisa(salva() ? T("Battaglia salvata", "Battle saved") : T("Salvataggio non riuscito", "Could not save")); break;
    case Tasto::carica: avvisa(carica() ? T("Partita caricata", "Game loaded") : T("Nessuna partita valida", "No valid save")); break;
    default: break;
  }
}

void Gioco::clic_fronte(int, int py) {
  if (album_aperto_) { album_aperto_ = false; return; }
  if (schiera_ == 2) { schiera_ = 3; scelta_ = 0; return; }
  if (schiera_ != 1 || pausa_ || py < Campo::Y0 || py >= Campo::Y1) return;
  ordina_fronte(std::clamp((py - Campo::fila(0) + 69) / 138, 0, 2) + (dal_cielo_ ? 3 : 0));
}

// ---- Disegno -------------------------------------------------------------------------------------------------------

void Gioco::disegna_ruolino(Tela& t) {
  t.rettangolo(0, 0, LARGO, ALTO, NOTTE);
  grande_.scrivi(t, 24, 12, T("Ruolino dei carri", "Tank roster"), AMBRA);
  Ruolino tot;
  for (const Ruolino& r : ruolino_) { tot.battaglie += r.battaglie; tot.uccise += r.uccise; tot.morsi += r.morsi; tot.perduti += r.perduti; }
  medio_.a_destra(t, LARGO - 24, 18, T("Formiche abbattute ", "Ants destroyed ") + n(tot.uccise) + T(" · carri perduti ", " · tanks lost ") + n(tot.perduti), CREMA);
  for (int i = 0; i < 9; ++i) {
    const int x = 24 + i % 3 * 308, y = 74 + i / 3 * 144;
    if (i % 3 == 0) medio_.scrivi(t, 24, y - 22, area(i / 3), SPENTO);
    const Ruolino& r = ruolino_[u(i)];
    t.rettangolo(x, y, 296, 114, TASTO); t.cornice(x, y, 296, 114, r.intatti ? AMBRA : BORDO);
    stemma(t, x + 10, y + 9, i, r.battaglie ? AMBRA : SPENTO);
    medio_.scrivi(t, x + 36, y + 4, nome_carro(i), CREMA);
    piccolo_.scrivi(t, x + 36, y + 20, T("Sergente ", "Sergeant ") + std::string(CARRI[u(i)].capo), ACQUA);
    piccolo_.paragrafo(t, x + 10, y + 37, 280, T(CARRI[u(i)].chi_it, CARRI[u(i)].chi_en), CREMA, 3);
    piccolo_.scrivi(t, x + 10, y + 82, T("Battaglie ", "Battles ") + n(r.battaglie) + T(" · intatto ", " · unscathed ") + n(r.intatti), r.battaglie ? CREMA : SPENTO);
    piccolo_.scrivi(t, x + 10, y + 96, T("Formiche ", "Ants ") + n(r.uccise) + T(" · morsi ", " · bites ") + n(r.morsi) + T(" · perduto ", " · lost ") + n(r.perduti), r.battaglie ? CREMA : SPENTO);
  }
  medio_.scrivi(t, 24, 502, T("Contano anche i convogli liberi. Un carro perduto torna con un numero in più. {J} o {Esc} per chiudere.", "Free convoys count too. A lost tank comes back with a higher number. {J} or {Esc} to close."), SPENTO);
}

std::pair<std::string, Colore> Gioco::avviso_fronte() const {
  const Stato_fronte& s = fronte_->stato();
  const auto linea = [&](int i) { return std::string(std::array{T("Nord", "North"), T("Centro", "Center"), T("Sud", "South")}[u(i)]); };
  if (schiera_ >= 2) return s.esito == CONVOGLIO_SALVO ? std::pair{std::string(T("Strada libera. Il convoglio passa e le formiche tornano sottoterra.", "The road is clear. The convoy rolls through and the ants go back underground.")), Colore{VERDE}} : s.esito == CONVOGLIO_FERITO ? std::pair{std::string(T("Il convoglio passa, ma un carro è rimasto sulla sabbia.", "The convoy gets through, but one tank is left on the sand.")), Colore{AMBRA}} : std::pair{x("fronte.perso"), Colore{ROSSO}};
  if (guida_fronte_ && suggerito_ >= 0 && !campo_.occupato()) return {T("Il sergente consiglia: ", "The sergeant suggests: ") + n(suggerito_ + 1) + " · " + (suggerito_ < 3 ? T("carro ", "tank ") : "jet ") + linea(suggerito_ % 3), ACQUA};
  std::string morde, arriva;
  for (int i = 0; i < 3; ++i) if (s.corazza[u(i)] && !s.linee[u(i)].empty() && s.linee[u(i)][0] == 1) morde += (morde.empty() ? "" : ", ") + linea(i);
  if (s.turno < Fronte::TURNI) for (int i = 0; i < 3; ++i) if (std::count(s.ondate[u(s.turno - 1)].begin(), s.ondate[u(s.turno - 1)].end(), i) && s.corazza[u(i)]) arriva += (arriva.empty() ? "" : " + ") + linea(i);
  return {(morde.empty() ? std::string(T("Nessun carro è sotto i denti.", "No tank is within biting range.")) : T("Stanno per mordere: ", "About to bite: ") + morde + ".") + " " + (arriva.empty() ? std::string(T("Ultimo turno.", "Last turn.")) : T("In arrivo: ", "Incoming: ") + arriva + "."), morde.empty() ? CREMA : ROSSO};
}

void Gioco::disegna_fronte(Tela& t, Tavolozza& p) {
  if (album_aperto_) { disegna_ruolino(t); return; }
  const auto voci = voci_fronte();
  if (schiera_ == 0 && !libera_) {
    scena_.disegna(t, quadro());
    scena_.velo(t, 0, 28); t.rettangolo(0, 27, LARGO, 1, AMBRA);
    medio_.scrivi(t, 12, 5, T("Fronte di sabbia", "Sand Front"), AMBRA);
    medio_.a_destra(t, LARGO - 12, 5, area(c_.stato().turno().zona), SPENTO);
    scena_.velo(t, 346, ALTO - 346); t.rettangolo(0, 346, LARGO, 1, AMBRA);
    const int z = c_.stato().turno().zona * 3;
    int y = medio_.paragrafo(t, 16, 354, LARGO - 32, T("Un convoglio deve passare prima del tramonto. Tre carri della Guardia tengono la strada per otto turni: ", "A convoy must get through before sundown. Three National Guard tanks hold the road for eight turns: ") + nome_carro(z) + ", " + nome_carro(z + 1) + ", " + nome_carro(z + 2) + ".", CREMA) + 3;
    medio_.paragrafo(t, 16, y, LARGO - 32, (c_.jet() == 3 ? T("Jet: 3, grazie alle foto di Louie. ", "Jets: 3, thanks to the photos you took with Louie. ") : T("Jet: 2. ", "Jets: 2. ")) + std::string(c_.stato().turno().tempesta ? T("Tempesta: i rinforzi spuntano più vicini. ", "Storm: reinforcements surface closer. ") : "") + T("Tutti salvi: raid annullato. Un carro perso: un danno in meno. Costa un turno.", "All safe: raid canceled. One tank lost: one less damage. Takes one shift."), ACQUA);
    scelta_ = std::clamp(scelta_, 0, static_cast<int>(voci.size()) - 1);
    for (int i = 0; i < static_cast<int>(voci.size()); ++i) bottone(t, 16, 432 + i * 35, LARGO - 32, 30, voci[u(i)], i, true);
    return;
  }
  const Stato_fronte& s = fronte_->stato();
  const int ora = libera_ ? scelte_fronte_[3] : Valle::giorno;
  valle_.colori(p, ora);
  const bool fermo = schiera_ == 1 && !pausa_ && !campo_.occupato();
  const int mira = provato_ >= 0 && fronte_->posso(provato_) ? provato_ : fila_ + (dal_cielo_ ? 3 : 0);
  campo_.disegna(t, s, fermo ? mira : -1, ora, libera_ ? ora == Valle::tramonto : c_.stato().ora == 15);
  const auto linea = [&](int i) { return std::string(std::array{T("Nord", "North"), T("Centro", "Center"), T("Sud", "South")}[u(i)]); };
  if (schiera_ < 2) for (int i = 0; i < 3; ++i) {                  // corazza, tacche e nome sotto ogni carro
    const int y = Campo::fila(i) + 40, c = campo_.corazza(i);
    const std::string nome = nome_carro(s.zona * 3 + i);
    const int w = std::max(112, 28 + piccolo_.misura(nome));
    t.rettangolo(8, y, w, 26, NOTTE); t.cornice(8, y, w, 26, fermo && fila_ == i ? AMBRA : BORDO);
    stemma(t, 11, y + 4, s.zona * 3 + i, c ? AMBRA : SPENTO, 2);
    piccolo_.scrivi(t, 33, y + 1, nome, c ? CREMA : SPENTO);
    for (int k = 0; k < 5; ++k) t.rettangolo(33 + k * 9, y + 16, 8, 6, k * 5 < c ? (c > 10 ? VERDE : ROSSO) : BORDO);
    for (int k = 0; k < std::min(9, fronte_->cronaca().uccise[u(i)]); ++k) t.rettangolo(82 + k * 4, y + 16, 2, 6, CREMA);
  }
  t.rettangolo(0, 0, LARGO, 28, NOTTE); t.rettangolo(0, 27, LARGO, 1, AMBRA);
  t.rettangolo(0, Campo::Y1, LARGO, ALTO - Campo::Y1, NOTTE); t.rettangolo(0, Campo::Y1, LARGO, 1, AMBRA);
  int px = medio_.scrivi(t, 12, 5, T("Fronte di sabbia", "Sand Front"), AMBRA) + 18;
  px = medio_.scrivi(t, px, 5, area(s.zona), CREMA) + 18;
  px = medio_.scrivi(t, px, 5, T("Turno ", "Turn ") + n(s.turno) + "/8", CREMA) + 8;
  for (int k = 0; k < 8; ++k) t.rettangolo(px + k * 11, 9, 9, 9, k < s.turno - 1 || s.esito ? SPENTO : k == s.turno - 1 ? AMBRA : TASTO);
  px += 106;
  px = medio_.scrivi(t, px, 5, "Jet ", s.jet ? CREMA : SPENTO);
  for (int k = 0; k < s.jet; ++k) for (int j = 0; j < 9; ++j) { const int w = j < 3 ? 1 : j < 7 ? (j - 2) * 2 + 1 : 3; t.rettangolo(px + 6 + k * 16 - w / 2, 9 + j, w, 1, ACQUA); }
  px += s.jet * 16 + 16;
  if (s.tempesta) px = medio_.scrivi(t, px, 5, T("Tempesta", "Storm"), ROSSO) + 18;
  if (a_tempo_ && schiera_ == 1) { t.rettangolo(px, 9, 102, 9, TASTO); t.rettangolo(px + 1, 10, std::max(0, mancano_) * 100 / TEMPO, 7, mancano_ < 50 ? ROSSO : VERDE); }
  medio_.a_destra(t, LARGO - 12, 5, avviso_t_ ? avviso_ : libera_ ? T("Convoglio libero", "Free convoy") : T("Giorno ", "Day ") + n(c_.stato().giorno + 1) + "  " + (c_.stato().ora == 9 ? "09:00" : "15:00"), SPENTO);

  for (int o = 0; o < 6; ++o) {
    const int w = 157, bx = 8 + o * 158;
    const bool si = schiera_ == 1 && fronte_->posso(o);
    t.rettangolo(bx, 462, w - 3, 26, si && fermo && o == mira ? TASTO_VIVO : TASTO);
    t.cornice(bx, 462, w - 3, 26, si && o == suggerito_ && guida_fronte_ ? ACQUA : si && fermo && o == mira ? AMBRA : BORDO);
    const int tx = medio_.scrivi(t, bx + 7, 467, n(o + 1) + " " + (o < 3 ? T("Carro ", "Tank ") : "Jet ") + linea(o % 3), !si ? SPENTO : o < 3 ? CREMA : ACQUA);
    if (si) medio_.a_destra(t, bx + w - 10, 467, tx > bx + w - 26 ? "" : "×" + n(o < 3 ? 1 : static_cast<long>(s.linee[u(o % 3)].size())), SPENTO);
    if (schiera_ == 1) zone_.push_back({bx, 462, w - 3, 26, [this, o] { ordina_fronte(o); }, 100 + o});
  }
  const auto tasto = [&](int i, std::string nome, Tasto k, Colore c) { bottone(t, 8 + i * 158, 491, 154, 24, {std::move(nome), "", [this, k] { premi_fronte(k); }, c}, -1, false); };
  tasto(0, T("{Spazio} Fuoco!", "{Space} Fire!"), Tasto::spazio, AMBRA);
  tasto(1, std::string("{F} ") + (dal_cielo_ ? "Jet" : T("Cannone", "Cannon")), Tasto::getto, dal_cielo_ ? ACQUA : CREMA);
  tasto(2, std::string("{G} ") + T("Consiglio", "Advice"), Tasto::guida, guida_fronte_ ? ACQUA : CREMA);
  tasto(3, std::string("{R} ") + (a_tempo_ ? T("Tempo reale", "Real time") : T("A turni", "Turn-based")), Tasto::segnale, a_tempo_ ? ACQUA : CREMA);
  tasto(4, std::string("{J} ") + T("Ruolino", "Roster"), Tasto::taccuino, CREMA);
  tasto(5, std::string("{P} ") + T("Pausa", "Pause"), Tasto::pausa, CREMA);
  const auto [avviso, tinta] = avviso_fronte();
  medio_.paragrafo(t, 12, 519, LARGO - 24, avviso, tinta, 1);

  if (schiera_ == 0) {                                             // il convoglio libero: si sceglie guardando il campo
    zone_.clear();
    const int W = 560, X = 330, H = 58 + static_cast<int>(voci.size()) * 34, Y = Campo::Y0 + (Campo::Y1 - Campo::Y0 - H) / 2;
    t.rettangolo(X, Y, W, H, NOTTE); t.cornice(X, Y, W, H, AMBRA);
    grande_.scrivi(t, X + 18, Y + 10, T("Convoglio libero", "Free convoy"), AMBRA);
    scelta_ = std::clamp(scelta_, 0, static_cast<int>(voci.size()) - 1);
    for (int i = 0; i < static_cast<int>(voci.size()); ++i) bottone(t, X + 18, Y + 46 + i * 34, W - 36, 29, voci[u(i)], i, true);
    return;
  }
  if (!pausa_ && schiera_ != 3) return;
  zone_.clear();
  const int W = 720, X = (LARGO - W) / 2, H = (schiera_ == 3 ? 256 : 92) + static_cast<int>(voci.size()) * 34, Y = Campo::Y0 + (Campo::Y1 - Campo::Y0 - H) / 2;
  t.rettangolo(X, Y, W, H, NOTTE); t.cornice(X, Y, W, H, AMBRA);
  int y = Y + 44;
  if (schiera_ == 3) {
    const int persi = s.esito - CONVOGLIO_SALVO;
    const Cronaca_fronte& q = fronte_->cronaca();
    grande_.scrivi(t, X + 20, Y + 10, persi == 0 ? T("Convoglio al sicuro", "Convoy safe") : persi == 1 ? T("Il convoglio passa", "The convoy gets through") : T("Fronte sfondato", "Front broken"), persi == 0 ? VERDE : persi == 1 ? AMBRA : ROSSO);
    medio_.paragrafo(t, X + 20, y, W - 40, persi == 0 ? T("Nessun carro perduto. Stanotte il raid non arriva.", "No tanks lost. No raid tonight.") : persi == 1 ? T("Un carro perduto. Stanotte un danno in meno.", "One tank lost. One less damage tonight.") : T("Due carri perduti. Stanotte il raid passa.", "Two tanks lost. The raid gets through tonight."), CREMA, 1);
    y += 26;
    for (int i = 0; i < 3; ++i) {
      const int z = s.zona * 3 + i, cy = y + i * 24, c = s.corazza[u(i)];
      stemma(t, X + 20, cy, z, c ? AMBRA : SPENTO);
      medio_.scrivi(t, X + 46, cy + 1, nome_carro(z, !c), c ? CREMA : SPENTO);
      medio_.scrivi(t, X + 230, cy + 1, c ? T("corazza ", "armor ") + n(c) + "/25" : T("perduto", "lost"), c == 25 ? VERDE : c ? CREMA : ROSSO);
      medio_.scrivi(t, X + 370, cy + 1, T("formiche ", "ants ") + n(q.uccise[u(i)]), CREMA);
      medio_.scrivi(t, X + 500, cy + 1, T("morsi ", "bites ") + n(q.morsi[u(i)]), q.morsi[u(i)] ? AMBRA : CREMA);
    }
    y += 82;
    // quante formiche in campo a ogni turno
    const int gx = X + 370, gw = 25;
    t.rettangolo(gx, y, gw * 8 + 2, 66, BUIO);
    for (std::size_t k = 0; k < q.pressione.size(); ++k) { const int h = std::min(60, q.pressione[k] * 5); t.rettangolo(gx + 2 + static_cast<int>(k) * gw, y + 64 - h, gw - 3, h, q.pressione[k] > 8 ? ROSSO : AMBRA); }
    piccolo_.scrivi(t, gx, y + 69, T("Formiche in campo, turno per turno", "Ants on the field, turn by turn"), SPENTO);
    const std::array<std::pair<const char*, std::string>, 4> dati{{{T("Cannonate", "Cannon shots"), n(q.cannonate)}, {T("Attacchi dei jet", "Jet strikes"), n(q.jet)}, {T("Formiche colpite dal cielo", "Ants hit from the air"), n(q.per_jet)}, {T("Carri che si potevano salvare", "Tanks that could be saved"), n(al_meglio_) + "/3"}}};
    for (std::size_t i = 0; i < dati.size(); ++i) { const int cy = y + static_cast<int>(i) * 19; medio_.scrivi(t, X + 20, cy, dati[i].first, SPENTO); medio_.a_destra(t, X + 340, cy, dati[i].second, CREMA); }
    y += 90;
  } else {
    grande_.scrivi(t, X + 20, Y + 10, T("Pausa", "Paused"), AMBRA);
    y = medio_.paragrafo(t, X + 20, y, W - 40, T("Un ordine per turno. Il carro colpisce la formica più vicina della sua linea, il jet le abbatte tutte. Poi avanzano: quelle con la barra rossa mordono e tolgono 10.", "One order per turn. A tank hits the nearest ant in its lane, a jet destroys them all. Then they advance: those under a red bar bite for 10."), CREMA, 2) + 6;
  }
  scelta_ = std::clamp(scelta_, 0, static_cast<int>(voci.size()) - 1);
  for (int i = 0; i < static_cast<int>(voci.size()); ++i) bottone(t, X + 20, y + i * 34, W - 40, 29, voci[u(i)], i, true);
}
