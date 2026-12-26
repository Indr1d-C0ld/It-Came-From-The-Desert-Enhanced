// L'ospedale visto da Gioco: comandi, pannello laterale, pausa, ritorno alla campagna. La partita libera non tocca la campagna.
#include <algorithm>

#include "app/gioco.hpp"

using namespace nucleo;
using namespace grafica;

namespace { std::string n(long v) { return std::to_string(v); } }

void Gioco::entra_reparto(bool libera) {
  if (!libera && !c_.ricoverato()) return;
  fuga_.emplace(libera ? c_.stato().seme * 1664525u + static_cast<std::uint32_t>(++libere_) * 977u : seme_fuga(c_));
  libera_ = libera;
  corsia_.riparti();
  pausa_ = false; scelta_ = 0; vista_ = Vista::scena;
  suoni_.push_back("suono/elbell");
}

void Gioco::lascia_reparto() {
  const int esito = fuga_->stato().esito;
  fuga_.reset();
  pausa_ = false; scelta_ = 0;
  if (!std::exchange(libera_, false)) scegli(esito > 0 ? RESTA + esito : RESTA);
}

void Gioco::muovi_reparto(int j) {
  const Fuga prima = *fuga_;
  if (!fuga_->muovi(j)) return;
  corsia_.mossa(prima, *fuga_);
  const auto a = fuga_->stato().avviso;
  suoni_.push_back(a == Cenno::preso ? "suono/hurt1" : a == Cenno::tesserino || a == Cenno::kit ? "suono/met" : a == Cenno::scale || a == Cenno::uscita ? "suono/elbell" : "suono/click");
  if (fuga_->stato().esito) scelta_ = 0;
}

std::vector<Gioco::Voce> Gioco::voci_reparto() {
  std::vector<Voce> v;
  const auto metti = [&](std::string s, std::function<void()> f) { v.push_back({std::move(s), "", std::move(f), CREMA}); };
  if (fuga_->stato().esito) {
    if (libera_) metti(T("Un’altra notte", "Another night"), [this] { entra_reparto(true); });
    metti(libera_ ? T("Torna al gioco", "Back to the game") : T("Torna alla campagna", "Return to campaign"), [this] { lascia_reparto(); });
    return v;
  }
  metti(T("Riprendi", "Resume"), [this] { pausa_ = false; });
  metti(T("Impostazioni", "Settings"), [this] { apri_impostazioni(); });
  if (!libera_) {
    metti(T("Salva", "Save"), [this] { avvisa(salva() ? T("Fuga salvata", "Escape saved") : T("Salvataggio non riuscito", "Could not save")); });
    metti(T("Carica", "Load"), [this] { avvisa(carica() ? T("Partita caricata", "Game loaded") : T("Nessuna partita valida", "No valid save")); });
  }
  metti("Italiano / English", [this] { opzione(Impostazioni::lingua, t_.italiano); });
  metti(libera_ ? T("Lascia la prova", "Leave practice") : T("Resta a letto fino alle 15", "Stay in bed until 15:00"), [this] { lascia_reparto(); });
  return v;
}

void Gioco::premi_reparto(Tasto k) {
  if (pausa_ || fuga_->stato().esito) {
    if (!fuga_->stato().esito && (k == Tasto::esc || k == Tasto::pausa)) { pausa_ = false; return; }
    const auto v = voci_reparto();
    const int m = static_cast<int>(v.size());
    scelta_ = std::clamp(scelta_, 0, m - 1);
    if (k == Tasto::giu) scelta_ = (scelta_ + 1) % m;
    if (k == Tasto::su) scelta_ = (scelta_ + m - 1) % m;
    const int i = k == Tasto::invio ? scelta_ : k >= Tasto::n1 && k <= Tasto::n9 ? static_cast<int>(k) - static_cast<int>(Tasto::n1) : -1;
    if (i >= 0 && i < m) { const auto f = v[static_cast<std::size_t>(i)].fai; f(); }
    return;
  }
  const int pos = fuga_->stato().pos;
  switch (k) {
    case Tasto::su: muovi_reparto(pos - 3); break;
    case Tasto::giu: muovi_reparto(pos + 3); break;
    case Tasto::sinistra: muovi_reparto(pos - 1); break;
    case Tasto::destra: muovi_reparto(pos + 1); break;
    case Tasto::spazio: muovi_reparto(pos); break;
    case Tasto::guida: if (fuga_->chiedi()) suoni_.push_back("suono/met"); break;
    case Tasto::esc: case Tasto::pausa: pausa_ = true; scelta_ = 0; break;
    case Tasto::salva: if (!libera_) avvisa(salva() ? T("Fuga salvata", "Escape saved") : T("Salvataggio non riuscito", "Could not save")); break;
    case Tasto::carica: avvisa(carica() ? T("Partita caricata", "Game loaded") : T("Nessuna partita valida", "No valid save")); break;
    default: break;
  }
}

void Gioco::clic_reparto(int px, int py) {
  if (pausa_ || fuga_->stato().esito) return;
  for (const int j : fuga_->mosse()) {
    const auto [x, y] = Fuga::punto(fuga_->stato().piano, j);
    const int dx = px - Corsia::X0 - x, dy = py - Corsia::Y0 - y;
    if (dx * dx + dy * dy < 45 * 45) { muovi_reparto(j); return; }
  }
}

std::string Gioco::avviso_reparto() const {
  const Reparto& s = fuga_->stato();
  if (s.consiglio >= 0) return T("Il biglietto di Judy indica l’incrocio verde.", "Judy’s note points to the green crossing.");
  switch (s.avviso) {
    case Cenno::inizio: return T("Judy ha lasciato il pass sul carrello.", "Judy left her pass on the cart.");
    case Cenno::attesa: return T("Trattieni il respiro.", "You hold your breath.");
    case Cenno::cammina: return T("Le pattuglie si sono mosse.", "The patrols have moved.");
    case Cenno::preso: return T("Ti hanno fermato. Al secondo fermo resti qui.", "Caught. A second stop keeps you here.");
    case Cenno::tesserino: return T("Pass recuperato.", "Pass recovered.");
    case Cenno::scale: return T("Sei al piano inferiore.", "You made it downstairs.");
    case Cenno::kit: return T("Kit recuperato.", "Kit recovered.");
    case Cenno::uscita: return s.kit ? T("Kit consegnato.", "Kit delivered.") : T("Sei fuori.", "You’re out.");
  }
  return {};
}

void Gioco::disegna_reparto(Tela& t, Tavolozza& p, float frazione) {
  const Reparto& s = fuga_->stato();
  corsia_.disegna(t, *fuga_, pausa_ ? 1 : frazione);
  corsia_.colori(p, *fuga_);
  t.rettangolo(0, 0, LARGO, 30, NOTTE); t.rettangolo(0, 510, LARGO, 30, NOTTE); t.rettangolo(768, 30, 192, 480, NOTTE);
  t.rettangolo(0, 29, LARGO, 1, AMBRA); t.rettangolo(0, 510, LARGO, 1, AMBRA); t.rettangolo(768, 30, 1, 480, BORDO);
  // in alto
  int x = medio_.scrivi(t, 12, 7, T("Ospedale Melville", "Melville Hospital"), AMBRA) + 20;
  x = medio_.scrivi(t, x, 7, T("Piano ", "Floor ") + n(2 - s.piano), CREMA) + 20;
  x = medio_.scrivi(t, x, 7, T("Mosse ", "Moves ") + n(s.mosse), CREMA) + 20;
  x = medio_.scrivi(t, x, 7, T("Fermi", "Stops"), CREMA) + 8;
  for (int i = 0; i < 2; ++i) t.rettangolo(x + i * 14, 9, 11, 13, i < s.fermi ? ROSSO : BORDO);
  x += 48;
  if (s.tesserino) x = medio_.scrivi(t, x, 7, "Pass", VERDE) + 14;
  if (s.kit) medio_.scrivi(t, x, 7, "Kit", VERDE);
  medio_.a_destra(t, LARGO - 12, 7, libera_ ? std::string(T("Partita libera", "Free play")) : T("Giorno ", "Day ") + n(c_.stato().giorno + 1) + T(", ore 9", ", 9:00"), SPENTO);
  medio_.scrivi(t, 12, 517, avviso_reparto(), s.avviso == Cenno::preso ? ROSSO : ACQUA);
  medio_.a_destra(t, LARGO - 12, 517, T("{Frecce} o clic: muovi   {Spazio}: aspetta   {Esc}: pausa", "{Arrows} or click: move   {Space}: wait   {Esc}: pause"), SPENTO);
  // a destra: che cosa fare
  constexpr int X = 780, W = 168;
  const std::string capo = s.piano ? T("Porta sud", "South door") : s.tesserino ? T("Le scale", "The stairs") : T("Il pass di Judy", "Judy’s pass");
  const std::string testo = s.piano ? (s.kit ? T("Porta il kit fuori dalla porta a sud.", "Take the kit out through the south door.") : T("Esci a sud. Il kit a nord-ovest è facoltativo: ripara 1 punto nel distretto più debole.", "Exit south. The kit in the northwest is optional: it repairs 1 point in the weakest district."))
                            : s.tesserino ? T("Raggiungi il riquadro dorato vicino al vano scale.", "Reach the gold frame by the stairwell.") : T("Raggiungi il pass in alto a destra, poi le scale.", "Reach the pass in the upper right, then the stairs.");
  int y = medio_.paragrafo(t, X, 42, W, capo, AMBRA) + 6;
  medio_.paragrafo(t, X, y, W, testo, CREMA);
  // le mosse, disposte come le frecce
  const auto tasto = [&](int cx, int cy, const char* nome, int j, Tasto k) {
    const auto m = fuga_->mosse();
    const bool si = std::find(m.begin(), m.end(), j) != m.end(), male = si && fuga_->rischio(j);
    bottone(t, X + cx * 57, 232 + cy * 34, 56, 30, {std::string(nome) + (male ? " !" : ""), "", [this, k] { premi_reparto(k); }, static_cast<Colore>(!si ? BORDO : male ? ROSSO : ACQUA)}, -1, false);
  };
  tasto(1, 0, "  ↑", s.pos - 3, Tasto::su);
  tasto(0, 1, "  ←", s.pos % 3 ? s.pos - 1 : -1, Tasto::sinistra);
  tasto(1, 1, T("Stai", "Wait"), s.pos, Tasto::spazio);
  tasto(2, 1, "  →", s.pos % 3 < 2 ? s.pos + 1 : -1, Tasto::destra);
  tasto(1, 2, "  ↓", s.pos + 3, Tasto::giu);
  const int resta = Fuga::BIGLIETTI - s.consigli;
  bottone(t, X, 344, W, 28, {T("{G}  Biglietto · ", "{G}  Judy’s note · ") + n(resta), "", [this] { premi_reparto(Tasto::guida); }, static_cast<Colore>(resta ? VERDE : BORDO)}, -1, false);
  y = 386;
  for (const auto& [c, r] : std::initializer_list<std::pair<Colore, const char*>>{{ACQUA, T("Passaggio sicuro", "Safe move")}, {ROSSO, T("Qui ti fermano", "You get caught")}, {AMBRA, T("La tua meta", "Your goal")}}) {
    t.rettangolo(X, y + 3, 9, 9, c); piccolo_.scrivi(t, X + 16, y, r, CREMA); y += 18;
  }
  piccolo_.paragrafo(t, X, y + 4, W, T("Le torce puntano dove le pattuglie stanno andando.", "Flashlights point where the patrols are heading."), SPENTO);

  if (!pausa_ && (!s.esito || corsia_.in_moto())) return;
  zone_.clear();
  const auto v = voci_reparto();
  const int LW = 560, LX = (768 - LW) / 2, LH = (s.esito ? 176 : 100) + static_cast<int>(v.size()) * 36, LY = 30 + (480 - LH) / 2;
  t.rettangolo(LX, LY, LW, LH, NOTTE); t.cornice(LX, LY, LW, LH, AMBRA);
  grande_.scrivi(t, LX + 20, LY + 14, !s.esito ? T("Pausa", "Paused") : s.esito > 0 ? T("Fuori dal Melville", "Out of Melville") : T("Sotto osservazione", "Under observation"), s.esito < 0 ? ROSSO : AMBRA);
  std::string racconto = T("Le pattuglie si muovono solo quando ti muovi tu.", "The patrols only move when you do.");
  if (s.esito < 0) racconto = this->x("ricovero.10");
  if (s.esito > 0) racconto = s.kit ? T("Hai raggiunto la strada con il kit sotto il camice. Alla clinica da campo sapranno che farne.", "You reach the street with the kit under your gown. The field clinic will know what to do with it.") : T("Hai raggiunto la strada. La città si sveglia adesso, e ha ancora bisogno di te.", "You reach the street. The town is just waking up, and it still needs you.");
  y = medio_.paragrafo(t, LX + 20, LY + 46, LW - 40, racconto, CREMA) + 10;
  if (s.esito) {
    const std::array<std::pair<const char*, int>, 4> dati{{{T("Mosse", "Moves"), s.mosse}, {T("Attese", "Waits"), s.attese}, {T("Fermi", "Stops"), s.fermi}, {T("Biglietti usati", "Notes used"), s.consigli}}};
    for (std::size_t i = 0; i < 4; ++i) {
      const int cx = LX + 20 + static_cast<int>(i % 2) * 265, cy = y + static_cast<int>(i / 2) * 22;
      medio_.scrivi(t, cx, cy, dati[i].first, SPENTO); medio_.a_destra(t, cx + 235, cy, n(dati[i].second), CREMA);
    }
    y += 56;
  }
  scelta_ = std::clamp(scelta_, 0, static_cast<int>(v.size()) - 1);
  for (int i = 0; i < static_cast<int>(v.size()); ++i) bottone(t, LX + 20, y + i * 36, LW - 40, 30, v[static_cast<std::size_t>(i)], i, true);
}
