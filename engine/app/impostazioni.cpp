#include "app/impostazioni.hpp"

#include <algorithm>
#include <cmath>
#include <sstream>

using namespace grafica;

const std::array<std::array<const char*, 2>, Impostazioni::PAGINE>& Impostazioni::pagine() {
  static const std::array<std::array<const char*, 2>, PAGINE> v{{{"Schermo", "Display"}, {"Suono", "Sound"}, {"Tastiera", "Keyboard"}, {"Gamepad", "Gamepad"}, {"Gioco", "Game"}, {"Interfaccia", "Interface"}}};
  return v;
}

const std::vector<Impostazioni::Riga>& Impostazioni::righe() {
  const std::vector<std::array<const char*, 2>> SI{{"no", "no"}, {"sì", "yes"}};
  static const std::vector<Riga> v{
      {intero, "schermo.intero", schermo, {"Schermo intero", "Full screen"}, {"Il gioco occupa tutto lo schermo. Si cambia anche giocando, con {F11}.", "The game takes the whole screen. {F11} switches it while you play."}, 0, 1, 1, 0, "", SI},
      {finestra, "schermo.finestra", schermo, {"Finestra", "Window size"}, {"Quanto è grande la finestra. Automatica: la più grande a multipli interi che ci sta. Si può anche tirare per i bordi.", "How big the window is. Automatic: the largest whole multiple that fits. You can also drag its edges."}, 0, 4, 1, 0, "", {{"automatica", "automatic"}, {"960 × 540", "960 × 540"}, {"1440 × 810", "1440 × 810"}, {"1920 × 1080", "1920 × 1080"}, {"2880 × 1620", "2880 × 1620"}}},
      {quadro, "schermo.quadro", schermo, {"Come riempie", "Fill mode"}, {"In proporzione: riempie quanto può restando larga 16 e alta 9. Stirata: riempie tutto, anche deformandosi. A multipli interi: ogni punto è grande uguale agli altri, con una cornice nera intorno.", "In proportion: fills as much as it can at 16 to 9. Stretched: fills everything, even if distorted. Whole multiples: every dot is the same size, with a black frame around."}, 0, 2, 1, 0, "", {{"in proporzione", "in proportion"}, {"stirata", "stretched"}, {"a multipli interi", "whole multiples"}}},
      {punti, "schermo.punti", schermo, {"Punti", "Pixels"}, {"Puliti: bordi netti e tutti uguali a qualunque grandezza. Netti: nessuna sfumatura, ma fuori dai multipli interi qualche riga è più grossa. Morbidi: sfumati, come al cinema all’aperto.", "Clean: sharp, even edges at any size. Sharp: no blending, but some lines get thicker outside whole multiples. Soft: blended, like at the drive-in."}, 0, 2, 1, 0, "", {{"puliti", "clean"}, {"netti", "sharp"}, {"morbidi", "soft"}}},
      {righe_tubo, "schermo.righe", schermo, {"Righe del monitor", "Scanlines"}, {"Le righe scure fra una riga e l’altra di un monitor a tubo. Si vedono da una volta e mezza in su.", "The dark lines between rows of a tube monitor. Visible from one and a half times up."}, 0, 3, 1, 0, "", {{"spente", "off"}, {"leggere", "light"}, {"medie", "medium"}, {"forti", "strong"}}},
      {vsync, "schermo.sincronia", schermo, {"Sincronia verticale", "Vertical sync"}, {"I quadri aspettano lo schermo: niente strappi nell’immagine.", "Frames wait for the display: no tearing."}, 0, 1, 1, 1, "", SI},
      {limite, "schermo.limite", schermo, {"Quadri al secondo", "Frame limit"}, {"Un limite tiene il computer più fresco. Il gioco fa sempre gli stessi passi, quanti che siano i quadri.", "A limit keeps the computer cooler. The game always takes the same steps, however many frames there are."}, 0, 4, 1, 0, "", {{"senza limite", "no limit"}, {"30", "30"}, {"60", "60"}, {"90", "90"}, {"120", "120"}}},
      {luminosita, "schermo.luminosita", schermo, {"Luminosità", "Brightness"}, {"Quanto è chiara l’immagine. Per le notti nel nido su uno schermo scuro.", "How bright the picture is. For nights in the nest on a dark screen."}, 50, 150, 5, 100, "%", {}},
      {contrasto, "schermo.contrasto", schermo, {"Contrasto", "Contrast"}, {"La distanza fra i chiari e gli scuri.", "The distance between lights and darks."}, 50, 150, 5, 100, "%", {}},
      {saturazione, "schermo.saturazione", schermo, {"Colori", "Saturation"}, {"Quanto sono accesi. A zero il film è in bianco e nero, come quelli del 1951.", "How vivid they are. At zero the film is black and white, like those of 1951."}, 0, 200, 10, 100, "%", {}},
      {gamma, "schermo.gamma", schermo, {"Toni di mezzo", "Gamma"}, {"Schiarisce o scurisce i toni di mezzo, lasciando fermi il bianco e il nero.", "Lightens or darkens the midtones, leaving black and white alone."}, 50, 200, 5, 100, "%", {}},
      {occhi, "schermo.occhi", schermo, {"Colori più distinguibili", "Easier colors"}, {"Per chi confonde certi colori: sposta le differenze dove si vedono. Aiuta con le barre verdi e rosse.", "For those who confuse certain colors: moves differences where they show. Helps with green and red bars."}, 0, 3, 1, 0, "", {{"come sono", "as they are"}, {"rosso debole", "weak red"}, {"verde debole", "weak green"}, {"blu debole", "weak blue"}}},
      {contaquadri, "schermo.contaquadri", schermo, {"Conta dei quadri", "Frame counter"}, {"In un angolo, quanti quadri al secondo si disegnano.", "Frames per second, in a corner."}, 0, 1, 1, 0, "", SI},

      {generale, "suono.generale", suono, {"Generale", "Master"}, {"Alza o abbassa tutto insieme.", "Turns everything up or down at once."}, 0, 10, 1, 8, "", {}},
      {musica, "suono.musica", suono, {"Musica", "Music"}, {"Solo i brani. In pausa scendono da soli.", "The pieces only. They get quieter on pause."}, 0, 10, 1, 8, "", {}},
      {effetti, "suono.effetti", suono, {"Effetti", "Effects"}, {"Spari, campanelli, porte, passi.", "Gunshots, bells, doors, footsteps."}, 0, 10, 1, 8, "", {}},
      {motore, "suono.motore", suono, {"Motore", "Engine"}, {"Il camion nelle sfide con Ice e in viaggio.", "The truck in the duels with Ice and on the road."}, 0, 10, 1, 8, "", {}},
      {ambiente, "suono.ambiente", suono, {"Ambiente", "Ambience"}, {"Fuoco, elica e rumori di fondo.", "Fire, propeller and background noise."}, 0, 10, 1, 8, "", {}},
      {versione, "suono.versione", suono, {"Versione della musica", "Music version"}, {"Amiga: gli spartiti e i campioni originali. DOS: i MIDI per la Roland MT-32, con strumenti sintetizzati dal motore.", "Amiga: the original scores and samples. DOS: the Roland MT-32 MIDI files, on instruments synthesized by the engine."}, 0, 1, 1, 0, "", {{"Amiga", "Amiga"}, {"DOS, MT-32", "DOS, MT-32"}}},
      {quando, "suono.quando", suono, {"Quando suona", "When it plays"}, {"Sempre; due giri e poi quarantacinque secondi di silenzio; oppure solo nei minigiochi e nei momenti importanti.", "Always; twice, then forty-five seconds of silence; or only in minigames and key moments."}, 0, 2, 1, 0, "", {{"sempre", "always"}, {"con pause", "with breaks"}, {"solo i momenti chiave", "key moments only"}}},
      {mono, "suono.mono", suono, {"Uscita", "Output"}, {"Mono: tutto esce uguale dalle due parti. Per chi sente da un orecchio solo, o ha un solo altoparlante.", "Mono: both sides carry the same sound. For those who hear with one ear, or have a single speaker."}, 0, 1, 1, 0, "", {{"stereo", "stereo"}, {"mono", "mono"}}},
      {sfondo, "suono.sfondo", suono, {"Anche in secondo piano", "In the background too"}, {"Il suono continua quando si passa a un’altra finestra.", "Sound keeps playing when you switch to another window."}, 0, 1, 1, 1, "", SI},

      {prontezza, "gamepad.prontezza", gamepad, {"Prontezza del puntatore", "Pointer speed"}, {"La levetta destra muove il puntatore, il grilletto destro clicca. Qui, con che velocità.", "The right stick moves the pointer and the right trigger clicks. This is how fast."}, 1, 10, 1, 5, "", {}},
      {morta, "gamepad.morta", gamepad, {"Zona morta", "Dead zone"}, {"Quanto si può spostare una levetta senza che succeda niente. Più alta se il puntatore scivola da solo.", "How far a stick can move before anything happens. Raise it if the pointer drifts by itself."}, 5, 50, 5, 20, "%", {}},
      {vibra, "gamepad.vibra", gamepad, {"Vibrazione", "Rumble"}, {"Spari, colpi subiti, esplosioni e urti. A zero non vibra.", "Gunshots, wounds, explosions and crashes. Zero switches it off."}, 0, 10, 1, 6, "", {}},

      {velocita, "gioco.velocita", gioco, {"Velocità di gioco", "Game speed"}, {"Cambia solo il ritmo, mai le regole: formiche, avversari e orologi rallentano tutti insieme. Le prove in tempo reale fatte al rallentatore vanno negli annali per conto loro, fuori da primati, serie e obiettivi.", "Changes only the pace, never the rules: ants, rivals and clocks all slow down together. Real-time minigames played in slow motion are recorded separately, apart from bests, streaks and achievements."}, 0, 6, 1, 3, "", {{"25%", "25%"}, {"50%", "50%"}, {"75%", "75%"}, {"normale", "normal"}, {"125%", "125%"}, {"150%", "150%"}, {"200%", "200%"}}},
      {lingua, "gioco.lingua", gioco, {"Lingua", "Language"}, {"Vale per tutto, anche per le mod che hanno le due lingue.", "Applies to everything, including mods that have both languages."}, 0, 1, 1, 0, "", {{"italiano", "italiano"}, {"English", "English"}}},
      {da_solo, "gioco.salvataggio", gioco, {"Salvataggio automatico", "Autosave"}, {"Sta in un file a parte: la partita salvata con {F5} non si tocca.", "It has its own file: the game saved with {F5} is never touched."}, 0, 2, 1, 1, "", {{"mai", "never"}, {"ogni mattina", "every morning"}, {"dopo ogni scelta", "after every choice"}}},
      {avvio, "gioco.avvio", gioco, {"All’avvio", "At launch"}, {"Una pellicola nuova, oppure da dove si era rimasti col salvataggio automatico.", "A new reel, or where the autosave left off."}, 0, 1, 1, 0, "", {{"pellicola nuova", "new reel"}, {"da dove ero", "where I left off"}}},
      {ferma, "gioco.ferma", gioco, {"Fuori dalla finestra", "When unfocused"}, {"Che cosa fanno i minigiochi in tempo reale quando si passa a un’altra finestra.", "What real-time minigames do when you switch to another window."}, 0, 1, 1, 1, "", {{"continuano", "keep going"}, {"si fermano", "pause"}}},
      {ripesca, "", gioco, {"Riprendi l’automatico", "Load the autosave"}, {"Torna all’ultimo salvataggio automatico. La partita di adesso si perde, se non è salvata.", "Goes back to the last autosave. The current game is lost unless you saved it."}, 0, 0, 1, 0, "", {}, true},

      {testi_chiari, "interfaccia.testi", interfaccia, {"Testi ad alto contrasto", "High-contrast text"}, {"Scritte più chiare, riquadri più scuri e bordi più netti.", "Brighter text, darker panels and sharper borders."}, 0, 1, 1, 0, "", SI},
      {annunci, "interfaccia.annunci", interfaccia, {"Annunci degli obiettivi", "Achievement notices"}, {"Il cartellino quando se ne ottiene uno. Spento, si ottengono lo stesso.", "The card shown when you earn one. If off, you still earn them."}, 0, 1, 1, 1, "", SI},
      {avvisi, "interfaccia.avvisi", interfaccia, {"Durata degli avvisi", "Message duration"}, {"Quanto restano sullo schermo avvisi e annunci.", "How long messages and notices stay on screen."}, 1, 4, 1, 2, "", {{"breve", "short"}, {"normale", "normal"}, {"lunga", "long"}, {"molto lunga", "very long"}}},
      {sigle, "interfaccia.sigle", interfaccia, {"Tasti nei testi", "Keys in texts"}, {"Quali nomi scrivere nei suggerimenti. Automatico: quelli dell’ultimo comando usato.", "Which names hints use. Automatic: those of the last device you touched."}, 0, 2, 1, 0, "", {{"automatico", "automatic"}, {"tastiera", "keyboard"}, {"gamepad", "gamepad"}}},
      {mirino, "interfaccia.mirino", interfaccia, {"Mirino", "Crosshair"}, {"Quanto è grande quando si spara alla formica.", "How big it is when you shoot at the ant."}, 1, 3, 1, 1, "", {{"piccolo", "small"}, {"medio", "medium"}, {"grande", "large"}}},
      {puntatore, "interfaccia.puntatore", interfaccia, {"Puntatore del mouse", "Mouse pointer"}, {"Si può far sparire quando non lo si muove per tre secondi.", "It can disappear when it hasn’t moved for three seconds."}, 0, 1, 1, 0, "", {{"sempre", "always"}, {"sparisce da fermo", "hides when still"}}},
      {fluido, "interfaccia.fluido", interfaccia, {"Movimento fluido", "Smooth motion"}, {"Fra un passo e l’altro si disegnano quelli di mezzo. Spento, il gioco va a scatti come nel 1989.", "Draws the in-between frames. When off, the game steps along as in 1989."}, 0, 1, 1, 1, "", SI},
  };
  return v;
}

const Impostazioni::Riga& Impostazioni::riga(V v) { return righe()[static_cast<std::size_t>(v)]; }

Impostazioni::Impostazioni() { for (const Riga& r : righe()) v_[r.v] = r.serie; }

void Impostazioni::metti(V x, int n) { const Riga& r = riga(x); v_[x] = std::clamp(n, r.da, r.a); }

int Impostazioni::percento() const { return std::array{25, 50, 75, 100, 125, 150, 200}[static_cast<std::size_t>(v_[velocita])]; }

std::string Impostazioni::valore(const Riga& r, int v, bool it) {
  if (r.azione) return "";
  if (!r.scelte.empty()) return r.scelte[static_cast<std::size_t>(v - r.da)][it ? 0 : 1];
  return std::to_string(v) + (*r.unita ? r.unita : "");
}

std::string Impostazioni::scrivi() const {
  std::string s = "# Le impostazioni di Segnale 57. Si cambiano dal gioco, con F10.\n";
  for (const Riga& r : righe()) if (!r.azione && !del_suono(r.v)) s += std::string(r.chiave) + " " + std::to_string(v_[r.v]) + "\n";
  return s + tasti.scrivi();
}

void Impostazioni::leggi(const std::string& testo) {
  std::istringstream f(testo);
  for (std::string r; std::getline(f, r);) {
    if (r.empty() || r[0] == '#' || tasti.leggi(r)) continue;
    std::istringstream q(r);
    std::string k; int v = 0;
    if (q >> k >> v) for (const Riga& g : righe()) if (!g.azione && !del_suono(g.v) && k == g.chiave) metti(g.v, v);
  }
}

std::array<int, 4> Impostazioni::riquadro(int modo, int w, int h) {
  if (modo == stirata) return {0, 0, w, h};
  int a = w, b = h;
  const int k = std::min(w / LARGO, h / ALTO);
  if (modo == multipli && k >= 1) { a = LARGO * k; b = ALTO * k; }
  else if (static_cast<long>(w) * ALTO > static_cast<long>(h) * LARGO) a = static_cast<int>(std::lround(static_cast<double>(h) * LARGO / ALTO));
  else b = static_cast<int>(std::lround(static_cast<double>(w) * ALTO / LARGO));
  return {(w - a) / 2, (h - b) / 2, a, b};
}

void Impostazioni::correggi(Tavolozza& p) const {
  if (v_[testi_chiari]) for (const auto& [c, v] : std::initializer_list<std::pair<Tinta, std::uint32_t>>{{CREMA, 0xffffff}, {SPENTO, 0xe6dccb}, {NOTTE, 0x08070c}, {BUIO, 0x000000}, {TASTO, 0x14111a}, {BORDO, 0xb096a4}, {ROSSO, 0xff8a70}, {AMBRA, 0xffc878}, {VIOLA, 0xdcc6ff}}) p[c] = v;
  if (v_[luminosita] == 100 && v_[contrasto] == 100 && v_[saturazione] == 100 && v_[gamma] == 100 && !v_[occhi]) return;
  const double l = v_[luminosita] / 100., c = v_[contrasto] / 100., s = v_[saturazione] / 100., g = 100. / v_[gamma];
  for (auto& q : p) {
    std::array<double, 3> k{static_cast<double>(q >> 16 & 255) / 255, static_cast<double>(q >> 8 & 255) / 255, static_cast<double>(q & 255) / 255};
    if (v_[occhi]) {                                             // quello che quell'occhio non distingue si sposta sugli altri due colori
      const auto [r, v, b] = k;
      if (v_[occhi] == 1) { const double e = r - (.567 * r + .433 * v); k = {r, v + .7 * e, b + .7 * e}; }
      else if (v_[occhi] == 2) { const double e = v - (.558 * r + .442 * v); k = {r - .7 * e, v, b + .7 * e}; }
      else { const double e = b - (.433 * v + .567 * b); k = {r + .7 * e, v + .35 * e, b}; }
    }
    const double grigio = .299 * k[0] + .587 * k[1] + .114 * k[2];
    std::uint32_t o = 0;
    for (double v : k) {
      v = grigio + (v - grigio) * s;
      v = std::pow(std::clamp(((v - .5) * c + .5) * l, 0., 1.), g);
      o = o << 8 | static_cast<std::uint32_t>(std::lround(v * 255));
    }
    q = o;
  }
}
