// Il duello al drive-in visto da Gioco: ritmo, mosse, racconto, statistiche, ritorno alla campagna. La serie libera non tocca la campagna.
#include <algorithm>

#include "app/gioco.hpp"

using namespace nucleo;
using namespace grafica;

namespace {
std::string n(long v) { return std::to_string(v); }
constexpr int TEMPO = 70, CADUTA = 44;                            // 2,8 secondi per scegliere; quanto si guarda la scena finale prima del riepilogo
constexpr std::array<const char*, 4> RIVALI{"Nick", "Eddie", "Billy Bob", "Ice"};
constexpr std::array<int, 4> GRUPPI{0, 1, 3, 2};                  // ognuno ha il suo gruppo di sequenze originali
}  // namespace

void Gioco::entra_duello(bool libero, int chi) {
  const bool bob = !libero && chi == 2;                          // alla sede di Nettuno: la scena resta dietro, e ci si torna dopo
  if (!libero && !(bob ? std::ranges::count(c_.mosse_nettuno(), int{BOB_VINTO}) > 0 : c_.duello())) return;
  foglietto_ = -1;
  if (libero && chi == 0) { serie_.clear(); ++libere_; }
  libera_ = libero;
  rivale_ = libero || bob ? chi : 3;
  const std::uint32_t dado = (c_.stato().seme * 1664525u + static_cast<std::uint32_t>(libere_) * 977u + static_cast<std::uint32_t>(serie_.size()) * 131u) % 80000u;
  duello_.emplace(libero ? dado * 12 + static_cast<std::uint32_t>(GRUPPI[static_cast<std::size_t>(chi)]) * 3 + dado / 7 % 3 : c_.stato().seme, chi == 3);
  arena_.riparti(static_cast<Rivale>(rivale_), bob);
  azione_.reset(); ultimo_.reset();
  if (!libero || chi == 0) ritmo_ = -1;
  resta_ = TEMPO; fine_ = 0;
  arena_.passo(*duello_, azione_, false);
  pausa_ = false; scelta_ = 0; vista_ = Vista::scena;
  suoni_.push_back("suono/elbell");
}

void Gioco::lascia_duello(bool ritirata) {
  const int esito = ritirata ? 2 : duello_->stato().esito;
  const bool bob = da_bob();
  duello_.reset(); azione_.reset();
  pausa_ = false; scelta_ = 0;
  if (bob) { decide_nettuno(esito == 1 ? BOB_VINTO : esito == -1 ? BOB_FERISCE : BOB_LASCIATO); return; }
  if (!std::exchange(libera_, false) && esito) scegli(esito == 1 ? LAMA_VINTA : esito == -1 ? LAMA_PERSA : LAMA_PARI);
}

void Gioco::mossa_duello(int m) {
  if (pausa_ || ritmo_ < 0 || azione_ || !duello_->posso(m)) return;
  azione_ = Azione{*duello_->scambia(m), 0};
  resta_ = TEMPO;
}

void Gioco::passo_duello() {
  if (pausa_) return;
  if (azione_) {
    const Scambio& q = azione_->q;
    if (++azione_->eta == q.contatto) suoni_.push_back(q.persi ? "suono/hurt1" : q.dati ? "suono/stab1" : q.difesa || q.fermato ? "suono/compair" : "suono/wooosh");
    if (azione_->eta >= Arena::DURATA) { ultimo_ = q; azione_.reset(); }
  } else if (duello_->stato().esito) {
    if (fine_ < CADUTA && ++fine_ == CADUTA) { scelta_ = 0; if (libera_) serie_.push_back(duello_->stato().esito); }
  } else if (ritmo_ > 0 && --resta_ <= 0) mossa_duello(GUARDIA);
  arena_.passo(*duello_, azione_, duello_->stato().esito && !azione_);
}

std::string Gioco::nome_mossa(int m) const {
  static constexpr std::array<std::array<const char*, 2>, 7> V{{{"Guardia", "Guard"}, {"Schivata", "Dodge"}, {"Parata", "Block"}, {"Schivata", "Dodge"}, {"Affondo", "Thrust"}, {"Fendente", "Slash"}, {"Finta", "Feint"}}};
  return V[static_cast<std::size_t>(m)][t_.italiano ? 0 : 1];
}

// Come risponde ciascuno: Nick parla poco, Eddie troppo, Billy Bob vende qualcosa, Ice recita
std::string Gioco::voce_rivale() const {
  static constexpr std::array<std::array<std::array<const char*, 2>, 5>, 4> V{{
    {{{"«Facciamola breve.»", "“Let’s make it quick.”"}, {"«Uh.»", "“Huh.”"}, {"«Resta giù.»", "“Stay down.”"}, {"«Fermo un po’.»", "“Hold still.”"}, {"«Ice non deve saperlo.»", "“Ice don’t need to know.”"}}},
    {{{"«Guarda che giacca, Doc. Se me la tagli la ripaghi.»", "“Check the jacket, Doc. Cut it and you buy it.”"}, {"«La giacca! La GIACCA!»", "“The jacket! The JACKET!”"}, {"«Hai visto, Nick? Hai visto? Dimmi che hai visto!»", "“See that, Nick? You see that? Tell me you saw that!”"}, {"«Mancato! Quasi! No, mancato!»", "“Missed! Almost! No, missed!”"}, {"«Era il sole negli occhi. Sì, di notte.»", "“Sun was in my eyes. Yeah, at night.”"}}},
    {{{"«Amico, posso farti un prezzo speciale: vattene gratis.»", "“Friend, I got a special deal: leave for free.”"}, {"«Questo te lo metto in conto.»", "“That’s goin’ on your tab.”"}, {"«Merce di prima qualità, vero?»", "“Top quality merchandise, ain’t it?”"}, {"«Trattiamo, Doc. Si tratta sempre.»", "“Let’s negotiate, Doc. Always room to deal.”"}, {"«Affare fatto. Hai vinto tu.»", "“Done deal. You win.”"}}},
    {{{"", ""}, {"«Un graffio! È un graffio, ragazzi!»", "“A scratch! It’s a scratch, boys!”"}, {"«Che c’è, segaossa? Ti serve un dottore?»", "“What’s wrong, saw-bones? Need a doctor?”"}, {"«Balli bene, Doc. Balla ancora.»", "“Nice dancin’, Doc. Dance some more.”"}, {"", ""}}}}};
  const auto& r = V[static_cast<std::size_t>(rivale_)];
  const int e = duello_->stato().esito;
  if (da_bob()) {                                                // qui non vende niente: predica
    static constexpr std::array<std::array<const char*, 2>, 5> P{{{"«Mia figlia resta con la sua famiglia, fratello.»", "“My daughter stays with her family, brother.”"}, {"«La marea si ritira. Poi torna, fratello. Torna sempre.»", "“The tide goes out. Then it comes back, brother. It always does.”"}, {"«È Nettuno che mi guida la mano!»", "“Neptune himself is guiding my hand!”"}, {"«Sta’ fermo. Il mare è paziente, io no.»", "“Hold still. The sea is patient. I ain’t.”"}, {"«Un segno... mi avevano promesso un segno...»", "“A sign... I was promised a sign...”"}}};
    const int k = ritmo_ < 0 || !ultimo_ ? 0 : duello_->stato().esito == 1 ? 4 : duello_->stato().esito ? 2 : ultimo_->dati ? 1 : ultimo_->persi ? 2 : 3;
    return P[static_cast<std::size_t>(k)][t_.italiano ? 0 : 1];
  }
  if (rivale_ == 3 && ritmo_ < 0) return x("lama.invito");
  if (rivale_ == 3 && e == 1) return x("lama.vinta");
  if (rivale_ == 3 && e == 2) return x("lama.ritiro");
  const int k = ritmo_ < 0 || !ultimo_ ? 0 : e == 1 ? 4 : e ? 2 : ultimo_->dati ? 1 : ultimo_->persi ? 2 : 3;
  const char* s = r[static_cast<std::size_t>(k)][t_.italiano ? 0 : 1];
  return *s ? s : std::string(T("«Avanti, segaossa.»", "“Come on, saw-bones.”"));
}

std::vector<Gioco::Voce> Gioco::voci_duello() {
  std::vector<Voce> v;
  const auto metti = [&](std::string s, std::function<void()> f) { v.push_back({std::move(s), "", std::move(f), CREMA}); };
  const int e = duello_->stato().esito;
  if (e) {
    if (!libera_) { metti(e == -1 ? T("Apri gli occhi", "Open your eyes") : T("Torna alla campagna", "Return to campaign"), [this] { lascia_duello(false); }); return v; }
    if (e == 1 && rivale_ < 3) metti(std::string(T("Prossimo rivale: ", "Next rival: ")) + RIVALI[static_cast<std::size_t>(rivale_ + 1)], [this] { entra_duello(true, rivale_ + 1); });
    else if (e == 1) metti(T("Nuova serie", "New series"), [this] { entra_duello(true, 0); });
    else metti(T("Rivincita", "Rematch"), [this] { const int r = ritmo_; entra_duello(true, rivale_); ritmo_ = r; });
    metti(T("Torna al gioco", "Back to the game"), [this] { lascia_duello(false); });
    return v;
  }
  if (ritmo_ < 0) {
    const auto via = [this](int r) { ritmo_ = r; resta_ = TEMPO; scelta_ = 0; suoni_.push_back("suono/click"); };
    metti(T("A turni · leggi la mossa e pensaci", "Turn-based · read his move, take your time"), [via] { via(0); });
    metti(T("A tempo · 2,8 secondi per rispondere", "Timed · 2.8 seconds to respond"), [via] { via(1); });
    metti(T("A occhio · a tempo, senza scritte: guarda le mani", "By eye · timed, no captions: watch his hands"), [via] { via(2); });
    if (da_bob()) metti(T("Un passo indietro", "Step back"), [this] { duello_.reset(); entra_nettuno(); foglietto_ = static_cast<int>(copione().size()) - 1; });
    else metti(T("Non oggi", "Not today"), [this] { duello_.reset(); libera_ = false; scelta_ = 0; });
    return v;
  }
  metti(T("Riprendi", "Resume"), [this] { pausa_ = false; });
  metti(T("Impostazioni", "Settings"), [this] { apri_impostazioni(); });
  if (!libera_) {
    metti(T("Salva", "Save"), [this] { avvisa(salva() ? T("Duello salvato", "Duel saved") : T("Salvataggio non riuscito", "Could not save")); });
    metti(T("Carica", "Load"), [this] { avvisa(carica() ? T("Partita caricata", "Game loaded") : T("Nessuna partita valida", "No valid save")); });
  }
  metti("Italiano / English", [this] { opzione(Impostazioni::lingua, t_.italiano); });
  metti(libera_ ? T("Lascia la prova", "Leave practice") : da_bob() ? T("Sganciati: Jackie resta con lui", "Break away: Jackie stays with him") : T("Ritirati: perdi la mattina", "Withdraw: lose the morning"), [this] { lascia_duello(true); });
  return v;
}

void Gioco::premi_duello(Tasto k) {
  if (pausa_ || ritmo_ < 0 || fine_ >= CADUTA) {
    if (pausa_ && (k == Tasto::esc || k == Tasto::pausa)) { pausa_ = false; return; }
    const auto v = voci_duello();
    const int m = static_cast<int>(v.size());
    scelta_ = std::clamp(scelta_, 0, m - 1);
    if (k == Tasto::giu) scelta_ = (scelta_ + 1) % m;
    if (k == Tasto::su) scelta_ = (scelta_ + m - 1) % m;
    const int i = ritmo_ < 0 && k == Tasto::esc ? m - 1 : k == Tasto::invio ? scelta_ : k >= Tasto::n1 && k <= Tasto::n9 ? static_cast<int>(k) - static_cast<int>(Tasto::n1) : -1;
    if (i >= 0 && i < m) { const auto f = v[static_cast<std::size_t>(i)].fai; f(); }
    return;
  }
  switch (k) {
    case Tasto::n1: case Tasto::destra: mossa_duello(SCHIVA_DX); break;
    case Tasto::sinistra: mossa_duello(SCHIVA_SX); break;
    case Tasto::n2: case Tasto::giu: mossa_duello(PARA); break;
    case Tasto::n3: case Tasto::su: mossa_duello(AFFONDO); break;
    case Tasto::n4: case Tasto::spazio: mossa_duello(FENDENTE); break;
    case Tasto::esc: case Tasto::pausa: if (!duello_->stato().esito) { pausa_ = true; scelta_ = 0; } break;
    case Tasto::salva: if (!libera_ && !duello_->stato().esito) avvisa(salva() ? T("Duello salvato", "Duel saved") : T("Salvataggio non riuscito", "Could not save")); break;
    case Tasto::carica: avvisa(carica() ? T("Partita caricata", "Game loaded") : T("Nessuna partita valida", "No valid save")); break;
    default: break;
  }
}

void Gioco::disegna_duello(Tela& t, Tavolozza& p) {
  const Stato_duello& s = duello_->stato();
  const std::string lui = RIVALI[static_cast<std::size_t>(rivale_)];
  arena_.disegna(t, *duello_, azione_);
  arena_.colori(p);
  t.rettangolo(0, 0, LARGO, 28, NOTTE); t.rettangolo(0, 27, LARGO, 1, AMBRA);
  t.rettangolo(0, Arena::Y1, LARGO, ALTO - Arena::Y1, NOTTE); t.rettangolo(0, Arena::Y1, LARGO, 1, AMBRA);
  const bool bob = da_bob();
  int x = medio_.scrivi(t, 12, 5, bob ? T("La lama di Billy Bob", "Billy Bob’s Blade") : T("Lame al drive-in", "Drive-in Blades"), AMBRA) + 20;
  x = medio_.scrivi(t, x, 5, T("Scambio ", "Exchange ") + n(std::min(s.scambi + (azione_ || s.esito ? 0 : 1), Lame::SCAMBI)) + "/" + n(Lame::SCAMBI), CREMA) + 20;
  if (ritmo_ >= 0) medio_.scrivi(t, x, 5, ritmo_ == 0 ? T("A turni", "Turn-based") : ritmo_ == 1 ? T("A tempo", "Timed") : T("A occhio", "By eye"), SPENTO);
  medio_.a_destra(t, LARGO - 12, 5, libera_ ? T("Serie libera: ", "Free series: ") + n(rivale_ + 1) + "/4" : luogo(bob ? 27 : LUOGO_DRIVE_IN), SPENTO);

  // la vita: lui sopra, tu sotto; mentre il colpo è in volo si vede ancora quella di prima
  std::array<int, 2> vita = s.vita;
  if (azione_ && azione_->eta < azione_->q.contatto) { vita[0] = std::min(Lame::VITA, vita[0] + azione_->q.persi); vita[1] = std::min(Lame::VITA, vita[1] + azione_->q.dati); }
  const auto tacche = [&](int px, int py, int quante, Colore c) {
    for (int i = 0; i < Lame::VITA; ++i) { t.rettangolo(px + i * 17, py, 15, 11, BUIO); t.rettangolo(px + i * 17 + 1, py + 1, 13, 9, i < quante ? c : Colore{TASTO}); if (i < quante) t.rettangolo(px + i * 17 + 1, py + 1, 13, 2, BIANCO); }
  };
  t.rettangolo(12, 36, 172, 40, NOTTE); t.cornice(12, 36, 172, 40, BORDO);
  medio_.scrivi(t, 20, 39, lui, CREMA);
  tacche(20, 59, vita[1], ROSSO);
  medio_.scrivi(t, 16, 435, "Doc", CREMA);
  tacche(52, 438, vita[0], ACQUA);
  medio_.scrivi(t, 222, 435, T("Fiato", "Stamina"), CREMA);
  const int fx = 230 + medio_.misura(T("Fiato", "Stamina"));
  for (int i = 0; i < Lame::FIATO; ++i) for (int j = -6; j <= 6; ++j) { const int w = 6 - std::abs(j); t.rettangolo(fx + i * 18 + 6 - w, 443 + j, w * 2 + 1, 1, i < s.fiato ? AMBRA : TASTO_VIVO); }

  // che cosa sta per fare: a occhio, si vede solo dalle mani
  const int v = duello_->intento();
  const bool aspetta = ritmo_ >= 0 && !azione_ && !s.esito;
  if (aspetta) {
    static constexpr std::array<std::array<const char*, 2>, 7> CHE{{{"È scoperto: attacca, se hai fiato.", "He is exposed: attack if you have stamina."}, {"Sta per spostarsi: il fendente lo raggiunge.", "He will step aside: a slash reaches him."}, {"Alza la guardia: l’affondo la supera.", "His guard is up: a thrust beats it."}, {"Sta per spostarsi: il fendente lo raggiunge.", "He will step aside: a slash reaches him."}, {"Viene dritto: schiva, e resterà scoperto.", "He comes straight in: dodge and he is exposed."}, {"La lama gira in un arco: para, e resterà scoperto.", "The blade swings in an arc: block and he is exposed."}, {"Fa solo finta: attacca o riprendi fiato.", "Just a feint: attack or catch your breath."}}};
    const std::string capo = s.scoperto ? T("Scoperto!", "Exposed!") : ritmo_ == 2 ? T("Guarda le mani", "Watch his hands") : nome_mossa(v);
    const std::string testo = ritmo_ == 2 && !s.scoperto ? T("Si tradisce con un accenno, poi colpisce.", "A twitch gives him away, then he strikes.") : CHE[static_cast<std::size_t>(v)][t_.italiano ? 0 : 1];
    t.rettangolo(592, 126, 206, 22, NOTTE); t.cornice(592, 126, 206, 22, s.scoperto ? VERDE : AMBRA);
    medio_.al_centro(t, 695, 129, capo, s.scoperto ? VERDE : AMBRA);
    medio_.scrivi(t, 372, 435, testo, CREMA);
  } else if (const auto& q = azione_ ? std::optional<Scambio>(azione_->eta >= azione_->q.contatto ? std::optional<Scambio>(azione_->q) : std::nullopt) : ultimo_; q) {
    const std::string detto = q->persi ? T("Colpito. Vita −", "Hit. Health −") + n(q->persi) : q->dati ? T("A segno! Danni: ", "It lands! Damage: ") + n(q->dati) : q->difesa ? std::string(T("Difesa riuscita: ora tocca a te!", "Defended: now it’s your turn!")) : q->fermato ? std::string(T("Ha evitato il colpo.", "He avoided it.")) : std::string(T("Riprendi fiato.", "You catch your breath."));
    medio_.scrivi(t, 372, 435, nome_mossa(q->mia) + T(" contro ", " against ") + nome_mossa(q->sua) + ". " + detto, q->persi ? ROSSO : q->dati || q->difesa ? VERDE : CREMA);
  }
  if (ritmo_ > 0 && !s.esito) { t.rettangolo(0, 455, LARGO, 3, TASTO); t.rettangolo(0, 455, LARGO * resta_ / TEMPO, 3, resta_ < 20 ? ROSSO : AMBRA); }

  // le quattro mosse
  static constexpr std::array<std::array<const char*, 2>, 4> SPIEGA{{{"evita affondo", "beats thrust"}, {"ferma fendente", "beats slash"}, {"costa 2, fa 3", "costs 2, hits 3"}, {"costa 1, fa 1", "costs 1, hits 1"}}};
  constexpr std::array<int, 4> MOSSE{SCHIVA_DX, PARA, AFFONDO, FENDENTE};
  for (int i = 0; i < 4; ++i) {
    const int m = MOSSE[static_cast<std::size_t>(i)], bx = 12 + i * 236;
    const bool si = ritmo_ >= 0 && !azione_ && duello_->posso(m);
    bottone(t, bx, 462, 228, 30, {n(i + 1) + "  " + nome_mossa(m), "", [this, m] { mossa_duello(m); }, static_cast<Colore>(!si ? int{BORDO} : i < 2 ? int{ACQUA} : int{AMBRA})}, -1, false);
    piccolo_.a_destra(t, bx + 220, 470, SPIEGA[static_cast<std::size_t>(i)][t_.italiano ? 0 : 1], si ? SPENTO : BORDO);
  }
  medio_.paragrafo(t, 16, 499, LARGO - 32, lui + ": " + voce_rivale(), ACQUA, 2);

  if (!pausa_ && ritmo_ >= 0 && fine_ < CADUTA) return;
  zone_.clear();
  const auto voci = voci_duello();
  const bool finita = s.esito != 0;
  const int W = 640, X = (LARGO - W) / 2, H = (finita ? 188 : ritmo_ < 0 ? 132 : 84) + static_cast<int>(voci.size()) * 36, Y = Arena::Y0 + (Arena::Y1 - Arena::Y0 - H) / 2;
  t.rettangolo(X, Y, W, H, NOTTE); t.cornice(X, Y, W, H, AMBRA);
  int y = Y + 44;
  if (finita) {
    grande_.scrivi(t, X + 20, Y + 12, s.esito == 1 ? T("Hai vinto", "You won") : s.esito == -1 ? T("Al tappeto", "Down for the count") : T("Parità", "Draw"), s.esito == 1 ? VERDE : s.esito == -1 ? ROSSO : AMBRA);
    const std::string storia = bob ? std::string(s.esito == 1 ? T("Billy Bob lascia cadere la lama. Dal corridoio arriva di corsa Jackie.", "Billy Bob drops the blade. Jackie comes running down the hall.") : s.esito == -1 ? T("Senti una risata. Poi il buio.", "You hear laughter. Then darkness.") : T("Ti sganci e corri verso la strada.", "You break away and run for the road.")) : s.esito == 1 ? (rivale_ == 3 ? T("Ice lascia cadere la lama. Per un attimo si sente solo il proiettore.", "Ice drops the blade. For a moment there is only the sound of the projector.") : T("Il rivale si arrende. Dalle auto parte un coro di clacson.", "Your rival gives up. Car horns echo across the lot."))
                             : s.esito == -1 ? T("I fari diventano due macchie bianche. Qualcuno chiama il Melville.", "The headlights blur into white. Someone calls Melville.") : T("La proiezione finisce. La folla vi separa.", "The show ends. The crowd pulls you apart.");
    medio_.paragrafo(t, X + 20, y, W - 40, storia, CREMA, 3);
    y += 44;
    const Conti& q = duello_->conti();
    const std::array<std::pair<const char*, std::string>, 6> dati{{{T("Colpi a segno", "Hits landed"), n(q.a_segno) + "/" + n(q.a_segno + q.a_vuoto)}, {T("Colpi subiti", "Hits taken"), n(q.subiti)}, {T("Difese riuscite", "Clean defenses"), n(q.difese)}, {T("Contrattacchi", "Counters"), n(q.contrattacchi)}, {T("Scambi", "Exchanges"), n(s.scambi)}, {T("Troppo tardi", "Too late"), n(q.ritardi)}}};
    for (std::size_t i = 0; i < dati.size(); ++i) {
      const int cx = X + 20 + static_cast<int>(i % 2) * 310, cy = y + static_cast<int>(i / 2) * 20;
      medio_.scrivi(t, cx, cy, dati[i].first, SPENTO); medio_.a_destra(t, cx + 290, cy, dati[i].second, CREMA);
    }
    // gli scambi in fila: verde se hai colpito, rosso se ti hanno colpito, azzurro la difesa
    Lame r(duello_->seme(), duello_->ice());
    int cx = X + 20;
    for (const int m : duello_->registro()) {
      const auto e = r.scambia(m);
      t.rettangolo(cx, y + 66, 28, 16, e->dati ? VERDE : e->persi ? ROSSO : e->difesa ? ACQUA : TASTO_VIVO);
      piccolo_.al_centro(t, cx + 14, y + 67, e->dati ? n(e->dati) : e->persi ? "−" + n(e->persi) : "·", e->dati || e->persi || e->difesa ? BUIO : CREMA);
      cx += 33;
    }
    y += 96;
  } else if (ritmo_ < 0) {
    grande_.scrivi(t, X + 20, Y + 12, libera_ ? T("Lame al drive-in", "Drive-in Blades") : bob ? T("Billy Bob sbarra la porta", "Billy Bob bars the door") : T("Ice ti aspettava", "Ice was waiting"), AMBRA);
    medio_.paragrafo(t, X + 20, y, W - 40, (libera_ ? std::string() : bob ? std::string(T("La sala è vuota. Sul pavimento, il tridente di legno intarsiato. ", "The hall is empty. A trident is inlaid in the wooden floor. ")) : this->x("lama.estrae") + " ") + T("Scegli una mossa per scambio. Difenderti nel modo giusto lo lascia scoperto e ti ridà fiato. Vince chi azzera l’altro, o chi ha più vita dopo 18 scambi.", "Pick one move per exchange. The right defense leaves him exposed and restores stamina. Bring him to zero, or lead after 18 exchanges."), CREMA, 5);
    y += 78;
  } else {
    grande_.scrivi(t, X + 20, Y + 12, T("Pausa", "Paused"), AMBRA);
    y = medio_.paragrafo(t, X + 20, y, W - 40, T("Tasti 1–4, oppure: {←} {→} schiva, {↓} para, {↑} affonda, {Spazio} fendente.", "Keys 1–4, or: {←} {→} dodge, {↓} block, {↑} thrust, {Space} slash."), CREMA) + 6;
  }
  scelta_ = std::clamp(scelta_, 0, static_cast<int>(voci.size()) - 1);
  for (int i = 0; i < static_cast<int>(voci.size()); ++i) bottone(t, X + 20, y + i * 36, W - 40, 30, voci[static_cast<std::size_t>(i)], i, true);
}
