// Musica, annali e obiettivi: le tre pagine che restano fra una pellicola e l'altra, e chi le tiene aggiornate mentre si gioca.
#include <algorithm>
#include <cmath>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <iterator>

#include "app/gioco.hpp"

using namespace nucleo;
using namespace grafica;

namespace {
std::string n(long v) { return std::to_string(v); }
std::size_t u(int i) { return static_cast<std::size_t>(i); }
std::string oggi() { const std::time_t t = std::time(nullptr); std::array<char, 16> b{}; std::strftime(b.data(), b.size(), "%Y-%m-%d", std::localtime(&t)); return b.data(); }
std::string durata(long secondi) { return secondi >= 3600 ? n(secondi / 3600) + " h " + n(secondi / 60 % 60) + " min" : secondi >= 60 ? n(secondi / 60) + " min" : n(secondi) + " s"; }
// Prima il file nuovo per intero, poi il cambio di nome
void scrivi_file(const std::string& nome, const std::string& testo) {
  { std::ofstream f(nome + ".nuovo"); f << testo; if (!f.flush()) return; }
  std::error_code e;
  std::filesystem::rename(nome + ".nuovo", nome, e);
}
constexpr int REGOLE = 8, CELLA = 55, COLONNE = 11;
// nella tavolozza delle icone, un tono chiaro di ogni metallo
constexpr std::array<Colore, 4> GRADI{37, 45, 29, 53};
constexpr std::array<std::array<const char*, 2>, 4> NOMI_GRADI{{{"Bronzo", "Bronze"}, {"Argento", "Silver"}, {"Oro", "Gold"}, {"Platino", "Platinum"}}};
}  // namespace

// ---- Quello che resta su disco -------------------------------------------------------------------------------------

void Gioco::leggi_permanenti(const std::string& guida) {
  if (!file_.empty()) {
    if (std::ifstream f(file_ + ".annali"); f) annali_.leggi_testo({std::istreambuf_iterator<char>(f), {}});
    if (std::ifstream f(base_ + ".impostazioni"); f) imp_.leggi({std::istreambuf_iterator<char>(f), {}});
    t_.italiano = imp_.di(Impostazioni::lingua) == 0;
    std::ifstream f(base_ + ".ascolto");
    std::string firma; int versione = 0; Ascolto a;
    if (f >> firma >> versione && firma == "ascolto57" && versione == 1) {
      bool bene = true;
      for (int& v : a.volumi) bene = bene && f >> v && v >= 0 && v <= 10;
      if (bene && f >> a.versione >> a.modo && a.versione >= 0 && a.versione <= 1 && a.modo >= 0 && a.modo <= 2) ascolto_ = a;
    }
  }
  ++annali_.avvii;
  if (!mod_.prudenza().empty()) avvisa(T("L’ultima volta il gioco si è fermato con le mod accese: ora sono tutte spente (", "Last time the game stopped with mods on: they are all off now (") + mod_.prudenza() + ")");
  std::ifstream g(guida);
  for (std::string r; std::getline(g, r);) {
    std::array<std::string, 3> c; std::istringstream q(r);
    if (!std::getline(q, c[0], '\t') || !std::getline(q, c[1], '\t') || !std::getline(q, c[2])) continue;
    for (std::size_t i = 0; i <= Catalogo::GENERI; ++i) if (c[0] == (i < Catalogo::GENERI ? Catalogo::generi()[i][0] : "inizio")) guide_[i] = {c[1], c[2]};
  }
}

void Gioco::scrivi_ascolto() const {
  if (base_.empty()) return;
  std::string s = "ascolto57 1";
  for (const int v : ascolto_.volumi) s += " " + n(v);
  scrivi_file(base_ + ".ascolto", s + " " + n(ascolto_.versione) + " " + n(ascolto_.modo) + "\n");
}

void Gioco::scrivi_annali() const { if (!file_.empty()) scrivi_file(file_ + ".annali", annali_.scrivi()); }

void Gioco::congeda() {
  sorveglia();
  if (imp_.di(Impostazioni::da_solo) && !file_.empty() && !c_.stato().registro.empty()) salva_in(file_ + ".auto");
  scrivi_annali();
}

void Gioco::archivia() {
  if (annali_.archivia(c_, secondi_t_ / 25, oggi())) scrivi_annali();
  secondi_t_ = 0;
}

Annali::Conto Gioco::raccolte() const {
  Annali::Conto q;
  q["foto"] = static_cast<long>(album_.size());
  for (const auto& [id, voto] : album_) q["stelle"] += voto;
  for (int i = 1; i < LUOGHI; ++i) q["passaporto"] += passaporto_.visti[u(i)] > 0;
  for (const Ruolino& r : ruolino_) q["carri"] += r.uccise;
  for (const Firma& f : firme_) q["firme"] += f.salvi > 0;
  return q;
}

// Il minigioco aperto, con un voto da 0 a 100 per chi ce l'ha fatta
std::optional<std::pair<Annali::Prova, const void*>> Gioco::prova_in_corso() const {
  const auto fai = [&](int gioco, int esito, double voto, const void* chi, bool finito) {
    return std::optional{std::pair{Annali::Prova{gioco, esito, esito == 1 ? std::clamp(static_cast<int>(std::lround(voto)), 1, 100) : 0, libera_}, finito ? chi : nullptr}};
  };
  if (nido_) { const auto& s = nido_->stato(); return fai(Annali::discesa, s.esito == 1, 100. * s.vita / std::max(1, 4 + s.bonus), &*nido_, s.esito); }
  if (fuga_) { const auto& s = fuga_->stato(); return fai(Annali::fuga, s.esito > 0, 100 - s.fermi * 30 - std::max(0, s.mosse - 20) + (s.kit ? 10 : 0), &*fuga_, s.esito); }
  if (sfida_) { const auto& s = sfida_->stato(); return fai(Annali::sfida, s.esito == 1, 100. * sfida_->telemetria().in_fascia / std::max(1, s.tempo), &*sfida_, s.esito); }
  if (duello_) { const auto& s = duello_->stato(); return fai(Annali::duello, s.esito == 2 ? 2 : s.esito == 1, 100. * s.vita[0] / Lame::VITA, &*duello_, s.esito); }
  if (fuoco_ && capitolo_ == 2) { const auto& s = fuoco_->stato(); const auto& r = fuoco_->cronaca(); return fai(Annali::incendio, s.esito == 1, 100. * r.a_segno / std::max(1, r.a_segno + r.a_vuoto), &*fuoco_, s.esito); }
  if (volo_ && !volo_->libero()) { const auto& s = volo_->stato(); return fai(Annali::volo, s.esito == 1, 40 + 60. * s.serbatoio / std::max(1, s.capacita), &*volo_, s.esito); }
  if (fronte_ && schiera_ >= 1) { const auto& s = fronte_->stato(); return fai(Annali::convoglio, s.esito == CONVOGLIO_SALVO ? 1 : s.esito == CONVOGLIO_FERITO ? 2 : 0, 100. * (s.corazza[0] + s.corazza[1] + s.corazza[2]) / (3 * Fronte::CORAZZA), &*fronte_, s.esito); }
  if (soccorso_ && rientro_ >= 1) { const auto& s = soccorso_->stato(); return fai(Annali::soccorso, s.esito == SOCCORSO_RIUSCITO, 20. * s.salute + 40. * (Soccorso::PASSI - s.turno) / Soccorso::PASSI, &*soccorso_, s.esito); }
  return {};
}

void Gioco::sorveglia() {
  const auto p = prova_in_corso();
  if (!p) lenta_ = false;
  if (!p || !p->second) provato_gioco_ = nullptr;
  else if (p->second != provato_gioco_) {
    provato_gioco_ = p->second;
    Annali::Prova q = p->first; q.lenta = std::exchange(lenta_, false);
    annali_.segna(q); controllato_.clear(); controllo_t_ = 0;
  }
  if (controllo_t_ > 0) return;
  controllo_t_ = 25;
  if (c_.stato().fase == Fase::conclusa && !annali_.archiviata(c_)) archivia();
  const auto r = raccolte();
  std::string chiave = n(c_.stato().seme) + "/" + n(static_cast<long>(c_.stato().registro.size())) + "/" + n(static_cast<long>(annali_.storia.size()));
  for (const auto& [k, v] : r) chiave += "/" + n(v);
  for (const auto& q : annali_.primato) chiave += "/" + n(q.riuscite);
  if (chiave == controllato_) return;
  controllato_ = chiave;
  const auto totali = annali_.totali(c_, r), primati = annali_.primati(c_, r);
  bool nuovi = false;
  for (std::size_t i = 0; i < medaglie_.elenco().size(); ++i) {
    const Obiettivo& o = medaglie_.elenco()[i];
    if (annali_.ottenuti.contains(o.id) || medaglie_.valore(o, totali, primati) < o.soglia) continue;
    annali_.ottenuti[o.id] = oggi(); annunci_.push_back(i); nuovi = true;
  }
  if (nuovi) scrivi_annali();
}

// ---- La musica -----------------------------------------------------------------------------------------------------

float Gioco::guadagno(Volume v) const {
  const auto k = [&](int i) { return std::pow(static_cast<float>(ascolto_.volumi[u(i)]) / 8, 1.7f); };
  return k(generale) * (v == generale ? 1 : k(v)) * (v == musica_v && pausa_ && disco_ < 0 ? .45f : 1) * (v == musica_v ? .8f : 1);
}

int Gioco::brano_adatto(bool& chiave) const {
  const auto di = [](const char* s) { return Musica::numero(s); };
  const Stato& s = c_.stato();
  chiave = true;
  if (nido_) return di("generic3");
  if (fuga_) return di("hospital");
  if (sfida_) return di("ice");
  if (duello_) return di("fight");
  if (foglietto_ >= 0) return di(luogo_corrente() == 27 ? "ida" : "generic1");      // la sala di Nettuno, e quello che le gira intorno
  if (capitolo_ >= 0) return di("generic2");
  if (tappa_ >= 0 || rientro_ >= 0) return di("overhead2");
  if (schiera_ >= 0) return di("military");
  if (vista_ == Vista::menu || vista_ == Vista::prove) return di("maintitle");
  if (s.fase == Fase::conclusa) return di("end");
  if (s.notte) return di("windmusic");
  if (c_.ricoverato()) return di("hospital");
  if (c_.interruzione()) return di("generic0");
  if (s.fase == Fase::prova || s.fase == Fase::finale) return di("generic4");
  chiave = false;
  if (vista_ == Vista::elmer) return di("elmer");
  if (vista_ == Vista::paese) return di(scheda_ == Scheda::roghi ? "generic2" : scheda_ == Scheda::prove || scheda_ == Scheda::ombre ? "ida" : "generic1");
  if (vista_ != Vista::scena) return di("map");
  if (s.visita) return di("generic1");
  switch (luogo_corrente()) {
    case 6: case 7: case 8: return di("farmers");
    case 9: case 10: case 11: case 16: return di("generic0");
    case 22: return di("military");
    case 23: return di("ida");
    case 30: return di("hospital");
    case 31: return di("elmer");
    default: break;
  }
  if (c_.danno_previsto() > 0 && s.distretti[u(s.turno().zona)] <= 1) return di("generic2");
  return di(s.ora < 15 ? "map" : "generic1");
}

void Gioco::passo_musica() {
  if (controllo_t_) --controllo_t_;
  ++secondi_t_;
  const auto p = prova_in_corso();
  const auto pagina = vista_ == Vista::mappa || vista_ == Vista::elmer || vista_ == Vista::radio ? int{Annali::valle} : vista_ == Vista::paese ? int{Annali::paese} : vista_ != Vista::scena ? int{Annali::pagine} : c_.stato().notte ? int{Annali::notte} : c_.stato().visita ? int{Annali::visita} : int{Annali::scena};
  ++annali_.tempo[u(p ? p->first.gioco : tappa_ >= 0 ? int{Annali::volo} : pagina)];
  if (secondi_t_ % 7500 == 0) scrivi_annali();
  if (vista_ == Vista::medaglie) { annunci_.clear(); annuncio_t_ = 0; }                              // le si sta già guardando
  else if (foglio_ != Foglio::nessuno || vista_ == Vista::annali || vista_ == Vista::musica) {}                                     // aspetta: coprirebbe la pagina
  else if (annuncio_t_) { if (!--annuncio_t_) annunci_.erase(annunci_.begin()); }
  else if (!annunci_.empty() && !imp_.di(Impostazioni::annunci)) annunci_.clear();
  else if (!annunci_.empty()) { annuncio_t_ = durata_avviso(125); suoni_.push_back("suono/elbell"); }

  const auto versione = static_cast<Musica::Versione>(ascolto_.versione);
  if (disco_ >= 0) { musica_.suona(disco_, versione); voluto_ = -2; return; }
  bool chiave = false;
  int b = brano_adatto(chiave);
  if (vista_ == Vista::musica || vista_ == Vista::annali || vista_ == Vista::medaglie) { b = voluto_ == -2 ? b : voluto_; chiave = true; }      // si continua a sentire quello di prima
  if (ascolto_.modo == 2 && !chiave) b = -1;
  if (b != voluto_) {                                             // una pagina sfogliata in fretta non cambia disco
    if (voluto_t_ == 0 && voluto_ != -2 && !p) voluto_t_ = 40;
    if (voluto_t_ > 0 && --voluto_t_ > 0) return;
    voluto_ = b; silenzio_ = 0; voluto_t_ = 0;
  } else voluto_t_ = 0;
  if (ascolto_.modo != 1 || b < 0) { musica_.suona(b, versione); return; }
  if (silenzio_ > 0) { if (--silenzio_ == 0) musica_.suona(-1, versione); return; }
  if (musica_.brano() == b && musica_.finito()) { silenzio_ = 25 * 45; return; }
  musica_.suona(b, versione, 2);
}

void Gioco::apri_pagina(Vista v) {
  if (vista_ != Vista::musica && vista_ != Vista::annali && vista_ != Vista::medaglie) da_pagina_ = vista_;
  vista_ = v; scelta_ = 0; scorri_ = 0;
  suoni_.push_back("suono/click");
}

void Gioco::regola(int q, int d) {
  if (q < VOLUMI) ascolto_.volumi[u(q)] = std::clamp(ascolto_.volumi[u(q)] + d, 0, 10);
  else if (q == VOLUMI) ascolto_.versione ^= 1;
  else if (q == VOLUMI + 1) ascolto_.modo = (ascolto_.modo + d + 3) % 3;
  else ascolto_ = {};
  silenzio_ = 0;
  if (q == generale || q == effetti) suoni_.push_back("suono/click");
  scrivi_ascolto();
}

std::vector<Gioco::Voce> Gioco::voci_musica() {
  std::vector<Voce> v;
  const std::array<std::array<const char*, 2>, REGOLE> nomi{{{T("Generale", "Master"), T("Alza o abbassa tutto insieme.", "Turns everything up or down at once.")},
      {T("Musica", "Music"), T("Solo i brani. In pausa scendono da soli.", "The pieces only. They get quieter on pause.")},
      {T("Effetti", "Effects"), T("Spari, campanelli, porte, passi.", "Gunshots, bells, doors, footsteps.")},
      {T("Motore", "Engine"), T("Il camion nelle sfide con Ice.", "The truck in the duels with Ice.")},
      {T("Ambiente", "Ambience"), T("Fuoco, elica e rumori di fondo.", "Fire, propeller and background noise.")},
      {T("Versione", "Version"), T("Amiga: gli spartiti e i campioni originali. DOS: i MIDI per la Roland MT-32, con strumenti sintetizzati dal motore.", "Amiga: the original scores and samples. DOS: the Roland MT-32 MIDI files, on instruments synthesized by the engine.")},
      {T("Quando suona", "When it plays"), T("Sempre; due giri e poi quarantacinque secondi di silenzio; oppure solo nei minigiochi e nei momenti importanti.", "Always; twice, then forty-five seconds of silence; or only in minigames and key moments.")},
      {T("Riporta tutto com’era", "Restore defaults"), T("Volumi, versione e modo tornano quelli di partenza.", "Volumes, version and mode go back to their defaults.")}}};
  for (int i = 0; i < REGOLE; ++i) v.push_back({nomi[u(i)][0], nomi[u(i)][1], [this, i] { regola(i, i < VOLUMI ? (mx_ < 250 ? -1 : 1) : 1); }, CREMA});
  for (int i = 0; i < Musica::BRANI; ++i) {
    const auto& b = Musica::brani()[u(i)];
    v.push_back({T(b.it, b.en), T(b.dove, b.where) + std::string(ascolto_.versione == Musica::dos && !musica_.ha(i, Musica::dos) ? T(". Solo su Amiga", ". Amiga only") : ""), [this, i] { disco_ = disco_ == i ? -1 : i; }, CREMA});
  }
  return v;
}

void Gioco::premi_musica(Tasto k) {
  constexpr int TUTTE = REGOLE + Musica::BRANI;
  if (k == Tasto::esc || k == Tasto::musica) { vista_ = da_pagina_; scelta_ = 0; return; }
  if (k == Tasto::annali || k == Tasto::obiettivi) { apri_pagina(k == Tasto::annali ? Vista::annali : Vista::medaglie); return; }
  if (k == Tasto::giu) scelta_ = (scelta_ + 1) % TUTTE;
  if (k == Tasto::su) scelta_ = (scelta_ + TUTTE - 1) % TUTTE;
  if (k == Tasto::mappa) scelta_ = scelta_ < REGOLE ? REGOLE + std::max(0, musica_.brano()) : 0;
  if ((k == Tasto::sinistra || k == Tasto::destra) && scelta_ < REGOLE - 1) regola(scelta_, k == Tasto::destra ? 1 : -1);
  if (k == Tasto::invio || k == Tasto::spazio) {
    if (scelta_ >= REGOLE) disco_ = disco_ == scelta_ - REGOLE ? -1 : scelta_ - REGOLE;
    else regola(scelta_, 1);
  }
}

void Gioco::vista_musica(Tela& t) {
  titolo(t, T("Musica e suoni", "Music and sound"));
  zone_.back().fai = [this] { vista_ = da_pagina_; scelta_ = 0; };
  const auto v = voci_musica();
  scelta_ = std::clamp(scelta_, 0, static_cast<int>(v.size()) - 1);
  constexpr int X = 16, W = 440, D = 480, DW = 464;
  for (int i = 0; i < REGOLE; ++i) {
    const int y = 56 + i * 30;
    bottone(t, X, y, W, 26, v[u(i)], i, false);
    if (i < VOLUMI) {
      const int q = ascolto_.volumi[u(i)];
      for (int k = 0; k < 10; ++k) { const int h = 5 + k; t.rettangolo(X + 176 + k * 19, y + 20 - h, 15, h, k < q ? (k < 8 ? ACQUA : AMBRA) : BORDO); }
      medio_.a_destra(t, X + W - 12, y + 5, q ? n(q) : std::string(T("muto", "mute")), q ? CREMA : ROSSO);
    } else if (i < REGOLE - 1) medio_.a_destra(t, X + W - 12, y + 5, i == VOLUMI ? (ascolto_.versione ? T("DOS, Roland MT-32", "DOS, Roland MT-32") : T("Amiga, Aegis Sonix", "Amiga, Aegis Sonix")) : ascolto_.modo == 0 ? T("sempre", "always") : ascolto_.modo == 1 ? T("con pause", "with breaks") : T("scene chiave", "key scenes"), AMBRA);
  }
  piccolo_.paragrafo(t, X, 302, W, v[u(scelta_)].nota, SPENTO, 3);
  // quello che si sta sentendo: titolo, onda, una lancetta per canale
  const int b = musica_.brano();
  t.rettangolo(X, 350, W, 174, BUIO); t.cornice(X, 350, W, 174, BORDO);
  medio_.scrivi(t, X + 12, 358, b < 0 ? T("Silenzio", "Silence") : T(Musica::brani()[u(b)].it, Musica::brani()[u(b)].en), AMBRA);
  if (b >= 0) { const long s = static_cast<long>(musica_.secondi()); piccolo_.a_destra(t, X + W - 12, 360, n(s / 60) + ":" + (s % 60 < 10 ? "0" : "") + n(s % 60), SPENTO); }
  const auto& o = musica_.onda();
  t.rettangolo(X + 12, 420, W - 24, 1, BORDO);
  int prima = 420;
  for (int i = 0; i < W - 24; ++i) {
    const int y = 420 - static_cast<int>(std::clamp(o[u(i + 40)], -1.f, 1.f) * 36);
    t.rettangolo(X + 12 + i, std::min(prima, y), 1, std::abs(y - prima) + 2, ACQUA);
    prima = y;
  }
  const int canali = ascolto_.versione == Musica::dos && musica_.ha(b, Musica::dos) ? 12 : 4, largo = (W - 24) / canali;
  for (int c = 0; c < canali; ++c) {
    const int k = std::clamp(static_cast<int>(musica_.livelli()[u(c)] * (canali == 4 ? 26 : 60)), 0, 12);
    for (int j = 0; j < 12; ++j) t.rettangolo(X + 12 + c * largo, 514 - j * 4, largo - 4, 3, j < k ? (j < 8 ? VERDE : j < 10 ? AMBRA : ROSSO) : TASTO);
  }
  // il giradischi
  medio_.scrivi(t, D, 54, T("Giradischi", "Jukebox"), AMBRA);
  piccolo_.a_destra(t, D + DW, 56, disco_ < 0 ? T("la musica segue la scena", "music follows the scene") : T("di nuovo {Invio}: torna alla scena", "{Enter} again: back to the scene"), SPENTO);
  for (int i = 0; i < Musica::BRANI; ++i) {
    const int y = 76 + i * 26;
    const bool solo = ascolto_.versione == Musica::dos && !musica_.ha(i, Musica::dos);
    Voce q = v[u(REGOLE + i)];
    if (disco_ == i) q.tinta = AMBRA; else if (solo) q.tinta = SPENTO;
    bottone(t, D, y, DW, 23, q, REGOLE + i, false);
    if (b == i) for (int k = 0; k < 3; ++k) { const int h = 3 + (battito_ / 3 + k * 5) % 9; t.rettangolo(D + DW - 20 + k * 5, y + 17 - h, 3, h, VERDE); }
    piccolo_.a_destra(t, D + DW - 28, y + 5, q.nota, SPENTO);
  }
}

// ---- Gli annali ----------------------------------------------------------------------------------------------------

void Gioco::premi_annali(Tasto k) {
  if (k == Tasto::esc || k == Tasto::annali || k == Tasto::invio) { vista_ = da_pagina_; scelta_ = 0; return; }
  if (k == Tasto::musica || k == Tasto::obiettivi) { apri_pagina(k == Tasto::musica ? Vista::musica : Vista::medaglie); return; }
  const int prima = linguetta_;
  if (k == Tasto::destra || k == Tasto::mappa) linguetta_ = (linguetta_ + 1) % 5;
  if (k == Tasto::sinistra) linguetta_ = (linguetta_ + 4) % 5;
  if (k >= Tasto::n1 && k <= Tasto::n5) linguetta_ = static_cast<int>(k) - static_cast<int>(Tasto::n1);
  if (linguetta_ != prima) scorri_ = 0;
  if (k == Tasto::giu) ++scorri_;
  if (k == Tasto::su) scorri_ = std::max(0, scorri_ - 1);
}

void Gioco::vista_annali(Tela& t) {
  titolo(t, T("Annali e statistiche", "Records and statistics"));
  zone_.back().fai = [this] { vista_ = da_pagina_; scelta_ = 0; };
  const std::array<const char*, 5> nomi{T("Questa pellicola", "This reel"), T("Tutte le pellicole", "All reels"), T("Totali e primati", "Totals and records"), T("Minigiochi", "Minigames"), T("Il tuo tempo", "Your time")};
  for (int i = 0; i < 5; ++i) {
    bottone(t, 16 + i * 187, 50, 180, 24, {n(i + 1) + " " + nomi[u(i)], "", [this, i] { linguetta_ = i; scorri_ = 0; }, i == linguetta_ ? AMBRA : CREMA}, -1, false);
    if (i == linguetta_) t.rettangolo(16 + i * 187, 74, 180, 2, AMBRA);
  }
  switch (linguetta_) {
    case 0: annali_giorni(t); break;
    case 1: annali_storia(t); break;
    case 2: annali_totali(t); break;
    case 3: annali_giochi(t); break;
    default: annali_tempo(t); break;
  }
}

// Sei riquadri con gli stessi quindici giorni in orizzontale: passando col mouse si legge il giorno in tutti
void Gioco::annali_giorni(Tela& t) {
  const Stato& s = c_.stato();
  if (giornate_n_ != s.registro.size() || giornate_di_ != Annali::impronta(s.registro, s.seme, ~std::size_t{0})) {
    giornate_ = Annali::giornate(a_.orari(), c_);
    giornate_n_ = s.registro.size(); giornate_di_ = Annali::impronta(s.registro, s.seme, ~std::size_t{0});
  }
  medio_.scrivi(t, 16, 84, T("Pellicola ", "Reel ") + n(s.seme) + " · " + T("giorno ", "day ") + n(s.giorno + 1) + "/15 · " + n(static_cast<long>(s.registro.size())) + T(" scelte", " choices") + " · " + durata(secondi_t_ / 25), CREMA);
  medio_.a_destra(t, LARGO - 16, 84, T("Punteggio: ", "Score: ") + n(Annali::punti(c_)), AMBRA);
  if (giornate_.empty()) { medio_.al_centro(t, LARGO / 2, 260, T("Le curve cominciano dalla prima scelta.", "The charts start with your first choice."), SPENTO); return; }
  using G = Annali::Giornata;
  struct Linea { std::string nome; Colore tinta; std::function<int(const G&)> f; };
  struct Riquadro { const char* nome; bool barre; int minimo; std::vector<Linea> linee; };
  const std::array<Riquadro, 6> r{{
      {T("Distretti", "Districts"), false, 4, {{area(0), ACQUA, [](const G& g) { return g.distretti[0]; }}, {area(1), AMBRA, [](const G& g) { return g.distretti[1]; }}, {area(2), VIOLA, [](const G& g) { return g.distretti[2]; }}}},
      {T("Danni della notte", "Night damage"), true, 3, {{T("punti persi", "points lost"), ROSSO, [](const G& g) { return g.danno; }}}},
      {T("Fiducia e cariche", "Trust and charges"), false, 10, {{T("fiducia", "trust"), ACQUA, [](const G& g) { return g.fiducia; }}, {T("cariche", "charges"), AMBRA, [](const G& g) { return g.cariche; }}}},
      {T("Emergenze", "Emergencies"), true, 3, {{T("risolte", "solved"), VERDE, [](const G& g) { return g.emergenze; }}, {T("perse", "lost"), ROSSO, [](const G& g) { return g.perse; }}}},
      {T("Minuti al volante", "Minutes at the wheel"), true, 60, {{T("minuti", "minutes"), AMBRA, [](const G& g) { return g.minuti; }}}},
      {T("Il paese", "The town"), false, 10, {{T("umore", "mood"), VERDE, [](const G& g) { return g.umore; }}, {T("tensione", "tension"), ROSSO, [](const G& g) { return g.tensione; }}}},
  }};
  constexpr int W = 300, H = 192, PASSO = 17;
  int giorno = -1;
  for (int q = 0; q < 6; ++q) { const int px = 16 + q % 3 * 314 + 32, py = 110 + q / 3 * 206; if (mx_ >= px && mx_ < px + 15 * PASSO && my_ >= py && my_ < py + H) giorno = (mx_ - px) / PASSO; }
  if (giorno >= static_cast<int>(giornate_.size())) giorno = -1;
  for (int q = 0; q < 6; ++q) {
    const Riquadro& k = r[u(q)];
    const int X = 16 + q % 3 * 314, Y = 110 + q / 3 * 206, fondo = Y + H - 24, alto = H - 70, px = X + 32;
    t.rettangolo(X, Y, W, H, BUIO); t.cornice(X, Y, W, H, BORDO);
    medio_.scrivi(t, X + 8, Y + 5, k.nome, CREMA);
    int massimo = k.minimo, minimo = 0;
    for (const auto& g : giornate_) for (const auto& l : k.linee) { massimo = std::max(massimo, l.f(g)); minimo = std::min(minimo, l.f(g)); }
    const auto dove = [&](int v) { return fondo - (v - minimo) * alto / std::max(1, massimo - minimo); };
    for (const int v : {minimo, massimo}) { t.rettangolo(px, dove(v), 15 * PASSO, 1, TASTO_VIVO); piccolo_.a_destra(t, px - 5, dove(v) - 7, n(v), SPENTO); }
    if (minimo < 0) t.rettangolo(px, dove(0), 15 * PASSO, 1, BORDO);
    int lx = X + 8;
    const auto& mostrata = giornate_[giorno < 0 ? giornate_.size() - 1 : u(giorno)];
    for (const auto& l : k.linee) { t.rettangolo(lx, Y + 29, 7, 7, l.tinta); lx = piccolo_.scrivi(t, lx + 10, Y + 25, l.nome + " " + n(l.f(mostrata)), giorno < 0 ? SPENTO : CREMA) + 7; }
    if (giorno >= 0) t.rettangolo(px + giorno * PASSO, Y + 44, PASSO, fondo - Y - 43, TASTO);
    const int m = static_cast<int>(k.linee.size());
    for (int j = 0; j < m; ++j) {
      int py = 0;
      for (int i = 0; i < static_cast<int>(giornate_.size()); ++i) {
        const int y = dove(k.linee[u(j)].f(giornate_[u(i)])), x = px + i * PASSO;
        const Colore c = k.linee[u(j)].tinta;
        if (k.barre) { const int w = (PASSO - 3) / m; if (fondo > y) t.rettangolo(x + 1 + j * w, y, w - (m > 1), fondo - y, c); }
        else {                                                     // linee sovrapposte: ognuna un pixel più in basso, così si vedono tutte
          const int yy = y + j * 2 - m + 1;
          if (i) for (int a = 0; a <= PASSO; ++a) t.rettangolo(x + PASSO / 2 - PASSO + a, py + (yy - py) * a / PASSO, 1, 2, c);
          t.rettangolo(x + PASSO / 2 - 2, yy - 1, 5, 4, c);
          py = yy;
        }
      }
    }
    t.rettangolo(px, fondo, 15 * PASSO, 1, BORDO);
    for (const int i : {0, 4, 9, 14}) piccolo_.al_centro(t, px + i * PASSO + PASSO / 2, fondo + 5, n(i + 1), i == giorno ? CREMA : SPENTO);
  }
  piccolo_.scrivi(t, 16, 519, giorno < 0 ? std::string(T("Passa il mouse su un giorno per leggerlo in tutti i riquadri.", "Hover over a day to read it in every chart.")) : T("Giorno ", "Day ") + n(giorno + 1) + ": " + n(giornate_[u(giorno)].scelte) + T(" scelte.", " choices."), SPENTO);
}

void Gioco::annali_storia(Tela& t) {
  const auto& v = annali_.storia;
  long finite = 0; int meglio = 0;
  for (const auto& p : v) { finite += p.finale >= 0; if (p.finale >= 0) meglio = std::max(meglio, p.punti); }
  medio_.scrivi(t, 16, 84, T("Finite: ", "Finished: ") + n(finite) + "   " + T("Lasciate a metà: ", "Left unfinished: ") + n(static_cast<long>(v.size()) - finite), CREMA);
  if (v.empty()) { medio_.al_centro(t, LARGO / 2, 260, T("Qui restano tutte le pellicole che finisci o lasci a metà.", "Every reel you finish or leave unfinished is kept here."), SPENTO); return; }
  constexpr int RIGHE = 20;
  scorri_ = std::clamp(scorri_, 0, std::max(0, static_cast<int>(v.size()) - RIGHE));
  constexpr std::array<int, 10> A{16, 112, 200, 452, 508, 596, 668, 740, 806, 944};
  const std::array<const char*, 10> capi{T("Data", "Date"), T("Pellicola", "Reel"), T("Finale", "Ending"), T("Giorno", "Day"), T("Notti", "Nights"), T("Distretti", "Districts"), T("Fiducia", "Trust"), T("Nastri", "Tapes"), T("Punti", "Score"), T("Tempo", "Time")};
  for (std::size_t i = 0; i < A.size(); ++i) if (i < 3) piccolo_.scrivi(t, A[i], 108, capi[i], AMBRA); else piccolo_.a_destra(t, A[i], 108, capi[i], AMBRA);
  t.rettangolo(16, 124, LARGO - 32, 1, BORDO);
  for (int k = 0; k < RIGHE && k + scorri_ < static_cast<int>(v.size()); ++k) {
    const auto& p = v[v.size() - 1 - u(k + scorri_)];
    const int y = 129 + k * 19;
    if (k % 2) t.rettangolo(12, y - 2, LARGO - 24, 19, BUIO);
    const Colore c = p.finale < 0 ? SPENTO : p.punti == meglio ? AMBRA : CREMA;
    piccolo_.scrivi(t, A[0], y, p.data, c); piccolo_.scrivi(t, A[1], y, n(p.seme), c);
    piccolo_.scrivi(t, A[2], y, p.finale < 0 ? T("lasciata a metà", "left unfinished") : p.segreto ? T("La quarta bobina", "The Fourth Reel") : x("fine." + n(p.finale) + ".t"), c);
    const std::array<std::string, 7> q{n(p.giorno + 1), n(p.notti), n(p.distretti) + "/12", n(p.fiducia), n(p.nastri) + "/3", n(p.punti), durata(p.secondi)};
    for (std::size_t i = 0; i < q.size(); ++i) piccolo_.a_destra(t, A[i + 3], y, q[i], c);
  }
  if (static_cast<int>(v.size()) > RIGHE) piccolo_.a_destra(t, LARGO - 16, 520, T("Frecce su e giù: scorri", "Up and down arrows: scroll"), SPENTO);
}

void Gioco::annali_totali(Tela& t) {
  const auto r = raccolte();
  const auto tot = annali_.totali(c_, r), una = annali_.primati(c_, r);
  const auto di = [](const Annali::Conto& c, const char* k) { const auto i = c.find(k); return i == c.end() ? 0L : i->second; };
  constexpr int W = 296, PASSO = 316, CIMA = 100;
  int px = 16, y = CIMA;
  const auto capo = [&] { piccolo_.a_destra(t, px + W - 62, 82, T("in tutto", "in all"), SPENTO); piccolo_.a_destra(t, px + W, 82, T("primato", "best"), SPENTO); };
  capo();
  int gruppo = -1;
  std::vector<std::pair<int, int>> altezze;
  for (const auto& m : Annali::misure()) {
    if (m.gruppo < 0) continue;
    if (m.gruppo != gruppo) {
      const auto quante = std::count_if(Annali::misure().begin(), Annali::misure().end(), [&](const auto& q) { return q.gruppo == m.gruppo; });
      if (y > CIMA && y + 20 + std::min<int>(2, static_cast<int>(quante)) * 15 > ALTO - 8) { px += PASSO; y = CIMA; capo(); }
      gruppo = m.gruppo;
      if (y > CIMA) y += 5;
      piccolo_.scrivi(t, px, y, T(Annali::gruppi()[u(gruppo)][0], Annali::gruppi()[u(gruppo)][1]), AMBRA);
      t.rettangolo(px, y + 15, W, 1, BORDO); y += 18;
    }
    if (y + 15 > ALTO - 6) { px += PASSO; y = CIMA; capo(); }
    const long a = di(tot, m.chiave), b = di(una, m.chiave);
    piccolo_.scrivi(t, px, y, T(m.it, m.en), a || b ? CREMA : BORDO);
    if (!m.massimo) piccolo_.a_destra(t, px + W - 62, y, n(a), a ? CREMA : BORDO);
    piccolo_.a_destra(t, px + W, y, n(m.massimo ? std::max(a, b) : b), b || (m.massimo && a) ? AMBRA : BORDO);
    y += 15;
  }
}

void Gioco::annali_giochi(Tela& t) {
  constexpr std::array<int, 6> A{16, 262, 336, 410, 484, 558};
  const std::array<const char*, 6> capi{T("Minigioco", "Minigame"), T("Prove", "Tries"), T("Riuscite", "Won"), "%", T("Migliore", "Best"), T("Serie", "Streak")};
  for (std::size_t i = 0; i < A.size(); ++i) if (i) piccolo_.a_destra(t, A[i], 88, capi[i], AMBRA); else piccolo_.scrivi(t, A[i], 88, capi[i], AMBRA);
  piccolo_.scrivi(t, 590, 88, T("Le ultime quaranta, voto da 0 a 100", "The last forty, scored 0 to 100"), AMBRA);
  t.rettangolo(16, 104, LARGO - 32, 1, BORDO);
  for (int g = 0; g < Annali::GIOCHI; ++g) {
    const auto& p = annali_.primato[u(g)];
    const int y = 112 + g * 49;
    if (g % 2) t.rettangolo(12, y - 4, LARGO - 24, 49, BUIO);
    const Colore c = p.prove ? CREMA : BORDO;
    medio_.scrivi(t, A[0], y + 12, T(Annali::giochi()[u(g)][0], Annali::giochi()[u(g)][1]), c);
    const std::array<std::string, 5> q{n(p.prove), n(p.riuscite), p.prove ? n(p.riuscite * 100L / p.prove) : "–", p.riuscite ? n(p.migliore) : "–", n(p.serie) + " / " + n(p.serie_migliore)};
    for (std::size_t i = 0; i < q.size(); ++i) medio_.a_destra(t, A[i + 1], y + 12, q[i], c);
    if (const auto& l = annali_.lente[u(g)]; l.prove) piccolo_.scrivi(t, A[0], y + 29, T("al rallentatore: ", "in slow motion: ") + n(l.riuscite) + T(" su ", " of ") + n(l.prove) + (l.riuscite ? T(", migliore ", ", best ") + n(l.migliore) : ""), VIOLA);
    std::vector<Annali::Prova> v;
    for (auto i = annali_.prove.rbegin(); i != annali_.prove.rend() && v.size() < 40; ++i) if (i->gioco == g) v.push_back(*i);
    t.rettangolo(590, y + 38, 40 * 9 - 6, 1, BORDO);
    for (std::size_t i = 0; i < v.size(); ++i) {                   // la più recente a destra; in basso un puntino vuoto per quelle libere
      const auto& e = v[v.size() - 1 - i];
      const int h = e.esito == 1 ? 6 + e.valore * 30 / 100 : 4;
      t.rettangolo(590 + static_cast<int>(i) * 9, y + 38 - h, 6, h, e.lenta ? VIOLA : e.esito == 1 ? VERDE : e.esito == 2 ? AMBRA : ROSSO);
      if (e.libera) t.rettangolo(592 + static_cast<int>(i) * 9, y + 40, 2, 2, SPENTO);
    }
  }
  piccolo_.scrivi(t, 16, 515, T("Verde riuscita, giallo pari, rosso persa. Viola: al rallentatore, fuori dai primati. Il puntino segna le partite libere. Serie: di adesso e migliore.", "Green won, yellow draw, red lost. Purple: slow motion, not counted as bests. A dot marks free play. Streak: current and best."), SPENTO);
}

void Gioco::annali_tempo(Tela& t) {
  std::vector<std::pair<long, std::string>> v;
  long tutto = 0;
  for (int i = 0; i < Annali::ATTIVITA; ++i) {
    const auto& nome = i < Annali::GIOCHI ? Annali::giochi()[u(i)] : Annali::attivita()[u(i - Annali::GIOCHI)];
    v.emplace_back(annali_.tempo[u(i)] / 25, T(nome[0], nome[1])); tutto += annali_.tempo[u(i)] / 25;
  }
  std::stable_sort(v.begin(), v.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
  medio_.scrivi(t, 16, 86, T("In tutto: ", "In all: ") + durata(tutto), AMBRA);
  medio_.a_destra(t, LARGO - 16, 86, T("Avvii ", "Launches ") + n(annali_.avvii) + "   " + T("Tasti ", "Keys ") + n(annali_.tasti) + "   " + T("Clic ", "Clicks ") + n(annali_.clic), CREMA);
  const long massimo = std::max(1L, v.front().first);
  for (std::size_t i = 0; i < v.size(); ++i) {
    const int y = 116 + static_cast<int>(i) * 29;
    medio_.scrivi(t, 16, y + 3, v[i].second, v[i].first ? CREMA : BORDO);
    t.rettangolo(230, y, 560, 21, BUIO);
    t.rettangolo(230, y, static_cast<int>(560 * v[i].first / massimo), 21, i ? ACQUA : AMBRA);
    medio_.a_destra(t, LARGO - 70, y + 3, durata(v[i].first), v[i].first ? CREMA : BORDO);
    medio_.a_destra(t, LARGO - 16, y + 3, n(tutto ? v[i].first * 100 / tutto : 0) + "%", SPENTO);
  }
}

// ---- Gli obiettivi -------------------------------------------------------------------------------------------------

// In una categoria di sole serie i gradi vanno in colonna, dal bronzo al platino; altrimenti si riempie per righe
std::vector<std::size_t> Gioco::nella_categoria(int c) const {
  std::vector<std::size_t> v;
  bool serie = true;
  for (std::size_t i = 0; i < medaglie_.elenco().size(); ++i) if (medaglie_.elenco()[i].categoria == c) { v.push_back(i); serie = serie && medaglie_.elenco()[i].gradi == 4; }
  const std::size_t col = v.size() / 4;
  if (!serie || col > COLONNE) return v;
  std::vector<std::size_t> o(COLONNE * 4, ~std::size_t{0});
  for (std::size_t i = 0; i < v.size(); ++i) o[i % 4 * COLONNE + i / 4] = v[i];
  return o;
}

void Gioco::premi_medaglie(Tasto k) {
  if (k == Tasto::esc || k == Tasto::obiettivi || k == Tasto::invio) { vista_ = da_pagina_; scelta_ = 0; return; }
  if (k == Tasto::musica || k == Tasto::annali) { apri_pagina(k == Tasto::musica ? Vista::musica : Vista::annali); return; }
  if (k >= Tasto::n1 && k <= Tasto::n9) { categoria_ = static_cast<int>(k) - static_cast<int>(Tasto::n1); medaglia_ = 0; return; }
  if (k == Tasto::mappa) { categoria_ = (categoria_ + 1) % Medaglie::CATEGORIE; medaglia_ = 0; return; }
  const auto v = nella_categoria(categoria_);
  const int d = k == Tasto::destra ? 1 : k == Tasto::sinistra ? -1 : k == Tasto::giu ? COLONNE : k == Tasto::su ? -COLONNE : 0;
  if (const int q = medaglia_ + d; d && q >= 0 && q < static_cast<int>(v.size()) && v[u(q)] != ~std::size_t{0} && (std::abs(d) > 1 || q / COLONNE == medaglia_ / COLONNE)) medaglia_ = q;
}

void Gioco::vista_medaglie(Tela& t, Tavolozza& p) {
  std::copy(Medaglie::colori().begin(), Medaglie::colori().end(), p.begin());                         // qui il fondale non si vede: i suoi posti vanno alle icone
  titolo(t, T("Obiettivi", "Achievements"));
  zone_.back().fai = [this] { vista_ = da_pagina_; scelta_ = 0; };
  const auto& e = medaglie_.elenco();
  int presi = 0, stelle_prese = 0, stelle_tutte = 0;
  std::array<std::array<int, 2>, Medaglie::CATEGORIE> per{};
  for (std::size_t i = 0; i < e.size(); ++i) {
    const bool si = ottenuto(i);
    presi += si; stelle_tutte += Medaglie::stelle(e[i]); stelle_prese += si ? Medaglie::stelle(e[i]) : 0;
    ++per[u(e[i].categoria)][1]; per[u(e[i].categoria)][0] += si;
  }
  medio_.scrivi(t, 210, 13, n(presi) + "/" + n(static_cast<long>(e.size())) + "   " + n(stelle_prese) + "/" + n(stelle_tutte) + T(" punti", " points"), CREMA);
  t.rettangolo(480, 15, 300, 11, TASTO); t.rettangolo(480, 15, 300 * presi / static_cast<int>(e.size()), 11, AMBRA);
  for (int c = 0; c < Medaglie::CATEGORIE; ++c) {
    const int px = 16 + c * 103;
    const bool qui = c == categoria_;
    t.rettangolo(px, 50, 99, 36, qui ? TASTO_VIVO : TASTO); t.cornice(px, 50, 99, 36, qui ? AMBRA : BORDO);
    const std::string nome = T(medaglie_.categoria(c)[0].c_str(), medaglie_.categoria(c)[1].c_str());
    piccolo_.al_centro(t, px + 49, 53, piccolo_.righe(nome, 96).front(), qui ? static_cast<Colore>(BIANCO) : static_cast<Colore>(CREMA));
    piccolo_.al_centro(t, px + 49, 68, n(per[u(c)][0]) + "/" + n(per[u(c)][1]), per[u(c)][0] == per[u(c)][1] ? VERDE : SPENTO);
    zone_.push_back({px, 50, 99, 36, [this, c] { categoria_ = c; medaglia_ = 0; }, -1});
  }
  const auto v = nella_categoria(categoria_);
  if (medaglia_ >= static_cast<int>(v.size()) || v[u(medaglia_)] == ~std::size_t{0}) medaglia_ = 0;
  for (int i = 0; i < static_cast<int>(v.size()); ++i) {
    if (v[u(i)] == ~std::size_t{0}) continue;
    const int px = 16 + i % COLONNE * CELLA, py = 104 + i / COLONNE * (CELLA + 8);
    if (i == medaglia_) { t.rettangolo(px - 2, py - 2, 52, 52, TASTO_VIVO); t.cornice(px - 3, py - 3, 54, 54, AMBRA); }
    medaglie_.disegna(t, px, py, v[u(i)], 1, !ottenuto(v[u(i)]), nullptr);
    zone_.push_back({px - 3, py - 3, CELLA, CELLA + 8, [this, i] { medaglia_ = i; }, -1});
  }
  const auto r = raccolte();
  const auto totali = annali_.totali(c_, r), primati = annali_.primati(c_, r);
  // l'ultimo raggiunto e i più vicini
  std::vector<std::pair<double, std::size_t>> vicini;
  for (std::size_t i = 0; i < e.size(); ++i) if (!ottenuto(i)) if (const long q = medaglie_.valore(e[i], totali, primati); q > 0) vicini.emplace_back(-static_cast<double>(q) / static_cast<double>(e[i].soglia), i);
  std::stable_sort(vicini.begin(), vicini.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
  medio_.scrivi(t, 16, 368, vicini.empty() ? T("Scegli un’icona per leggere come si ottiene.", "Pick an icon to read how to earn it.") : T("I prossimi, i più vicini", "Coming up, closest first"), AMBRA);
  for (std::size_t i = 0; i < std::min<std::size_t>(4, vicini.size()); ++i) {
    const Obiettivo& o = e[vicini[i].second];
    const int px = 16 + static_cast<int>(i % 2) * 304, py = 394 + static_cast<int>(i / 2) * 66;
    medaglie_.disegna(t, px, py, vicini[i].second, 1, true, nullptr);
    piccolo_.scrivi(t, px + 56, py + 4, o.nome[t_.italiano ? 0 : 1], CREMA);
    const long q = std::min(o.soglia, medaglie_.valore(o, totali, primati));
    t.rettangolo(px + 56, py + 24, 160, 8, TASTO); t.rettangolo(px + 56, py + 24, static_cast<int>(160 * q / o.soglia), 8, ACQUA);
    piccolo_.scrivi(t, px + 222, py + 20, n(q) + "/" + n(o.soglia), SPENTO);
    zone_.push_back({px, py, 290, 52, [this, k = vicini[i].second] { categoria_ = medaglie_.elenco()[k].categoria; const auto w = nella_categoria(categoria_); medaglia_ = static_cast<int>(std::find(w.begin(), w.end(), k) - w.begin()); }, -1});
  }
  // quello scelto, in grande
  const std::size_t s = v[u(medaglia_)];
  const Obiettivo& o = e[s];
  const bool si = ottenuto(s);
  constexpr int X = 644, W = 300;
  t.rettangolo(X, 104, W, 420, BUIO); t.cornice(X, 104, W, 420, si ? AMBRA : BORDO);
  medaglie_.disegna(t, X + (W - 192) / 2, 116, s, 4, !si, nullptr);
  int y = 318;
  for (const auto& q : grande_.righe(o.nome[t_.italiano ? 0 : 1], W - 20)) { grande_.al_centro(t, X + W / 2, y, q, si ? AMBRA : CREMA); y += 26; }
  medio_.al_centro(t, X + W / 2, y, std::string(T(NOMI_GRADI[u(o.grado)][0], NOMI_GRADI[u(o.grado)][1])) + " · " + n(Medaglie::stelle(o)) + (Medaglie::stelle(o) == 1 ? T(" punto", " point") : T(" punti", " points")), GRADI[u(o.grado)]);
  y = medio_.paragrafo(t, X + 14, y + 26, W - 28, o.che_cosa[t_.italiano ? 0 : 1], CREMA, 4);
  const long q = std::min(o.soglia, si ? o.soglia : medaglie_.valore(o, totali, primati));
  t.rettangolo(X + 14, 484, W - 28, 10, TASTO); t.rettangolo(X + 14, 484, static_cast<int>((W - 28) * q / o.soglia), 10, si ? AMBRA : ACQUA);
  const auto d = annali_.ottenuti.find(o.id);
  piccolo_.scrivi(t, X + 14, 500, d != annali_.ottenuti.end() ? T("Raggiunto il ", "Earned on ") + d->second : std::string(si ? T("Raggiunto", "Earned") : T("Da raggiungere", "Not yet earned")), si ? VERDE : SPENTO);
  piccolo_.a_destra(t, X + W - 14, 500, n(q) + "/" + n(o.soglia), CREMA);
}

// La notifica scende dall'alto a destra, resta cinque secondi e se ne va
void Gioco::annuncio(Tela& t, const Tavolozza& p) {
  if (!annuncio_t_ || annunci_.empty() || foglio_ != Foglio::nessuno || vista_ == Vista::medaglie || vista_ == Vista::annali || vista_ == Vista::musica) return;
  constexpr int W = 344, H = 62;
  const int entra = std::clamp(std::min(durata_avviso(125) - annuncio_t_, annuncio_t_), 0, 12), X = vista_ == Vista::scena && (in_visita() || in_notte()) ? 12 : LARGO - W - 12, y = -H + (H + 38) * entra / 12;
  const bool tanti = annunci_.size() > 5;                         // la prima volta con una vecchia raccolta: un solo avviso per tutti
  const Obiettivo& o = medaglie_.elenco()[annunci_.front()];
  if (tanti && annuncio_t_ == 1) annunci_.resize(1);
  t.rettangolo(X, y, W, H, TASTO); t.cornice(X, y, W, H, AMBRA);
  medaglie_.disegna(t, X + 7, y + 7, annunci_.front(), 1, false, &p);
  piccolo_.scrivi(t, X + 64, y + 7, tanti ? T("Obiettivi raggiunti", "Achievements earned") : T("Obiettivo raggiunto · ", "Achievement earned · ") + std::string(T(NOMI_GRADI[u(o.grado)][0], NOMI_GRADI[u(o.grado)][1])), AMBRA);
  medio_.scrivi(t, X + 64, y + 24, tanti ? n(static_cast<long>(annunci_.size())) + T(" in una volta: {F2} per vederli", " at once: {F2} to see them") : o.nome[t_.italiano ? 0 : 1], BIANCO);
  if (!tanti) piccolo_.scrivi(t, X + 64, y + 43, piccolo_.righe(o.che_cosa[t_.italiano ? 0 : 1], W - 72).front(), CREMA);
}
