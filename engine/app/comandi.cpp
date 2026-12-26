#include "app/comandi.hpp"

#include <algorithm>
#include <map>

namespace {
std::size_t u(int i) { return static_cast<std::size_t>(i); }
}  // namespace

const std::array<Comandi::Azione, Comandi::AZIONI>& Comandi::azioni() {
  static const std::array<Azione, AZIONI> v{{
      {Tasto::su, "su", "Su", "Up", "Nei menu, sulla carta, al volante e a piedi.", "In menus, on the map, driving and walking.", {"Up", "W", "dpup"}},
      {Tasto::giu, "giu", "Giù", "Down", "Nei menu, sulla carta, al volante e a piedi.", "In menus, on the map, driving and walking.", {"Down", "S", "dpdown"}},
      {Tasto::sinistra, "sinistra", "Sinistra", "Left", "Nei menu, sulla carta, al volante e a piedi.", "In menus, on the map, driving and walking.", {"Left", "A", "dpleft"}},
      {Tasto::destra, "destra", "Destra", "Right", "Nei menu, sulla carta, al volante e a piedi.", "In menus, on the map, driving and walking.", {"Right", "D", "dpright"}},
      {Tasto::spazio, "azione", "Fuoco, foto, attesa", "Fire, photo, wait", "Spara, scatta, frena, lancia un razzo, aspetta cinque minuti.", "Fires, takes photos, brakes, drops a flare, waits five minutes.", {"Space", "", "x"}},
      {Tasto::usa, "usa", "Agisci", "Act", "Nel nido scende, innesca e soccorre; nell’incendio stacca la corrente; sulla carta scorre le voci.", "Descends, arms and rescues in the nest; cuts the power in a fire; cycles actions on the map.", {"E", "", "y"}},
      {Tasto::guida, "guida", "Segui, consiglio", "Follow, advice", "La pista nel nido, il consiglio del sergente, la rotta, la ventola, il prossimo luogo.", "The trail in the nest, the sergeant’s advice, the route, the fan, the next site.", {"G", "", "rightshoulder"}},
      {Tasto::segnale, "segnale", "Soccorso, ritmo, registro", "Rescue, pace, logbook", "Nel nido soccorso e diversivo; nei minigiochi passa da turni a tempo reale; altrove apre il registro.", "Rescue and decoy in the nest; switches minigames between turns and real time; opens the logbook elsewhere.", {"R", "", "leftstick"}},
      {Tasto::getto, "getto", "Getto, cannone, quota", "Burst, cannon, height", "Fiamma breve o lunga, acqua o schiuma, cannone o jet, quota dell’aereo.", "Short or long flame, water or foam, cannon or jet, flying height.", {"F", "", "lefttrigger"}},
      {Tasto::pausa, "pausa", "Pausa, paese", "Pause, town", "Nei minigiochi ferma tutto; altrove apre le pagine del paese.", "Freezes minigames; opens the town pages elsewhere.", {"P", "", "start"}},
      {Tasto::mappa, "mappa", "Carta", "Map", "La carta della valle, quella del nido e quella di volo.", "The valley map, the nest map and the flight map.", {"M", "Tab", "back"}},
      {Tasto::taccuino, "taccuino", "Taccuino, album", "Notebook, album", "Taccuino, album delle foto, ruolino dei carri, firme.", "Notebook, photo album, tank roster, signatures.", {"J", "", "leftshoulder"}},
      {Tasto::pannello, "pannello", "Guarda la scena", "Watch the scene", "Nasconde il pannello. In volo libero cambia il vento.", "Hides the panel. Changes the wind in free flight.", {"H", "", ""}},
      {Tasto::radio, "radio", "Radio KBUG", "KBUG radio", "Le chiamate del giorno e la ronda.", "The day’s calls and the watch.", {"K", "", ""}},
      {Tasto::colonia, "colonia", "Colonia", "Colony", "La marcia della colonia, sulla carta.", "The colony’s march, on the map.", {"C", "", ""}},
      {Tasto::lingua, "lingua", "Lingua", "Language", "Passa dall’italiano all’inglese, dovunque.", "Switches between Italian and English, anywhere.", {"L", "", ""}},
      {Tasto::aiuto, "aiuto", "Come si gioca", "How to play", "Le quattro pagine di regole.", "The four pages of rules.", {"F1", "", ""}},
      {Tasto::obiettivi, "obiettivi", "Obiettivi", "Achievements", "La galleria degli obiettivi.", "The achievement gallery.", {"F2", "", ""}},
      {Tasto::annali, "annali", "Annali", "Records", "Statistiche, primati e storia delle pellicole.", "Statistics, bests and the history of your reels.", {"F3", "", ""}},
      {Tasto::musica, "musica", "Musica", "Music", "Volumi e giradischi.", "Volumes and jukebox.", {"F4", "", ""}},
      {Tasto::salva, "salva", "Salva", "Save", "Salva la partita.", "Saves the game.", {"F5", "", ""}},
      {Tasto::mod, "mod", "Mod", "Mods", "Le mod: accenderle, studiarle, farne.", "Mods: switch them on, study them, make your own.", {"F8", "", ""}},
      {Tasto::carica, "carica", "Carica", "Load", "Carica l’ultima partita salvata.", "Loads the last saved game.", {"F9", "", ""}},
      {Tasto::impostazioni, "impostazioni", "Impostazioni", "Settings", "Questa pagina. Si apre anche a metà di un minigioco, e lo ferma.", "This page. It opens in the middle of a minigame too, and freezes it.", {"F10", "", "guide"}},
      {Tasto::schermo, "schermo", "Schermo intero", "Full screen", "Passa dalla finestra allo schermo intero.", "Switches between window and full screen.", {"F11", "", ""}},
  }};
  return v;
}

bool Comandi::riservato(const std::string& s, bool p) {
  if (p) return s == "a" || s == "b" || s == "rightstick" || s == "righttrigger";
  if (s == "Escape" || s == "Return" || s == "Keypad Enter") return true;
  const std::string c = s.starts_with("Keypad ") ? s.substr(7) : s;
  return c.size() == 1 && c[0] >= '1' && c[0] <= '9';
}

std::string Comandi::detto(const std::string& s, bool p, bool it) {
  if (s.empty()) return "–";
  static const std::map<std::string, std::array<const char*, 2>> TASTIERA{
      {"Up", {"↑", "↑"}}, {"Down", {"↓", "↓"}}, {"Left", {"←", "←"}}, {"Right", {"→", "→"}}, {"Space", {"Spazio", "Space"}}, {"Return", {"Invio", "Enter"}}, {"Escape", {"Esc", "Esc"}},
      {"Backspace", {"Indietro", "Bksp"}}, {"Delete", {"Canc", "Del"}}, {"Insert", {"Ins", "Ins"}}, {"Home", {"Inizio", "Home"}}, {"End", {"Fine", "End"}}, {"PageUp", {"Pag ↑", "PgUp"}}, {"PageDown", {"Pag ↓", "PgDn"}},
      {"Left Shift", {"Maiusc", "Shift"}}, {"Right Shift", {"Maiusc d", "R Shift"}}, {"Left Ctrl", {"Ctrl", "Ctrl"}}, {"Right Ctrl", {"Ctrl d", "R Ctrl"}}, {"Left Alt", {"Alt", "Alt"}}, {"Right Alt", {"AltGr", "R Alt"}}, {"CapsLock", {"Bloc M", "Caps"}}};
  static const std::map<std::string, const char*> PAD{{"a", "A"}, {"b", "B"}, {"x", "X"}, {"y", "Y"}, {"back", "Back"}, {"guide", "Guida"}, {"start", "Start"}, {"leftstick", "L3"}, {"rightstick", "R3"}, {"leftshoulder", "LB"},
      {"rightshoulder", "RB"}, {"lefttrigger", "LT"}, {"righttrigger", "RT"}, {"dpup", "↑"}, {"dpdown", "↓"}, {"dpleft", "←"}, {"dpright", "→"}};
  if (p) { const auto i = PAD.find(s); return i == PAD.end() ? s : s == "guide" && !it ? "Guide" : i->second; }
  const auto i = TASTIERA.find(s);
  if (i != TASTIERA.end()) return i->second[it ? 0 : 1];
  return s.starts_with("Keypad ") ? "Num " + s.substr(7) : s;
}

void Comandi::serie() { for (const Colonna c : {primo, secondo, pad}) serie(c); }
void Comandi::serie(Colonna c) { for (std::size_t i = 0; i < AZIONI; ++i) k_[i][c] = azioni()[i].serie[c]; }

Tasto Comandi::quale(const std::string& s, bool p) const {
  if (s.empty()) return Tasto::nessuno;
  if (p) {
    if (s == "a") return Tasto::invio;
    if (s == "b") return Tasto::esc;
    for (std::size_t i = 0; i < AZIONI; ++i) if (k_[i][pad] == s) return azioni()[i].t;
    return Tasto::nessuno;
  }
  if (s == "Escape") return Tasto::esc;
  if (s == "Return" || s == "Keypad Enter") return Tasto::invio;
  if (riservato(s, false)) return static_cast<Tasto>(static_cast<int>(Tasto::n1) + s.back() - '1');
  for (std::size_t i = 0; i < AZIONI; ++i) if (k_[i][primo] == s || k_[i][secondo] == s) return azioni()[i].t;
  return Tasto::nessuno;
}

std::size_t Comandi::metti(std::size_t a, Colonna c, const std::string& nome) {
  std::size_t chi = AZIONI;
  for (std::size_t i = 0; i < AZIONI; ++i) for (const Colonna q : {primo, secondo, pad}) if ((q == pad) == (c == pad) && k_[i][q] == nome) { k_[i][q].clear(); if (i != a) chi = i; }
  k_[a][c] = nome;
  return chi;
}

grafica::Sigle Comandi::sigle(bool p, bool it) const {
  grafica::Sigle v;
  const auto di = [&](Tasto t) {
    const auto i = static_cast<std::size_t>(std::find_if(azioni().begin(), azioni().end(), [&](const Azione& a) { return a.t == t; }) - azioni().begin());
    if (p && !k_[i][pad].empty()) return detto(k_[i][pad], true, it);
    return detto(k_[i][primo].empty() ? k_[i][secondo] : k_[i][primo], false, it);
  };
  // la chiave è il nome del tasto di partenza, come sta scritto nei testi
  for (const auto& [s, t] : std::initializer_list<std::pair<const char*, Tasto>>{{"↑", Tasto::su}, {"↓", Tasto::giu}, {"←", Tasto::sinistra}, {"→", Tasto::destra}, {"Spazio", Tasto::spazio}, {"Space", Tasto::spazio},
           {"M", Tasto::mappa}, {"J", Tasto::taccuino}, {"H", Tasto::pannello}, {"L", Tasto::lingua}, {"G", Tasto::guida}, {"E", Tasto::usa}, {"R", Tasto::segnale}, {"F", Tasto::getto}, {"P", Tasto::pausa}, {"K", Tasto::radio}, {"C", Tasto::colonia},
           {"F1", Tasto::aiuto}, {"F2", Tasto::obiettivi}, {"F3", Tasto::annali}, {"F4", Tasto::musica}, {"F5", Tasto::salva}, {"F8", Tasto::mod}, {"F9", Tasto::carica}, {"F10", Tasto::impostazioni}, {"F11", Tasto::schermo}}) v[s] = di(t);
  v["Invio"] = v["Enter"] = p ? "A" : it ? "Invio" : "Enter";
  v["Esc"] = p ? "B" : "Esc";
  const auto mappa = static_cast<std::size_t>(std::find_if(azioni().begin(), azioni().end(), [](const Azione& a) { return a.t == Tasto::mappa; }) - azioni().begin());
  v["Tab"] = p ? v["M"] : detto(k_[mappa][secondo], false, it);
  const bool di_serie = p ? k_[0][pad] == "dpup" && k_[1][pad] == "dpdown" && k_[2][pad] == "dpleft" && k_[3][pad] == "dpright" : v["↑"] == "↑" && v["↓"] == "↓" && v["←"] == "←" && v["→"] == "→";
  v["Frecce"] = di_serie ? (p ? (it ? "Croce" : "D-pad") : it ? "Frecce" : "Arrows") : v["↑"] + "/" + v["↓"] + "/" + v["←"] + "/" + v["→"];
  v["Arrows"] = v["Frecce"];
  return v;
}

std::string Comandi::scrivi() const {
  std::string s;
  for (std::size_t i = 0; i < AZIONI; ++i) { s += std::string("tasto.") + azioni()[i].chiave; for (const auto& n : k_[i]) s += "\t" + n; s += "\n"; }
  return s;
}

bool Comandi::leggi(const std::string& riga) {
  if (!riga.starts_with("tasto.")) return false;
  std::vector<std::string> c(1);
  for (const char q : riga) if (q == '\t') c.emplace_back(); else if (q != '\r') c.back() += q;
  for (std::size_t i = 0; i < AZIONI; ++i) if (c[0] == std::string("tasto.") + azioni()[i].chiave) {
    for (std::size_t j = 0; j < COLONNE; ++j) { const std::string n = j + 1 < c.size() && c[j + 1].size() < 40 ? c[j + 1] : ""; k_[i][j] = n.empty() || riservato(n, j == u(pad)) ? "" : n; }
    return true;
  }
  return false;
}
