// Il biplano visto da Gioco: Louie, il volo a settori o alla cloche, le fotografie, l'album e il rapporto.
// Il volo libero apre tutta la valle, a ogni ora e con ogni vento, e non tocca la campagna.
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
constexpr float PI = 3.14159265f;
constexpr int FORMICHE = 100, RADAR = 19, CELLA = 8;               // il numero della colonna di formiche nell'album; lato del radar in settori e in pixel
constexpr std::array<float, 3> SCALE{3.f, 1.5f, 1.f};
float giro(float a) { return std::remainder(a, 2 * PI); }
std::string due(int v) { return (v < 10 ? "0" : "") + n(v); }
std::string posto(int p) { return due(p % VL) + "/" + due(p / VL); }
}  // namespace

// ---- Decollo e rientro ---------------------------------------------------------------------------------------------

void Gioco::entra_volo(bool libero) {
  if (!libero && !c_.volo()) return;
  libera_ = libero; pausa_ = carta_ = album_aperto_ = false; vista_ = Vista::scena; scelta_ = 0;
  cloche_ = libero; quota_ = 1; vento_ = 0; ora_volo_ = Valle::giorno;
  if (!libero) { tappa_ = 0; suoni_.push_back("suono/elbell"); return; }
  ++libere_;
  decolla((c_.stato().seme * 1664525u + static_cast<std::uint32_t>(libere_) * 977u) % 1000000u, 0);
}

void Gioco::decolla(std::uint32_t seme, int atto) {
  volo_.emplace(a_.terra(), seme, atto, libera_);
  tappa_ = 1; coda_ = -1; fine_ = tempo_volo_ = 0; attesa_foto_ = -1; voto_foto_ = 0; foto_t_ = 999;
  polaroid_.clear(); tenuti_.clear(); segue_ = rotta_ = pausa_ = false; scelta_ = 0; velocita_ = 5;
  aereo_ = {Valle::centro_x(Volo::BASE), Valle::centro_y(Volo::BASE) + 40, 0, 0, SCALE[u(quota_)], libera_ ? 1.f : .15f, ora_volo_, !libera_ && c_.stato().ora == 15};
  aereo_prima_ = aereo_;
}

void Gioco::lascia_volo(int esito) {
  volo_.reset(); tappa_ = -1; tenuti_.clear(); segue_ = pausa_ = carta_ = album_aperto_ = false; scelta_ = 0;
  if (!std::exchange(libera_, false) && esito) scegli(esito == 1 ? VOLO_RIUSCITO : VOLO_PERSO);
}

// Che cosa si vede nelle foto: dove colpiranno nei tre giorni dopo il volo. Le promesse fatte ai contatti possono ancora cambiare i piani
std::vector<std::string> Gioco::previsioni() const {
  std::vector<std::string> v;
  const int g = c_.foto();
  if (g < 0) return v;
  for (int k = std::max(g, c_.stato().giorno) + 1; k <= g + 3 && k < GIORNI; ++k) {
    const Turno& q = c_.stato().giorni[u(k)];
    v.push_back(T("giorno ", "day ") + n(k + 1) + " " + area(q.zona) + " " + (q.danno ? "−" + n(q.danno) : "0"));
  }
  return v;
}

// ---- Album ---------------------------------------------------------------------------------------------------------

void Gioco::leggi_album() {
  if (file_.empty()) return;
  std::ifstream f(file_ + ".album");
  std::string firma; int versione = 0;
  if (!(f >> firma >> versione) || firma != "album57" || versione != 1) return;
  for (int id, voto; f >> id >> voto;) if (voto > 0 && voto <= 3) album_[id] = voto;
}

void Gioco::scrivi_album() const {
  if (file_.empty()) return;
  const std::string nuovo = file_ + ".album.nuovo";
  {
    std::ofstream f(nuovo);
    f << "album57 1\n";
    for (const auto& [id, voto] : album_) f << id << ' ' << voto << '\n';
    if (!f.flush()) return;
  }
  std::error_code e;
  std::filesystem::rename(nuovo, file_ + ".album", e);
}

std::string Gioco::nome_foto(int id) const { return id == FORMICHE ? T("Colonna di formiche", "Ant column") : id >= 0 ? luogo(id) : T("Deserto", "Desert"); }

// Voto da uno a tre: conta quanto sei vicino, quanto sei basso, quanto è dritta l'ala
void Gioco::fotografa(bool missione) {
  int id = -1;
  float meglio = 125;
  if (!missione) for (const Punto& p : Valle::luoghi()) if (const float d = std::hypot(p.x - aereo_.x, p.y - aereo_.y); d < meglio) { meglio = d; id = p.luogo; }
  if (const float d = std::hypot(Valle::centro_x(volo_->stato().bersaglio) - aereo_.x, Valle::centro_y(volo_->stato().bersaglio) - aereo_.y); missione || (d < meglio && id < 0)) { meglio = d; id = FORMICHE; }
  foto_id_ = id;
  polaroid_voto_ = id < 0 ? 0 : std::max(1, (meglio < 45 ? 3 : meglio < 85 ? 2 : 1) - (quota_ == 2) - (std::abs(aereo_.virata) > .75f && cloche_));
  // l'obiettivo si sposta un poco verso il soggetto
  float fx = aereo_.x, fy = aereo_.y;
  if (id == FORMICHE) { fx += (Valle::centro_x(volo_->stato().bersaglio) - fx) * .6f; fy += (Valle::centro_y(volo_->stato().bersaglio) - fy) * .6f; }
  else for (const Punto& p : Valle::luoghi()) if (p.luogo == id) { fx += (p.x - fx) * .6f; fy += (p.y - fy) * .6f; }
  polaroid_ = valle_.scatta(*volo_, fx, fy, aereo_);
  foto_t_ = 0;
  if (missione) voto_foto_ = polaroid_voto_;
  suoni_.push_back("suono/click");
  if (id < 0) return;
  int& v = album_[id];
  if (polaroid_voto_ > v) { if (!v) suoni_.push_back("suono/elbell"); v = polaroid_voto_; scrivi_album(); }
}

// Nel volo libero: il luogo non ancora fotografato più vicino
int Gioco::meta_volo() const {
  if (!volo_->libero()) return volo_->meta();
  int p = -1;
  float meglio = 1e9f;
  for (const Punto& q : Valle::luoghi()) if (!album_.contains(q.luogo)) if (const float d = std::abs(q.x - aereo_.x) / Valle::SW + std::abs(q.y - aereo_.y) / Valle::SH; d < meglio) { meglio = d; p = Valle::settore(q.x, q.y); }
  return p < 0 ? volo_->stato().bersaglio : p;
}

// ---- Volare --------------------------------------------------------------------------------------------------------

void Gioco::comanda_volo(int verso) {
  if (tappa_ != 1 || pausa_ || volo_->stato().esito) return;
  if (!volo_->posso(verso)) { suoni_.push_back("suono/tick"); coda_ = -1; return; }
  const int p = volo_->stato().posto;
  if (std::hypot(Valle::centro_x(p) - aereo_.x, Valle::centro_y(p) - aereo_.y) > 170) { coda_ = verso; return; }     // sta ancora arrivando
  volo_->vola(verso); coda_ = -1;
}

// Verso il centro del settore, poi in cerchio
void Gioco::pilota_automatico(int p) {
  const float dx = Valle::centro_x(p) - aereo_.x, dy = Valle::centro_y(p) - aereo_.y, d = std::hypot(dx, dy);
  const float vuole = std::atan2(dx, -dy) + PI / 2 * std::clamp(1 - (d - 46) / 60, 0.f, 1.3f), e = giro(vuole - aereo_.rotta);
  aereo_.virata += (std::clamp(e * 1.4f, -1.f, 1.f) - aereo_.virata) * .25f;
  aereo_.rotta = giro(aereo_.rotta + std::clamp(e, -.17f, .17f));
  velocita_ += (std::clamp(d * .10f, 4.5f, 24.f) * (std::abs(e) > 1.4f ? .5f : 1.f) - velocita_) * .25f;
  aereo_.x += std::sin(aereo_.rotta) * velocita_; aereo_.y -= std::cos(aereo_.rotta) * velocita_;
}

void Gioco::passo_volo() {
  if (tappa_ == 0) { scena_.passo(quadro()); return; }
  if (pausa_ || carta_ || album_aperto_) { aereo_prima_ = aereo_; return; }
  valle_.passo();
  aereo_prima_ = aereo_;
  if (foto_t_ < 999) ++foto_t_;
  if (tappa_ == 3) return;
  aereo_.scala += (SCALE[u(quota_)] - aereo_.scala) * .16f;
  if (std::abs(aereo_.scala - SCALE[u(quota_)]) < .012f) aereo_.scala = SCALE[u(quota_)];
  if (tappa_ == 1) {
    ++tempo_volo_;
    aereo_.aria = std::min(1.f, aereo_.aria + .02f);
    if (!cloche_) {
      pilota_automatico(volo_->stato().posto);
      if (coda_ >= 0) comanda_volo(coda_);
    } else {
      const auto giu = [&](int k) { return std::count(tenuti_.begin(), tenuti_.end(), k) > 0; };
      float d = static_cast<float>(giu(1) - giu(3));
      if (segue_) d = std::clamp(giro(std::atan2(static_cast<float>(mx_ - LARGO / 2), static_cast<float>((Valle::Y0 + Valle::Y1) / 2 - my_)) - aereo_.rotta) * 1.6f, -1.f, 1.f);
      velocita_ = std::clamp(velocita_ + static_cast<float>(giu(0) - giu(2)) * .14f, 3.f, 8.5f);
      aereo_.virata += (d - aereo_.virata) * .16f;
      aereo_.rotta = giro(aereo_.rotta + aereo_.virata * .062f);
      const float raffica = volo_->costo(volo_->stato().posto) == 3 ? 1.1f + .9f * std::sin(static_cast<float>(tempo_volo_) * .21f) : 0, soffia = std::array{0.f, .7f, 1.8f}[u(vento_)];
      aereo_.x += std::sin(aereo_.rotta) * velocita_ + raffica + soffia;
      aereo_.y += -std::cos(aereo_.rotta) * velocita_ + raffica * .3f * std::sin(static_cast<float>(tempo_volo_) * .13f) - soffia * .35f;
      // i confini della valle, poi quelli dei settori: ogni passaggio è una mossa, e il carburante si paga lì
      aereo_.x = std::clamp(aereo_.x, 2.f, VL * Valle::SW - 2.f); aereo_.y = std::clamp(aereo_.y, 2.f, VL * Valle::SH - 2.f);
      for (int k = 0; k < 2 && !volo_->stato().esito; ++k) {
        const int p = volo_->stato().posto, q = Valle::settore(aereo_.x, aereo_.y), cx = q % VL - p % VL, cy = q / VL - p / VL;
        if (p == q) break;
        const int v = cx ? (cx > 0 ? Volo::est : Volo::ovest) : cy > 0 ? Volo::sud : Volo::nord;
        if (volo_->vola(v)) continue;
        if (cx) aereo_.x = static_cast<float>(p % VL * Valle::SW) + (cx > 0 ? Valle::SW - 2.f : 2.f);        // non c'è carburante per passare di qui
        else aereo_.y = static_cast<float>(p / VL * Valle::SH) + (cy > 0 ? Valle::SH - 2.f : 2.f);
      }
    }
    if (volo_->stato().foto && !voto_foto_ && attesa_foto_ < 0 && !volo_->libero()) attesa_foto_ = 70;      // si aspetta il centro del settore
    if (attesa_foto_ >= 0) {
      const int b = volo_->stato().bersaglio;
      if (--attesa_foto_ < 0 || volo_->stato().posto != b || std::hypot(Valle::centro_x(b) - aereo_.x, Valle::centro_y(b) - aereo_.y) < 44) { attesa_foto_ = -1; fotografa(true); }
    }
    if (volo_->stato().esito) { tappa_ = 2; fine_ = 0; tenuti_.clear(); segue_ = false; if (volo_->stato().esito < 0) suoni_.push_back("suono/tick"); }
    return;
  }
  // l'atterraggio: sul piazzale se è andata bene, dove capita se il motore si è spento
  ++fine_;
  if (volo_->stato().esito == 1) {
    const float d = std::hypot(Valle::centro_x(Volo::BASE) - aereo_.x, Valle::centro_y(Volo::BASE) - aereo_.y);
    if (aereo_.aria > .5f || d > 60) pilota_automatico(Volo::BASE);
    else { velocita_ *= .95f; aereo_.virata *= .8f; aereo_.x += std::sin(aereo_.rotta) * velocita_; aereo_.y -= std::cos(aereo_.rotta) * velocita_; }
    if (d < 130 || fine_ > 60) aereo_.aria = std::max(0.f, aereo_.aria - .02f);
  } else {
    velocita_ *= .975f; aereo_.aria = std::max(0.f, aereo_.aria - .016f);
    aereo_.virata = .5f * std::sin(static_cast<float>(fine_) * .15f) * aereo_.aria; aereo_.rotta += aereo_.virata * .05f;
    aereo_.x += std::sin(aereo_.rotta) * velocita_; aereo_.y -= std::cos(aereo_.rotta) * velocita_;
  }
  if (aereo_.aria <= 0 && fine_ > 80) { tappa_ = 3; scelta_ = 0; suoni_.push_back(volo_->stato().esito == 1 ? "suono/elbell" : "suono/met"); }
}

// ---- Comandi -------------------------------------------------------------------------------------------------------

std::vector<Gioco::Voce> Gioco::voci_volo() {
  std::vector<Voce> v;
  const auto metti = [&](std::string s, std::function<void()> f, Colore c = CREMA) { v.push_back({std::move(s), "", std::move(f), c}); };
  if (tappa_ == 0) {
    const auto via = [this](bool c) { cloche_ = c; suoni_.push_back("suono/click"); decolla(c_.stato().seme, c_.stato().atto()); };
    metti(T("Decolla · un settore alla volta, con calma", "Take off · one sector at a time, no rush"), [via] { via(false); }, AMBRA);
    metti(T("Decolla · alla cloche, in tempo reale", "Take off · stick and throttle, real time"), [via] { via(true); });
    metti(T("Torna al distretto", "Back to the district"), [this] { tappa_ = -1; scelta_ = 0; });
    return v;
  }
  if (tappa_ == 3) { metti(T("Torna alla campagna", "Return to campaign"), [this] { lascia_volo(volo_->stato().esito); }); return v; }
  metti(T("Riprendi", "Resume"), [this] { pausa_ = false; });
  metti(T("Impostazioni", "Settings"), [this] { apri_impostazioni(); });
  if (!libera_) {
    metti(T("Salva", "Save"), [this] { avvisa(salva() ? T("Volo salvato", "Flight saved") : T("Salvataggio non riuscito", "Could not save")); });
    metti(T("Carica", "Load"), [this] { avvisa(carica() ? T("Partita caricata", "Game loaded") : T("Nessuna partita valida", "No valid save")); });
  }
  metti(T("Album delle fotografie ", "Photo album ") + n(static_cast<long>(album_.size())) + "/" + n(static_cast<long>(Valle::luoghi().size()) + 1), [this] { album_aperto_ = true; pausa_ = false; });
  metti("Italiano / English", [this] { opzione(Impostazioni::lingua, t_.italiano); });
  if (libera_) metti(T("Atterra e torna al gioco", "Land and return to the game"), [this] { lascia_volo(0); });
  else if (volo_->registro().empty()) metti(T("Torna al distretto", "Back to the district"), [this] { lascia_volo(0); });
  else metti(T("Abbandona il volo: niente fotografie", "Abort the flight: no photos"), [this] { lascia_volo(-1); }, ROSSO);
  return v;
}

void Gioco::premi_volo(Tasto k) {
  if (tappa_ == 0 || tappa_ == 3 || pausa_) {
    if (pausa_ && (k == Tasto::esc || k == Tasto::pausa)) { pausa_ = false; return; }
    const auto v = voci_volo();
    const int m = static_cast<int>(v.size());
    scelta_ = std::clamp(scelta_, 0, m - 1);
    if (k == Tasto::giu) scelta_ = (scelta_ + 1) % m;
    if (k == Tasto::su) scelta_ = (scelta_ + m - 1) % m;
    const int i = tappa_ == 0 && k == Tasto::esc ? m - 1 : k == Tasto::invio ? scelta_ : k >= Tasto::n1 && k <= Tasto::n9 ? static_cast<int>(k) - static_cast<int>(Tasto::n1) : -1;
    if (i >= 0 && i < m) { const auto f = v[u(i)].fai; f(); }
    return;
  }
  if (carta_ || album_aperto_) { if (k == Tasto::esc || k == Tasto::pausa || k == Tasto::invio || k == Tasto::spazio || k == (carta_ ? Tasto::mappa : Tasto::taccuino)) carta_ = album_aperto_ = false; return; }
  if (tappa_ == 2) return;
  switch (k) {
    case Tasto::su: case Tasto::destra: case Tasto::giu: case Tasto::sinistra:
      if (!cloche_) comanda_volo(k == Tasto::su ? Volo::nord : k == Tasto::destra ? Volo::est : k == Tasto::giu ? Volo::sud : Volo::ovest);
      break;
    case Tasto::spazio: case Tasto::invio: if (foto_t_ > 12) fotografa(false); break;
    case Tasto::getto: quota_ = (quota_ + 1) % 3; suoni_.push_back("suono/click"); break;
    case Tasto::mappa: carta_ = true; tenuti_.clear(); segue_ = false; break;
    case Tasto::taccuino: album_aperto_ = true; tenuti_.clear(); segue_ = false; break;
    case Tasto::guida: rotta_ = !rotta_; break;
    case Tasto::segnale: cloche_ = !cloche_; coda_ = -1; tenuti_.clear(); segue_ = false; velocita_ = std::min(velocita_, 6.f); break;
    case Tasto::usa: if (libera_) aereo_.ora = aereo_prima_.ora = ora_volo_ = (ora_volo_ + 1) % 4; break;
    case Tasto::pannello: if (libera_) vento_ = (vento_ + 1) % 3; break;
    case Tasto::esc: case Tasto::pausa: pausa_ = true; scelta_ = 0; tenuti_.clear(); segue_ = false; break;
    case Tasto::salva: if (!libera_) avvisa(salva() ? T("Volo salvato", "Flight saved") : T("Salvataggio non riuscito", "Could not save")); break;
    case Tasto::carica: avvisa(carica() ? T("Partita caricata", "Game loaded") : T("Nessuna partita valida", "No valid save")); break;
    default: break;
  }
}

void Gioco::clic_volo(int px, int py) {
  if (tappa_ != 1 || pausa_) return;
  if (album_aperto_) { album_aperto_ = false; return; }
  if (carta_) {
    const int cx = (px - 60) / 14, cy = (py - 40) / 7;
    if (libera_ && px >= 60 && py >= 40 && cx < VL && cy < VL) {
      const int p = cy * VL + cx;
      volo_->salta(p); coda_ = -1;
      aereo_.x = Valle::centro_x(p); aereo_.y = Valle::centro_y(p); aereo_prima_ = aereo_;
    }
    carta_ = false;
    return;
  }
  if (py < Valle::Y0 || py >= Valle::Y1) return;
  if (cloche_) { segue_ = true; mx_ = px; my_ = py; return; }
  const int dx = px - LARGO / 2, dy = (py - (Valle::Y0 + Valle::Y1) / 2) * 2;
  comanda_volo(std::abs(dx) > std::abs(dy) ? (dx > 0 ? Volo::est : Volo::ovest) : dy > 0 ? Volo::sud : Volo::nord);
}

// ---- Disegno -------------------------------------------------------------------------------------------------------

std::pair<std::string, Colore> Gioco::avviso_volo() const {
  const Stato_volo& s = volo_->stato();
  if (tappa_ >= 2) return s.esito == 1 ? std::pair{std::string(T("Si rientra. Louie accende i fari del camion sul piazzale.", "Coming in. Louie turns on the truck’s headlights over the lot.")), Colore{VERDE}} : std::pair{std::string(T("Il motore tossisce e si ferma. Cerchi un tratto piano.", "The engine coughs and quits. You look for a flat stretch.")), Colore{ROSSO}};
  if (libera_) {
    if (cloche_) return {T("{←} {→} virano, {↑} {↓} il gas. Con il mouse, tieni premuto dove vuoi andare. {Spazio} fotografa.", "{←} {→} bank, {↑} {↓} throttle. With the mouse, hold where you want to go. {Space} takes a photo."), CREMA};
    return {T("{Frecce}: un settore alla volta. {Spazio} fotografa. Dalla carta ({M}) puoi raggiungere qualunque settore.", "{Arrows}: one sector at a time. {Space} takes a photo. From the map ({M}) you can reach any sector."), CREMA};
  }
  const int costo = volo_->rotte(volo_->meta())[u(s.posto)] - volo_->costo(s.posto) + volo_->costo(volo_->meta()) + (s.foto ? 0 : volo_->rotte(Volo::BASE)[u(s.bersaglio)] - volo_->costo(s.bersaglio) + volo_->costo(Volo::BASE));
  if (costo > s.serbatoio) return {T("Con questo carburante non rientri più: puoi solo sperare in un atterraggio.", "You can’t make it back on this fuel: all you can hope for is a landing."), ROSSO};
  const std::string resta = T("Per finire servono ", "You need ") + n(costo) + T(" unità, ne hai ", " units to finish, you have ") + n(s.serbatoio) + ".";
  if (s.foto) return {T("Foto scattata! Riportala al piazzale verde. ", "Photo taken! Bring it back to the green lot. ") + resta, VERDE};
  return {T("Raggiungi il segnale giallo: la foto scatta da sola. ", "Reach the yellow signal: the camera fires on its own. ") + resta, s.serbatoio - costo < 1 ? AMBRA : CREMA};
}

void Gioco::stelle(Tela& t, int x, int y, int voto) const {
  for (int k = 0; k < 3; ++k) for (int j = 0; j < 9; ++j) for (int i = 0; i < 9; ++i) {
    constexpr std::array<int, 9> R{0b000010000, 0b000010000, 0b000111000, 0b111111111, 0b011111110, 0b001111100, 0b001111100, 0b011000110, 0b010000010};
    if (R[u(j)] >> (8 - i) & 1) t.pixel(x + k * 12 + i, y + j, k < voto ? AMBRA : BORDO);
  }
}

void Gioco::mostra_foto(Tela& t, int x, int y) const {
  if (polaroid_.empty()) return;
  t.rettangolo(x + 4, y + 5, Valle::FW + 16, Valle::FH + 42, BUIO);
  t.rettangolo(x, y, Valle::FW + 16, Valle::FH + 42, CREMA);
  for (int j = std::max(0, -y - 8); j < Valle::FH; ++j) std::copy_n(polaroid_.data() + j * Valle::FW, Valle::FW, t.riga(y + 8 + j) + x + 8);
  piccolo_.scrivi(t, x + 9, y + Valle::FH + 11, nome_foto(foto_id_), NOTTE);
  if (foto_id_ >= 0) { t.rettangolo(x + 6, y + Valle::FH + 26, 42, 13, NOTTE); stelle(t, x + 10, y + Valle::FH + 28, polaroid_voto_); }
}

void Gioco::radar(Tela& t) const {
  const Stato_volo& s = volo_->stato();
  constexpr int L = RADAR * CELLA, X = LARGO - L - 14, Y = 38;
  const int x0 = std::clamp(s.posto % VL - RADAR / 2, 0, VL - RADAR), y0 = std::clamp(s.posto / VL - RADAR / 2, 0, VL - RADAR);
  t.rettangolo(X - 3, Y - 3, L + 6, L + 6, NOTTE); t.cornice(X - 3, Y - 3, L + 6, L + 6, AMBRA);
  const auto cella = [&](int p, int bordo, Colore c) { const int x = p % VL - x0, y = p / VL - y0; if (x >= 0 && y >= 0 && x < RADAR && y < RADAR) t.rettangolo(X + x * CELLA + bordo, Y + y * CELLA + bordo, CELLA - 1 - bordo * 2, CELLA - 1 - bordo * 2, c); };
  for (int y = y0; y < y0 + RADAR; ++y) for (int x = x0; x < x0 + RADAR; ++x) {
    const int p = y * VL + x, d = volo_->disegno(p);
    cella(p, 0, d == Volo::RAFFICHE ? Colore{VIOLA} : d < 54 ? Colore{SPENTO} : d > 130 ? Colore{BORDO} : Colore{TASTO});
  }
  for (const int p : s.scia) cella(p, 2, CREMA);
  if (rotta_) for (const int p : volo_->rotta(meta_volo())) cella(p, 2, ACQUA);
  if (!volo_->libero()) { cella(Volo::BASE, 0, VERDE); if (!s.foto || (tempo_volo_ / 8) & 1) cella(s.bersaglio, 0, AMBRA); }
  else for (const Punto& q : Valle::luoghi()) cella(Valle::settore(q.x, q.y), 1, album_.contains(q.luogo) ? VERDE : AMBRA);
  const int ax = X + static_cast<int>((aereo_.x / Valle::SW - static_cast<float>(x0)) * CELLA), ay = Y + static_cast<int>((aereo_.y / Valle::SH - static_cast<float>(y0)) * CELLA);
  for (int k = -4; k <= 4; ++k) { if (ax + k > X && ax + k < X + L) t.pixel(ax + k, ay, BIANCO); if (ay + k > Y && ay + k < Y + L) t.pixel(ax, ay + k, BIANCO); }
}

void Gioco::disegna_carta_volo(Tela& t) {
  const Stato_volo& s = volo_->stato();
  t.rettangolo(0, 0, LARGO, ALTO, NOTTE);
  medio_.scrivi(t, 60, 12, libera_ ? T("La valle · clicca un settore per volarci", "The valley · click a sector to fly there") : T("La valle · dove è chiaro soffiano le raffiche: costano 3", "The valley · the bright sectors are gusty: they cost 3"), AMBRA);
  valle_.carta(t, *volo_, 60, 40, 14, 7);
  t.cornice(59, 39, 842, 422, BORDO);
  const auto marca = [&](int p, Colore c) { t.cornice(60 + p % VL * 14 - 1, 40 + p / VL * 7 - 1, 16, 9, c); };
  for (const int p : s.scia) t.rettangolo(60 + p % VL * 14 + 6, 40 + p / VL * 7 + 3, 2, 2, BIANCO);
  if (rotta_) for (const int p : volo_->rotta(meta_volo())) t.rettangolo(60 + p % VL * 14 + 5, 40 + p / VL * 7 + 2, 4, 3, ACQUA);
  int visti = 0;
  for (const Punto& q : Valle::luoghi()) {
    const int x = 60 + static_cast<int>(q.x / Valle::SW * 14), y = 40 + static_cast<int>(q.y / Valle::SH * 7);
    t.rettangolo(x - 2, y - 2, 5, 5, NOTTE); t.rettangolo(x - 1, y - 1, 3, 3, album_.contains(q.luogo) ? VERDE : SPENTO);
    if (std::abs(mx_ - x) < 7 && std::abs(my_ - y) < 5 && !visti++) { const std::string nome = luogo(q.luogo); const int w = medio_.misura(nome) + 12; t.rettangolo(x + 8, y - 11, w, 22, NOTTE); t.cornice(x + 8, y - 11, w, 22, AMBRA); medio_.scrivi(t, x + 14, y - 8, nome, CREMA); }
  }
  if (!libera_) { marca(Volo::BASE, VERDE); marca(s.bersaglio, AMBRA); }
  marca(s.posto, BIANCO);
  medio_.scrivi(t, 60, 474, libera_ ? T("Verde: già nell’album. Grigio: ancora da fotografare. Passa sopra un punto per leggerne il nome.", "Green: already in the album. Grey: still to photograph. Hover a dot to read its name.") : T("Verde: il piazzale. Giallo: il segnale. Bianco: tu.", "Green: the lot. Yellow: the signal. White: you."), CREMA);
  medio_.scrivi(t, 60, 500, T("{M} o {Esc}: torna in volo", "{M} or {Esc}: back to the flight"), SPENTO);
}

void Gioco::disegna_album(Tela& t) {
  t.rettangolo(0, 0, LARGO, ALTO, NOTTE);
  grande_.scrivi(t, 40, 14, T("Album delle fotografie", "Photo album"), AMBRA);
  int k = 0, punti = 0;
  std::vector<int> v;
  for (const Punto& q : Valle::luoghi()) v.push_back(q.luogo);
  v.push_back(FORMICHE);
  for (const auto& [id, voto] : album_) punti += voto;
  medio_.a_destra(t, LARGO - 40, 20, n(static_cast<long>(album_.size())) + "/" + n(static_cast<long>(v.size())) + "   " + n(punti) + "/" + n(static_cast<long>(v.size()) * 3) + T(" stelle", " stars"), CREMA);
  for (const int id : v) {
    const int x = 40 + k / 14 * 450, y = 58 + k % 14 * 30;
    const auto i = album_.find(id);
    t.rettangolo(x, y, 430, 26, TASTO); t.cornice(x, y, 430, 26, i == album_.end() ? BORDO : i->second == 3 ? AMBRA : SPENTO);
    medio_.scrivi(t, x + 10, y + 5, nome_foto(id), i == album_.end() ? SPENTO : CREMA);
    stelle(t, x + 385, y + 9, i == album_.end() ? 0 : i->second);
    ++k;
  }
  medio_.scrivi(t, 40, 490, T("Tre stelle: vicino al soggetto, a quota bassa o media, con le ali dritte. {J} o {Esc} per tornare in volo.", "Three stars: close to the subject, low or medium height, wings level. {J} or {Esc} to return to the flight."), SPENTO);
}

void Gioco::disegna_volo(Tela& t, Tavolozza& p, float frazione) {
  if (tappa_ == 0) {
    scena_.disegna(t, quadro());
    scena_.velo(t, 0, 28); t.rettangolo(0, 27, LARGO, 1, AMBRA);
    medio_.scrivi(t, 12, 5, T("Ricognizione con Louie", "Reconnaissance with Louie"), AMBRA);
    medio_.a_destra(t, LARGO - 12, 5, luogo(21), SPENTO);
    scena_.velo(t, 364, ALTO - 364); t.rettangolo(0, 364, LARGO, 1, AMBRA);
    int y = medio_.paragrafo(t, 16, 374, LARGO - 32, "Louie: " + x("volo.louie." + n(c_.stato().atto())), ACQUA) + 3;
    y = medio_.paragrafo(t, 16, y, LARGO - 32, T("Si decolla dal piazzale del drive-in. Fotografa la colonna e torna con il carburante che hai: vedrai dove colpiranno nei prossimi tre giorni.", "You take off from the drive-in lot. Photograph the column and get back on the fuel you have: you’ll see where they strike over the next three days.") + std::string(c_.episodi() & FRONTE ? T(" Con le foto, l’aviazione manda un jet in più al convoglio di questo atto.", " With the photos, the air force sends one more jet to this act’s convoy.") : ""), CREMA);
    const auto v = voci_volo();
    scelta_ = std::clamp(scelta_, 0, static_cast<int>(v.size()) - 1);
    for (int i = 0; i < static_cast<int>(v.size()); ++i) bottone(t, 16, std::max(y + 4, 430) + i * 35, LARGO - 32, 30, v[u(i)], i, true);
    return;
  }
  valle_.colori(p, aereo_.ora);
  if (carta_) { disegna_carta_volo(t); return; }
  if (album_aperto_) { disegna_album(t); return; }
  const Stato_volo& s = volo_->stato();
  Valle::Vista v = aereo_;
  const auto fra = [&](float a, float b) { return a + (b - a) * frazione; };
  v.x = fra(aereo_prima_.x, aereo_.x); v.y = fra(aereo_prima_.y, aereo_.y); v.rotta = aereo_prima_.rotta + giro(aereo_.rotta - aereo_prima_.rotta) * frazione;
  v.virata = fra(aereo_prima_.virata, aereo_.virata); v.scala = fra(aereo_prima_.scala, aereo_.scala); v.aria = fra(aereo_prima_.aria, aereo_.aria);
  valle_.disegna(t, *volo_, v);

  const int mezzo = (Valle::Y0 + Valle::Y1) / 2;
  // i confini del settore, e quanto costa passarli
  if (tappa_ == 1) {
    const auto tratti = [&](int x, int y, int w, int h) { for (int k = 0; k < std::max(w, h); k += 12) for (int i = 0; i < 5; ++i) { const int a = x + (w ? k + i : 0), b = y + (h ? k + i : 0); if (b >= Valle::Y0 && b < Valle::Y1) t.pixel(a, b, CREMA); } };
    const int x0 = Valle::schermo_x(v, static_cast<float>(s.posto % VL * Valle::SW)), y0 = Valle::schermo_y(v, static_cast<float>(s.posto / VL * Valle::SH)), w = static_cast<int>(Valle::SW * v.scala), h = static_cast<int>(Valle::SH * v.scala);
    tratti(x0, y0, w, 0); tratti(x0, y0 + h, w, 0); tratti(x0, y0, 0, h); tratti(x0 + w, y0, 0, h);
    if (!libera_ || !cloche_) for (int k = 0; k < 4; ++k) {
      const int q = Volo::vicino(s.posto, k);
      if (q < 0) continue;
      const int bx = std::array{LARGO / 2 - 32, LARGO - 250, LARGO / 2 - 32, 14}[u(k)], by = std::array{Valle::Y0 + 8, mezzo - 13, Valle::Y1 - 34, mezzo - 13}[u(k)], costo = volo_->costo(q);
      const bool si = volo_->posso(k);
      t.rettangolo(bx, by, 64, 26, si ? TASTO_VIVO : NOTTE); t.cornice(bx, by, 64, 26, !si ? BORDO : costo == 3 ? ROSSO : AMBRA);
      medio_.al_centro(t, bx + 32, by + 5, std::string(std::array{"↑ ", "→ ", "↓ ", "← "}[u(k)]) + (libera_ ? "" : n(costo)), !si ? SPENTO : costo == 3 ? ROSSO : CREMA);
      if (!cloche_) zone_.push_back({bx, by, 64, 26, [this, k] { comanda_volo(k); }, -1});
    }
  }
  // base e segnale: le parentesi sul posto, o una freccia sul bordo
  const auto segnala = [&](float wx, float wy, Colore c, const std::string& nome) {
    const int x = Valle::schermo_x(v, wx), y = Valle::schermo_y(v, wy), r = 40 + ((tempo_volo_ / 6) & 3);
    if (x > 30 && x < LARGO - 30 && y > Valle::Y0 + 30 && y < Valle::Y1 - 30) {
      for (const int a : {-1, 1}) for (const int b : {-1, 1}) { t.rettangolo(x + a * r - (a > 0 ? 11 : 0), y + b * r, 12, 2, c); t.rettangolo(x + a * r, y + b * r - (b > 0 ? 11 : 0), 2, 12, c); }
      return;
    }
    const float a = std::atan2(wy - v.y, wx - v.x), ca = std::cos(a), sa = std::sin(a), k = std::min(250 / std::max(.01f, std::abs(ca)), 150 / std::max(.01f, std::abs(sa)));
    const int fx = LARGO / 2 + static_cast<int>(ca * k), fy = mezzo + static_cast<int>(sa * k);
    for (int d = 0; d < 16; ++d) for (int l = -d / 2; l <= d / 2; ++l) { const int qx = fx + static_cast<int>(ca * static_cast<float>(8 - d) - sa * static_cast<float>(l)), qy = fy + static_cast<int>(sa * static_cast<float>(8 - d) + ca * static_cast<float>(l)); t.rettangolo(qx, qy, 2, 2, c); }
    const int w = medio_.misura(nome) + 8, tx = std::clamp(fx - static_cast<int>(ca * 34) - w / 2, 4, LARGO - w - 4), ty = fy - static_cast<int>(sa * 26) - 9;
    t.rettangolo(tx, ty, w, 18, NOTTE); medio_.scrivi(t, tx + 4, ty + 1, nome, c);
  };
  if (tappa_ == 1 && !libera_) segnala(Valle::centro_x(volo_->meta()), Valle::centro_y(volo_->meta()), s.foto ? VERDE : AMBRA, n(Volo::distanza(s.posto, volo_->meta())));
  if (tappa_ == 1 && libera_) {
    for (const Punto& q : Valle::luoghi()) {                      // i nomi di quello che si vede sotto
      const int x = Valle::schermo_x(v, q.x), y = Valle::schermo_y(v, q.y);
      if (x < 0 || x >= LARGO - 180 || y < Valle::Y0 + 50 || y >= Valle::Y1 - 10) continue;
      const std::string nome = luogo(q.luogo);
      const int w = piccolo_.misura(nome) + 8;
      t.rettangolo(x - w / 2, y - 46, w, 15, NOTTE); piccolo_.scrivi(t, x - w / 2 + 4, y - 45, nome, album_.contains(q.luogo) ? VERDE : CREMA); t.rettangolo(x, y - 31, 1, 12, CREMA);
    }
    if (rotta_) { const int m = meta_volo(); segnala(Valle::centro_x(m), Valle::centro_y(m), ACQUA, n(Volo::distanza(s.posto, m))); }
  }
  if (tappa_ == 1) radar(t);
  if (foto_t_ < 3) t.rettangolo(0, Valle::Y0, LARGO, Valle::Y1 - Valle::Y0, BIANCO);             // il lampo
  else if (foto_t_ < 100 && tappa_ < 3) mostra_foto(t, 16, Valle::Y0 + 12 - std::max(0, foto_t_ - 88) * 18);

  t.rettangolo(0, 0, LARGO, 28, NOTTE); t.rettangolo(0, 27, LARGO, 1, AMBRA);
  t.rettangolo(0, Valle::Y1, LARGO, ALTO - Valle::Y1, NOTTE); t.rettangolo(0, Valle::Y1, LARGO, 1, AMBRA);
  int px = medio_.scrivi(t, 12, 5, T("Ali sulla valle", "Wings over the Valley"), AMBRA) + 20;
  if (!libera_) {
    px = medio_.scrivi(t, px, 5, T("Carburante ", "Fuel ") + n(s.serbatoio) + "/" + n(s.capacita), s.serbatoio <= 4 ? ROSSO : CREMA) + 8;
    const int passo = std::max(4, 200 / s.capacita);
    t.rettangolo(px, 8, passo * s.capacita + 1, 11, BUIO);
    for (int i = 0; i < s.capacita; ++i) t.rettangolo(px + 1 + i * passo, 9, passo - 1, 9, i < s.serbatoio ? (s.serbatoio <= 4 ? ROSSO : VERDE) : TASTO);
    px += passo * s.capacita + 20;
  } else px = medio_.scrivi(t, px, 5, T("Album ", "Album ") + n(static_cast<long>(album_.size())) + "/" + n(static_cast<long>(Valle::luoghi().size()) + 1), CREMA) + 20;
  px = medio_.scrivi(t, px, 5, T("Settore ", "Sector ") + posto(s.posto), SPENTO) + 20;
  if (cloche_) medio_.scrivi(t, px, 5, n(std::lround(velocita_ * 22)) + " km/h", SPENTO);
  medio_.a_destra(t, LARGO - 12, 5, libera_ ? T("Volo libero", "Free flight") : T("Giorno ", "Day ") + n(c_.stato().giorno + 1) + "  " + (c_.stato().ora == 9 ? "09:00" : "15:00"), SPENTO);

  const auto tasto = [&](int i, int quanti, std::string s1, Tasto k, Colore c) { const int w = (LARGO - 12) / quanti; bottone(t, 8 + i * w, 464, w - 4, 26, {std::move(s1), "", [this, k] { premi_volo(k); }, c}, -1, false); };
  const std::string quota = std::string("{F} ") + (quota_ == 0 ? T("Bassa", "Low") : quota_ == 1 ? T("Media", "Medium") : T("Alta", "High")), guida = std::string("{R} ") + (cloche_ ? T("Cloche", "Stick") : T("A settori", "By sector"));
  const int quanti = libera_ ? 8 : 7;
  tasto(0, quanti, T("{Spazio} Foto", "{Space} Photo"), Tasto::spazio, AMBRA);
  tasto(1, quanti, quota, Tasto::getto, CREMA);
  tasto(2, quanti, guida, Tasto::segnale, cloche_ ? ACQUA : CREMA);
  tasto(3, quanti, std::string("{G} ") + T("Rotta", "Route"), Tasto::guida, rotta_ ? ACQUA : CREMA);
  tasto(4, quanti, std::string("{M} ") + T("Carta", "Map"), Tasto::mappa, CREMA);
  tasto(5, quanti, "{J} Album", Tasto::taccuino, CREMA);
  if (libera_) {
    tasto(6, quanti, std::string("{E} ") + std::array{T("Alba", "Dawn"), T("Giorno", "Day"), T("Tramonto", "Sunset"), T("Notte", "Night")}[u(ora_volo_)], Tasto::usa, AMBRA);
    tasto(7, quanti, std::string("{H} ") + std::array{T("Calmo", "Calm"), T("Brezza", "Breeze"), T("Vento", "Wind")}[u(vento_)], Tasto::pannello, vento_ ? ACQUA : CREMA);
  } else tasto(6, quanti, std::string("{P} ") + T("Pausa", "Pause"), Tasto::pausa, CREMA);
  const auto [avviso, tinta] = avviso_volo();
  medio_.paragrafo(t, 12, 498, LARGO - 24, avviso, tinta, 2);

  if (!pausa_ && tappa_ != 3) return;
  zone_.clear();
  const auto voci = voci_volo();
  const int W = 700, X = (LARGO - W) / 2, H = (tappa_ == 3 ? 232 : 92) + static_cast<int>(voci.size()) * 36, Y = Valle::Y0 + (Valle::Y1 - Valle::Y0 - H) / 2;
  t.rettangolo(X, Y, W, H, NOTTE); t.cornice(X, Y, W, H, AMBRA);
  int y = Y + 44;
  if (tappa_ == 3) {
    const bool bene = s.esito == 1;
    grande_.scrivi(t, X + 20, Y + 12, bene ? T("Fotografie consegnate", "Photos delivered") : T("Atterraggio di fortuna", "Forced landing"), bene ? VERDE : ROSSO);
    medio_.paragrafo(t, X + 20, y, s.foto ? W - Valle::FW - 60 : W - 40, x(bene ? "volo.riuscito" : "volo.perso"), CREMA, 3);
    y += 56;
    const Cronaca_volo& q = volo_->cronaca();
    const std::array<std::pair<const char*, std::string>, 6> dati{{{T("Settori percorsi", "Sectors flown"), n(static_cast<long>(volo_->registro().size()))}, {T("Raffiche attraversate", "Gusts crossed"), n(q.raffiche)}, {T("Inversioni di rotta", "U-turns"), n(q.tornanti)}, {T("Carburante avanzato", "Fuel left"), n(s.serbatoio) + "/" + n(s.capacita)}, {T("Tempo di volo", "Flight time"), n(tempo_volo_ / 1500) + ":" + due(tempo_volo_ / 25 % 60)}, {T("Nell’album", "In the album"), n(static_cast<long>(album_.size())) + "/" + n(static_cast<long>(Valle::luoghi().size()) + 1)}}};
    for (std::size_t i = 0; i < dati.size(); ++i) { const int cy = y + static_cast<int>(i) * 18; medio_.scrivi(t, X + 20, cy, dati[i].first, SPENTO); medio_.a_destra(t, X + 250, cy, dati[i].second, CREMA); }
    if (bene) {
      medio_.scrivi(t, X + 274, y, T("Le lastre mostrano", "The plates show"), AMBRA);
      int k = 1;
      for (int g = c_.stato().giorno + 1; g < std::min<int>(GIORNI, c_.stato().giorno + 4); ++g, ++k) { const Turno& d = c_.stato().giorni[u(g)]; medio_.scrivi(t, X + 274, y + k * 18, T("Giorno ", "Day ") + n(g + 1) + "  " + area(d.zona) + " " + (d.danno ? "−" + n(d.danno) : "0"), d.danno > 1 ? ROSSO : CREMA); }
      if (k == 1) medio_.paragrafo(t, X + 274, y + 18, 190, T("Non ci saranno altre notti dopo questa.", "There are no more nights after this one."), CREMA, 3);
    }
    const int id = foto_id_, voto = polaroid_voto_;
    if (s.foto) { foto_id_ = FORMICHE; polaroid_voto_ = voto_foto_; mostra_foto(t, X + W - Valle::FW - 30, Y + 14); foto_id_ = id; polaroid_voto_ = voto; }
    y += 124;
  } else {
    grande_.scrivi(t, X + 20, Y + 12, T("Pausa", "Paused"), AMBRA);
    y = medio_.paragrafo(t, X + 20, y, W - 40, libera_ ? T("Vola dove vuoi e riempi l’album. F cambia quota, E l’ora del giorno, H il vento.", "Fly anywhere and fill the album. F changes height, E the time of day, H the wind.") : T("Ogni settore costa 1, quelli con le raffiche 3. La foto scatta da sola sul segnale giallo; poi torna al piazzale.", "Each sector costs 1, gusty ones cost 3. The camera fires by itself over the yellow signal; then head back to the lot."), CREMA, 2) + 6;
  }
  scelta_ = std::clamp(scelta_, 0, static_cast<int>(voci.size()) - 1);
  for (int i = 0; i < static_cast<int>(voci.size()); ++i) bottone(t, X + 20, y + i * 36, tappa_ == 3 ? W - Valle::FW - 70 : W - 40, 30, voci[u(i)], i, true);
}
