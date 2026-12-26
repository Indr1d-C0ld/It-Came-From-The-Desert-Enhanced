// La finestra SDL3: mostra la tela come dicono le impostazioni, passa tasti, mouse e gamepad al gioco, suona gli effetti.
//   segnale57 [--seme N] [--fotogrammi N] [--scatto FILE.bmp] [--importa CARTELLA]     scatto: alla fine salva quello che si vede nella finestra
#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "app/gioco.hpp"
#include "app/ingresso.hpp"

using namespace grafica;

namespace {

// Un tasto col nome che gli dà SDL; le lettere seguono la disposizione della tastiera
std::string nome(SDL_Keycode k) { const char* s = SDL_GetKeyName(k); return s ? s : ""; }

class Altoparlante {
 public:
  Altoparlante() : d_(SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, nullptr)) {
    if (!d_) std::fprintf(stderr, "senza audio: %s\n", SDL_GetError());
  }
  ~Altoparlante() { SDL_DestroyAudioStream(b_); SDL_DestroyAudioStream(m_); SDL_DestroyAudioStream(c_); for (auto* s : v_) SDL_DestroyAudioStream(s); if (d_) SDL_CloseAudioDevice(d_); }
  Altoparlante(const Altoparlante&) = delete;
  Altoparlante& operator=(const Altoparlante&) = delete;
  // Prima che il gioco cambi: i suoi suoni non ci saranno più
  void dimentica() { ciclo(nullptr, 0); if (b_) SDL_ClearAudioStream(b_); }
  void uscita(bool mono, bool zitto) {                           // zitto: la finestra è in secondo piano
    mono_ = mono;
    if (d_) SDL_SetAudioDeviceGain(d_, zitto ? 0.f : 1.f);
  }
  void suona(const Suono& s, float volume) {
    if (!d_ || volume <= 0) return;
    std::erase_if(v_, [](SDL_AudioStream* k) { if (SDL_GetAudioStreamAvailable(k) > 0) return false; SDL_DestroyAudioStream(k); return true; });
    const SDL_AudioSpec f{SDL_AUDIO_U8, 1, s.hz};
    SDL_AudioStream* k = SDL_CreateAudioStream(&f, nullptr);
    if (!k) return;
    SDL_SetAudioStreamGain(k, .35f * volume);
    if (SDL_BindAudioStream(d_, k) && SDL_PutAudioStreamData(k, s.pcm.data(), static_cast<int>(s.pcm.size()))) { SDL_FlushAudioStream(k); v_.push_back(k); }
    else SDL_DestroyAudioStream(k);
  }
  // Un rumore di fondo ripetuto finché serve; nullptr lo spegne
  void ciclo(const Suono* s, float volume) {
    if (!d_) return;
    if (s != fondo_) { SDL_DestroyAudioStream(c_); c_ = nullptr; fondo_ = s; }
    if (!s) return;
    if (!c_) {
      const SDL_AudioSpec f{SDL_AUDIO_U8, 1, s->hz};
      c_ = SDL_CreateAudioStream(&f, nullptr);
      if (!c_ || !SDL_BindAudioStream(d_, c_)) { SDL_DestroyAudioStream(c_); c_ = nullptr; return; }
    }
    SDL_SetAudioStreamGain(c_, .24f * volume);
    while (!s->pcm.empty() && SDL_GetAudioStreamQueued(c_) < s->hz / 4) if (!SDL_PutAudioStreamData(c_, s->pcm.data(), static_cast<int>(s->pcm.size()))) return;
  }
  // Il motore del camion: dente di sega e triangolo passati in un filtro, sempre un decimo di secondo in anticipo
  void motore(int hz, float volume) {
    constexpr int F = 22050;
    if (!d_ || (!hz && forza_ < .001f)) return;
    if (!m_) {
      const SDL_AudioSpec f{SDL_AUDIO_F32, 1, F};
      m_ = SDL_CreateAudioStream(&f, nullptr);
      if (!m_ || !SDL_BindAudioStream(d_, m_)) { SDL_DestroyAudioStream(m_); m_ = nullptr; return; }
    }
    SDL_SetAudioStreamGain(m_, volume);
    if (hz) hz_ += (static_cast<float>(hz) - hz_) * .3f;
    std::array<float, F / 50> b;
    while (SDL_GetAudioStreamQueued(m_) < static_cast<int>(sizeof(float)) * F / 10) {
      for (float& v : b) {
        forza_ += ((hz ? .13f : 0.f) - forza_) * .0012f;
        onda_ = std::fmod(onda_ + hz_ / F, 1.f); onda2_ = std::fmod(onda2_ + hz_ * 2.03f / F, 1.f);
        filtro_ += ((onda_ * 2 - 1 + std::abs(onda2_ * 4 - 2) - 1) - filtro_) * .09f;
        v = filtro_ * forza_;
      }
      if (!SDL_PutAudioStreamData(m_, b.data(), sizeof b)) return;
    }
  }
  // La musica, un quarto di secondo in anticipo: abbastanza da non saltare se un fotogramma tarda
  void banda(Musica& q, float volume) {
    constexpr int BLOCCO = Musica::HZ / 50;
    if (!d_) return;
    if (!b_) {
      const SDL_AudioSpec f{SDL_AUDIO_F32, 2, Musica::HZ};
      b_ = SDL_CreateAudioStream(&f, nullptr);
      if (!b_ || !SDL_BindAudioStream(d_, b_)) { SDL_DestroyAudioStream(b_); b_ = nullptr; return; }
    }
    guadagno_ += (volume - guadagno_) * .15f;
    SDL_SetAudioStreamGain(b_, guadagno_);
    std::array<float, 2 * BLOCCO> v;
    while (SDL_GetAudioStreamQueued(b_) < static_cast<int>(sizeof v) * 12) { q.genera(v.data(), BLOCCO); if (mono_) for (std::size_t i = 0; i < v.size(); i += 2) v[i] = v[i + 1] = (v[i] + v[i + 1]) / 2; if (!SDL_PutAudioStreamData(b_, v.data(), sizeof v)) return; }
  }
 private:
  SDL_AudioStream *m_ = nullptr, *c_ = nullptr, *b_ = nullptr;
  float guadagno_ = 0;
  bool mono_ = false;
  const Suono* fondo_ = nullptr;
  float hz_ = 47, forza_ = 0, onda_ = 0, onda2_ = 0, filtro_ = 0;
  SDL_AudioDeviceID d_;
  std::vector<SDL_AudioStream*> v_;
};

[[noreturn]] void guaio(const char* s) { throw std::runtime_error(std::string(s) + ": " + SDL_GetError()); }

using I = Impostazioni;

// La finestra e come ci si posa sopra la tela
class Schermo {
 public:
  Schermo() {
    SDL_Rect area{0, 0, LARGO, ALTO};
    SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(), &area);
    auto_ = std::max(1, std::min(area.w / LARGO, (area.h - 40) / ALTO));
    f_ = SDL_CreateWindow("Segnale 57", LARGO * auto_, ALTO * auto_, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    if (!f_) guaio("SDL_CreateWindow");
    SDL_SetWindowMinimumSize(f_, LARGO / 2, ALTO / 2);
    r_ = SDL_CreateRenderer(f_, nullptr);
    if (!r_) guaio("SDL_CreateRenderer");
    x_ = SDL_CreateTexture(r_, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, LARGO, ALTO);
    if (!x_) guaio("SDL_CreateTexture");
  }
  ~Schermo() { SDL_DestroyTexture(grande_); SDL_DestroyTexture(x_); SDL_DestroyRenderer(r_); SDL_DestroyWindow(f_); }
  Schermo(const Schermo&) = delete;
  Schermo& operator=(const Schermo&) = delete;

  // Quello che è cambiato dall'ultima volta, e solo quello
  void segui(const Impostazioni& g) {
    if (const int v = g.di(I::intero); v != intero_) { SDL_SetWindowFullscreen(f_, v); intero_ = v; }
    if (const int v = g.di(I::finestra); v != misura_) {
      if (misura_ >= 0 || v) { const int w = std::array{LARGO * auto_, 960, 1440, 1920, 2880}[static_cast<std::size_t>(v)]; SDL_SetWindowSize(f_, w, w * ALTO / LARGO); }
      misura_ = v;
    }
    if (const int v = g.di(I::vsync); v != vsync_) { SDL_SetRenderVSync(r_, v); vsync_ = v; }
  }
  // Da un punto della finestra a uno della tela; fuori dall'immagine si resta sul bordo
  std::pair<int, int> tela(float x, float y) const {
    int w = 1, h = 1, a = 1, b = 1;
    SDL_GetWindowSize(f_, &w, &h); SDL_GetRenderOutputSize(r_, &a, &b);
    const auto q = [](float v, int da, int quanto, int misura) { return std::clamp(static_cast<int>(std::floor((v - static_cast<float>(da)) * static_cast<float>(misura) / static_cast<float>(std::max(1, quanto)))), 0, misura - 1); };
    return {q(x * static_cast<float>(a) / static_cast<float>(std::max(1, w)), dove_[0], dove_[2], LARGO), q(y * static_cast<float>(b) / static_cast<float>(std::max(1, h)), dove_[1], dove_[3], ALTO)};
  }
  void mostra(const Tela& t, const Tavolozza& p, const Impostazioni& g, const char* scatto = nullptr) {
    for (std::size_t j = 0; j < px_.size(); ++j) px_[j] = p[t.riga(0)[j]];
    SDL_UpdateTexture(x_, nullptr, px_.data(), LARGO * 4);
    int w = LARGO, h = ALTO;
    SDL_GetRenderOutputSize(r_, &w, &h);
    dove_ = I::riquadro(g.di(I::quadro), w, h);
    const SDL_FRect a{static_cast<float>(dove_[0]), static_cast<float>(dove_[1]), static_cast<float>(dove_[2]), static_cast<float>(dove_[3])};
    const int punti = g.di(I::punti);
    SDL_Texture* da = x_;
    if (punti == I::puliti && (dove_[2] % LARGO || dove_[3] % ALTO)) {                                 // prima un multiplo intero più grande, poi si rimpicciolisce sfumando: bordi netti e uguali
      const int k = std::clamp(std::max((dove_[2] + LARGO - 1) / LARGO, (dove_[3] + ALTO - 1) / ALTO), 1, 6);
      if (k != volte_) {
        SDL_DestroyTexture(grande_);
        grande_ = SDL_CreateTexture(r_, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_TARGET, LARGO * k, ALTO * k);
        if (grande_) SDL_SetTextureScaleMode(grande_, SDL_SCALEMODE_LINEAR);
        volte_ = k;
      }
      if (grande_ && SDL_SetRenderTarget(r_, grande_)) {
        SDL_SetTextureScaleMode(x_, SDL_SCALEMODE_NEAREST);
        SDL_RenderTexture(r_, x_, nullptr, nullptr);
        SDL_SetRenderTarget(r_, nullptr);
        da = grande_;
      }
    }
    if (da == x_) SDL_SetTextureScaleMode(x_, punti == I::morbidi || (punti == I::puliti && dove_[2] < LARGO) ? SDL_SCALEMODE_LINEAR : SDL_SCALEMODE_NEAREST);
    SDL_SetRenderDrawColor(r_, 0, 0, 0, 255);
    SDL_RenderClear(r_);
    SDL_RenderTexture(r_, da, nullptr, &a);
    if (const int q = g.di(I::righe_tubo); q && dove_[3] >= ALTO * 3 / 2) {
      const float passo = a.h / ALTO;
      std::vector<SDL_FRect> v;
      for (int y = 0; y < ALTO; ++y) { const float y0 = std::floor(a.y + passo * static_cast<float>(y) + passo * .6f), y1 = std::floor(a.y + passo * static_cast<float>(y + 1)); v.push_back({a.x, y0, a.w, std::max(1.f, y1 - y0)}); }
      SDL_SetRenderDrawBlendMode(r_, SDL_BLENDMODE_BLEND);
      SDL_SetRenderDrawColor(r_, 0, 0, 0, static_cast<Uint8>(q * 45));
      SDL_RenderFillRects(r_, v.data(), static_cast<int>(v.size()));
      SDL_SetRenderDrawBlendMode(r_, SDL_BLENDMODE_NONE);
    }
    if (scatto) if (SDL_Surface* s = SDL_RenderReadPixels(r_, nullptr)) { SDL_SaveBMP(s, scatto); SDL_DestroySurface(s); }
    SDL_RenderPresent(r_);
  }
  SDL_Window* finestra() const { return f_; }
 private:
  SDL_Window* f_ = nullptr;
  SDL_Renderer* r_ = nullptr;
  SDL_Texture *x_ = nullptr, *grande_ = nullptr;
  int auto_ = 1, volte_ = 0, intero_ = 0, misura_ = -1, vsync_ = -1;
  std::array<int, 4> dove_{0, 0, LARGO, ALTO};
  std::vector<std::uint32_t> px_ = std::vector<std::uint32_t>(static_cast<std::size_t>(LARGO) * ALTO);
};

// Il gamepad: pulsanti e levetta sinistra come tasti, levetta destra come mouse
class Mano {
 public:
  ~Mano() { for (auto* p : v_) SDL_CloseGamepad(p); }
  Mano() = default;
  Mano(const Mano&) = delete;
  Mano& operator=(const Mano&) = delete;
  void arriva(SDL_JoystickID id) { if (auto* p = SDL_OpenGamepad(id)) v_.push_back(p); }
  void parte(SDL_JoystickID id, Gioco& g) { std::erase_if(v_, [&](SDL_Gamepad* p) { if (SDL_GetGamepadID(p) != id) return false; SDL_CloseGamepad(p); return true; }); for (const auto& s : giu_) g.tasto_fisico(s, true, false); giu_.clear(); }
  // false: è il clic
  bool pulsante(int b, bool giu, Gioco& g) {
    if (b == SDL_GAMEPAD_BUTTON_RIGHT_STICK) return false;
    if (const char* s = SDL_GetGamepadStringForButton(static_cast<SDL_GamepadButton>(b))) tasto(s, giu, g);
    return true;
  }
  // Una volta per quadro: levette e grilletti, che non hanno un «premuto» loro. Ritorna se il grilletto destro clicca (1) o si alza (-1)
  int leggi(Gioco& g, float secondi) {
    float lx = 0, ly = 0, rx = 0, ry = 0, sin = 0, des = 0;
    const auto q = [](SDL_Gamepad* p, SDL_GamepadAxis a) { return static_cast<float>(SDL_GetGamepadAxis(p, a)) / 32767; };
    const auto piu = [](float& v, float n) { if (std::abs(n) > std::abs(v)) v = n; };
    for (auto* p : v_) { piu(lx, q(p, SDL_GAMEPAD_AXIS_LEFTX)); piu(ly, q(p, SDL_GAMEPAD_AXIS_LEFTY)); piu(rx, q(p, SDL_GAMEPAD_AXIS_RIGHTX)); piu(ry, q(p, SDL_GAMEPAD_AXIS_RIGHTY)); piu(sin, q(p, SDL_GAMEPAD_AXIS_LEFT_TRIGGER)); piu(des, q(p, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER)); }
    const float zona = static_cast<float>(g.opzione(I::morta)) / 100;
    const auto lato = [&](const char* s, float v, bool& prima) { const bool ora = v > (prima ? std::max(zona, .35f) : std::max(zona, .5f)); if (ora != prima) { prima = ora; tasto(s, ora, g); } };
    lato("dpleft", -lx, l_[0]); lato("dpright", lx, l_[1]); lato("dpup", -ly, l_[2]); lato("dpdown", ly, l_[3]); lato("lefttrigger", sin, l_[4]);
    if (const float f = std::hypot(rx, ry); f > zona) {
      const float k = (std::min(f, 1.f) - zona) / (1 - zona) / f, v = k * k * f * static_cast<float>(g.opzione(I::prontezza)) * 180 * secondi;
      x = std::clamp(x + rx * v, 0.f, LARGO - 1.f); y = std::clamp(y + ry * v, 0.f, ALTO - 1.f);
      mosso = true;
    }
    const bool ora = des > (premuto_ ? .35f : .5f);
    if (ora == premuto_) return 0;
    premuto_ = ora;
    return ora ? 1 : -1;
  }
  void vibra(const std::string& suono, int forza) const {
    static constexpr std::array<std::tuple<const char*, float, float, int>, 10> V{{{"gunshot", .5f, .9f, 90}, {"hurt1", .7f, .4f, 180}, {"hurt2", .8f, .5f, 220}, {"exp", 1.f, 1.f, 420}, {"carcrash", 1.f, .8f, 500}, {"skid", .2f, .5f, 200}, {"stab1", .4f, .7f, 120}, {"stab2", .4f, .7f, 120}, {"tank", .9f, .5f, 300}, {"elbell", 0.f, .3f, 80}}};
    for (const auto& [n, a, b, ms] : V) if (suono == std::string("suono/") + n) for (auto* p : v_) SDL_RumbleGamepad(p, static_cast<Uint16>(a * static_cast<float>(forza) * 6553), static_cast<Uint16>(b * static_cast<float>(forza) * 6553), static_cast<Uint32>(ms));
  }
  float x = LARGO / 2.f, y = ALTO / 2.f;
  bool mosso = false;
 private:
  void tasto(const std::string& s, bool giu, Gioco& g) { std::erase(giu_, s); if (giu) giu_.push_back(s); g.tasto_fisico(s, true, giu); }
  std::vector<SDL_Gamepad*> v_;
  std::vector<std::string> giu_;
  std::array<bool, 5> l_{};
  bool premuto_ = false;
};

// I dati stanno dove dice chi ha compilato; se il percorso è relativo, accanto al programma
std::string cartella_dati() {
  const std::string d = SEGNALE_DATI;
  if (std::filesystem::path(d).is_absolute()) return d;
  const char* b = SDL_GetBasePath();
  return (b ? b : "") + d;
}

// La prima volta si chiedono i dischi originali. Falso se chi gioca rinuncia
bool accogli(Ingresso& i, Schermo& s, long limite, const char* scatto) {
  static Uint32 ARRIVO = 0;                                      // la finestra di scelta risponde da un altro filo: il percorso torna qui come evento
  if (!ARRIVO) ARRIVO = SDL_RegisterEvents(1);
  const auto risposta = [](void*, const char* const* v, int) {
    for (; v && *v; ++v) { SDL_Event e{}; e.type = ARRIVO; e.user.data1 = SDL_strdup(*v); if (!SDL_PushEvent(&e)) SDL_free(e.user.data1); }
  };
  static constexpr std::array<SDL_DialogFileFilter, 2> TIPI{{{"Amiga (.adf, .zip)", "adf;zip"}, {"DOS (.mid)", "mid"}}};
  const Impostazioni serie;
  Tela t;
  Tavolozza p{};
  s.segui(serie);
  while (limite != 0) {
    if (limite > 0) --limite;
    auto fa = Ingresso::niente;
    for (SDL_Event e; SDL_PollEvent(&e);) {
      if (e.type == SDL_EVENT_QUIT) return false;
      if (e.type == SDL_EVENT_MOUSE_MOTION) { const auto [x, y] = s.tela(e.motion.x, e.motion.y); i.muovi(x, y); }
      if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && e.button.button == SDL_BUTTON_LEFT) { const auto [x, y] = s.tela(e.button.x, e.button.y); fa = i.clic(x, y); }
      if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) fa = i.tasto(nome(e.key.key));
      if (e.type == SDL_EVENT_DROP_FILE && e.drop.data && !i.pronto()) i.guarda(e.drop.data);
      if (e.type == ARRIVO) { if (!i.pronto()) i.guarda(static_cast<const char*>(e.user.data1)); SDL_free(e.user.data1); }
      if (fa == Ingresso::gioca) return true;
      if (fa == Ingresso::esci) return false;
      if (fa == Ingresso::cartella) SDL_ShowOpenFolderDialog(risposta, nullptr, s.finestra(), nullptr, false);
      if (fa == Ingresso::file) SDL_ShowOpenFileDialog(risposta, nullptr, s.finestra(), TIPI.data(), static_cast<int>(TIPI.size()), nullptr, true);
      fa = Ingresso::niente;
    }
    i.avanza();
    i.disegna(t, p);
    s.mostra(t, p, serie, limite == 0 ? scatto : nullptr);
    SDL_Delay(33);
  }
  return i.pronto();
}

void gioca(int n, char** v) {
  long seme = -1, limite = -1;
  const char *scatto = nullptr, *importa = nullptr;
  for (int i = 1; i + 1 < n; i += 2) {
    if (!std::strcmp(v[i], "--importa")) importa = v[i + 1];
    if (!std::strcmp(v[i], "--seme")) seme = std::atol(v[i + 1]);
    if (!std::strcmp(v[i], "--fotogrammi")) limite = std::atol(v[i + 1]);
    if (!std::strcmp(v[i], "--scatto")) scatto = v[i + 1];
  }
  char* cartella = SDL_GetPrefPath("Melchior", "Segnale57");
  const std::string casa = cartella ? cartella : "", file = cartella ? casa + "partita.sav" : "", dati = cartella_dati();
  SDL_free(cartella);
  bool italiano = true;                                          // la lingua del sistema, finché chi gioca non sceglie
  { int q = 0; if (SDL_Locale** l = SDL_GetPreferredLocales(&q)) { if (q) italiano = !std::strcmp(l[0]->language, "it"); SDL_free(l); } }
  if (importa) {                                                 // senza finestra: rifà le risorse e finisce
    if (casa.empty()) guaio("SDL_GetPrefPath");
    Ingresso i(dati, casa, italiano);
    const bool ok = i.guarda(importa);
    std::printf("%s\n", i.messaggio().c_str());
    if (!ok) throw std::runtime_error(i.messaggio());
    return;
  }
  if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) && !SDL_Init(SDL_INIT_VIDEO)) guaio("SDL_Init");
  SDL_InitSubSystem(SDL_INIT_GAMEPAD);                           // se non va, si gioca senza
  Schermo s;
  if (!Ingresso::a_posto(dati, casa)) {
    if (casa.empty()) guaio("SDL_GetPrefPath");
    const char* b = SDL_GetBasePath();
    Ingresso i(dati, casa, italiano);
    if (!i.da_solo({casa + "originali", (b ? std::string(b) : "") + "originali"})) {
      if (!accogli(i, s, limite, scatto)) return;
      italiano = i.italiano();
    }
  }
  const bool nuovo = !file.empty() && !std::filesystem::exists(file + ".impostazioni") && !std::filesystem::exists(file);
  const auto apri = [&] {                                        // se una mod fa inciampare il gioco, al secondo tentativo il catalogo le tiene tutte ferme
    try { return std::make_unique<Gioco>(dati, file, casa); } catch (const std::exception& e) { std::fprintf(stderr, "%s\n", e.what()); return std::make_unique<Gioco>(dati, file, casa); }
  };
  auto g = apri();
  if (nuovo && !italiano) g->opzione(I::lingua, 1);
  if (seme >= 0) g->nuova(static_cast<std::uint32_t>(seme));
  else if (g->opzione(I::avvio)) g->riprendi_automatico();

  Mano m;
  Altoparlante a;
  Tela t;
  Tavolozza p{};
  std::uint64_t prima = SDL_GetTicksNS(), mossa = prima, conto_da = prima;
  double vero = 0, giocato = 0;                                  // millisecondi non ancora consumati
  long quadri = 0, disegnati = 0;
  bool davanti = true, si_vede = true, trascina = false;
  while (!g->finito() && limite != 0) {
    if (limite > 0) --limite;
    s.segui(g->impostazioni());
    const auto punta = [&](int x, int y) { m.x = static_cast<float>(x); m.y = static_cast<float>(y); g->muovi(x, y); mossa = SDL_GetTicksNS(); };
    const auto clicca = [&] { g->segna_tasto(true); g->clic(static_cast<int>(m.x), static_cast<int>(m.y)); mossa = SDL_GetTicksNS(); };
    for (SDL_Event e; SDL_PollEvent(&e);) switch (e.type) {
      case SDL_EVENT_QUIT: g->congeda(); return;
      case SDL_EVENT_MOUSE_MOTION: { const auto [x, y] = s.tela(e.motion.x, e.motion.y); punta(x, y); break; }
      case SDL_EVENT_MOUSE_BUTTON_DOWN: if (e.button.button == SDL_BUTTON_LEFT) { const auto [x, y] = s.tela(e.button.x, e.button.y); punta(x, y); clicca(); } break;
      case SDL_EVENT_MOUSE_BUTTON_UP: if (e.button.button == SDL_BUTTON_LEFT) g->rilascia(); break;
      case SDL_EVENT_KEY_DOWN: if (!e.key.repeat || (g->sfogliando() && (e.key.key == SDLK_UP || e.key.key == SDLK_DOWN || e.key.key == SDLK_LEFT || e.key.key == SDLK_RIGHT))) g->tasto_fisico(nome(e.key.key), false, true); break;
      case SDL_EVENT_KEY_UP: g->tasto_fisico(nome(e.key.key), false, false); break;
      case SDL_EVENT_WINDOW_FOCUS_LOST: davanti = false; g->perdi_fuoco(); break;
      case SDL_EVENT_WINDOW_FOCUS_GAINED: davanti = true; break;
      case SDL_EVENT_GAMEPAD_ADDED: m.arriva(e.gdevice.which); break;
      case SDL_EVENT_GAMEPAD_REMOVED: m.parte(e.gdevice.which, *g); break;
      case SDL_EVENT_GAMEPAD_BUTTON_DOWN: if (!m.pulsante(e.gbutton.button, true, *g)) clicca(); break;
      case SDL_EVENT_GAMEPAD_BUTTON_UP: if (!m.pulsante(e.gbutton.button, false, *g)) g->rilascia(); break;
      case SDL_EVENT_DROP_FILE: if (e.drop.data) g->lasciato_cadere(e.drop.data); break;
      default: break;
    }
    const std::uint64_t ora = SDL_GetTicksNS();
    const double ms = std::min(static_cast<double>(ora - prima) / 1e6, 200.);
    prima = ora;
    if (const int c = m.leggi(*g, static_cast<float>(ms) / 1000); c > 0) { clicca(); trascina = true; } else if (c < 0 && trascina) { g->rilascia(); trascina = false; }
    if (std::exchange(m.mosso, false)) punta(static_cast<int>(m.x), static_cast<int>(m.y));

    if (g->rinasce()) {                                          // sono cambiate le mod
      const auto e = g->lascia();
      a.dimentica();
      g.reset(); g = apri();
      g->eredita(e);
      quadri = 0; vero = giocato = 0; prima = SDL_GetTicksNS();
      continue;
    }
    if (const std::string q = g->prendi_cartella(); !q.empty()) SDL_OpenURL(((q.starts_with("/") ? "file://" : "file:///") + q).c_str());

    vero += ms; giocato += ms * g->impostazioni().percento() / 100;
    for (; vero >= 40; vero -= 40) g->battuta();
    for (; giocato >= 40; giocato -= 40) g->avanza();
    a.uscita(g->opzione(I::mono), !davanti && !g->opzione(I::sfondo));
    for (const auto& q : g->prendi_suoni()) { a.suona(g->archivio().suoni().at(q), g->guadagno(Gioco::effetti)); if (const int k = g->opzione(I::vibra)) m.vibra(q, k); }
    a.motore(g->giri_motore(), g->guadagno(Gioco::motore));
    a.ciclo(g->ambiente() ? &g->archivio().suoni().at(g->ambiente()) : nullptr, g->guadagno(Gioco::ambiente_v));
    a.banda(g->musica(), g->guadagno(Gioco::musica_v));
    g->disegna(t, p, g->opzione(I::fluido) ? static_cast<float>(giocato) / 40 : 1.f);
    g->impostazioni().correggi(p);
    s.mostra(t, p, g->impostazioni(), limite == 0 ? scatto : nullptr);
    if (++quadri == 50) g->catalogo().scampato();                // le mod reggono: la prossima volta ci si fida
    ++disegnati;
    if (ora - conto_da >= 1000000000) { g->quadri(static_cast<int>(static_cast<double>(disegnati) * 1e9 / static_cast<double>(ora - conto_da) + .5)); disegnati = 0; conto_da = ora; }

    if (const bool si = !g->opzione(I::puntatore) || ora - mossa < 3000000000; si != si_vede) { si_vede = si; if (si) SDL_ShowCursor(); else SDL_HideCursor(); }
    const int massimo = std::array{0, 30, 60, 90, 120}[static_cast<std::size_t>(g->opzione(I::limite))];
    if (const std::uint64_t speso = SDL_GetTicksNS() - ora, quanto = massimo ? 1000000000ull / static_cast<unsigned>(massimo) : 0; speso < quanto) SDL_DelayPrecise(quanto - speso);
    else if (!g->opzione(I::vsync)) SDL_Delay(1);
  }
  g->catalogo().scampato();
  g->congeda();
}

}  // namespace

int main(int n, char** v) {
  int esito = 0;
  try { gioca(n, v); } catch (const std::exception& e) {
    std::fprintf(stderr, "%s\n", e.what());
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Segnale 57", e.what(), nullptr);
    esito = 1;
  }
  SDL_Quit();
  return esito;
}
