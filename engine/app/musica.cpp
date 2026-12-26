#include "app/musica.hpp"

#include <algorithm>
#include <cmath>
#include <map>
#include <stdexcept>

namespace {

using Byte = std::vector<std::uint8_t>;
constexpr double GIRO = 6.283185307179586;
int b16(const std::uint8_t* p) { return p[0] << 8 | p[1]; }
int s16(const std::uint8_t* p) { return static_cast<std::int16_t>(b16(p)); }
std::uint32_t b32(const std::uint8_t* p) { return static_cast<std::uint32_t>(b16(p)) << 16 | static_cast<std::uint32_t>(b16(p + 2)); }

// ---- Aegis Sonix ---------------------------------------------------------------------------------------------------
// Il lettore dell'originale, ricavato dal disassemblato di dshell (0x1f264 e seguenti): quattro voci, una per canale di Paula.
// Un'interruzione regola inviluppi e vibrato; ogni quattro o cinque avanza lo spartito di un passo.

constexpr double PAULA = 3579545, CIA = 715909;
constexpr std::array<int, 12> SEMITONI{0x8000, 0x78d1, 0x7209, 0x6ba2, 0x6598, 0x5fe4, 0x5a82, 0x556e, 0x50a3, 0x4c1c, 0x47d6, 0x43ce};
constexpr int PERIODO = 0xd5c8;

struct Campione { int base = 0, giro = 0, da = 0, a = 0; std::vector<std::int8_t> px; };       // lunghezza e inizio del ciclo all'ottava 0
struct Strumento {
  bool sintesi = false;
  Byte p;                                                        // il file del timbro, com'è
  std::shared_ptr<Campione> suono;
  std::vector<std::int8_t> onde;                                 // 64 onde da 128 punti, dalla più aspra alla più scura
  int w(int k) const { return b16(p.data() + k); }
  int s(int k) const { return s16(p.data() + k); }
};

// Le stesse divisioni dell'originale: un campione inciso a una sola ottava dà anche quella sotto e quella sopra
std::shared_ptr<Campione> leggi_campione(const Byte& f) {
  auto c = std::make_shared<Campione>();
  c->base = b16(f.data()); c->giro = b16(f.data() + 2); c->da = f[4]; c->a = f[5];
  const auto presi = [&](std::size_t da, std::size_t n) { std::vector<std::int8_t> v(n); for (std::size_t i = 0; i < n; ++i) v[i] = da + i < f.size() ? static_cast<std::int8_t>(f[da + i]) : std::int8_t{0}; return v; };
  if (c->a == 0xff) {
    const auto pieno = presi(0x3e, static_cast<std::size_t>(c->base) << 5);
    for (std::size_t i = 0; i + 1 < pieno.size(); i += 2) c->px.push_back(pieno[i]);
    c->px.insert(c->px.end(), pieno.begin(), pieno.end());
    for (const auto v : pieno) { c->px.push_back(v); c->px.push_back(v); }
    c->da = 4; c->a = 6;
  } else c->px = presi(0x3e, static_cast<std::size_t>(c->base) * ((2u << c->a) - (1u << c->da)));
  return c;
}

std::vector<std::int8_t> filtra(const Byte& timbro, const Byte& tabella) {
  std::vector<std::int8_t> o;
  int v = 0, x = static_cast<std::int8_t>(timbro[8 + 127]) * 128;
  for (std::size_t r = 0; r < 64; ++r) {
    const int c = b16(tabella.data() + r * 2), molla = c >> 1, resta = (0x8000 - c) * 0xe666 >> 16;
    for (std::size_t i = 0; i < 128; ++i) {
      v += (static_cast<std::int8_t>(timbro[8 + i]) * 128 - x) * molla >> 14;
      x = static_cast<std::int16_t>(x + v);
      o.push_back(static_cast<std::int8_t>(x >> 7));
      v = v * resta >> 15;
    }
  }
  return o;
}

class Sonix : public Musica::Suonatore {
 public:
  Sonix(const grafica::Archivio& a, const std::string& nome) {
    const Byte& f = *a.grezzo("brano/" + nome);
    std::size_t p = 0;
    const auto stringa = [&] { const std::size_t n = f[p] | static_cast<std::size_t>(f[p + 1]) << 8; p += 2 + n; return std::string(f.begin() + static_cast<std::ptrdiff_t>(p - n), f.begin() + static_cast<std::ptrdiff_t>(p)); };
    std::map<std::string, std::shared_ptr<Campione>> suoni;
    for (int k = f[p++]; k--;) {
      const std::size_t casella = f[p++];
      const std::string timbro = stringa(), campione = stringa();
      auto s = std::make_shared<Strumento>();
      s->p = *a.grezzo("strumento/" + timbro);
      s->sintesi = campione == "ft";
      if (s->sintesi) s->onde = filtra(s->p, *a.grezzo("sonix/filtro"));
      else { auto& c = suoni[campione]; if (!c) c = leggi_campione(*a.grezzo("strumento/" + campione)); s->suono = c; }
      caselle_.at(casella) = std::move(s);
    }
    d_.assign(f.begin() + static_cast<std::ptrdiff_t>(p), f.end());
    maestro_ = b16(&d_[0]);
    trasporto_ = (b16(&d_[4]) >> 4) - 8;
    intona_ = b16(&d_[6]);
    const double k = std::floor(65536 * std::pow(2., -((b16(&d_[2]) >> 1) + 1) / 32.));
    const int t = static_cast<int>(k);
    ogni_ = t >> 12; passo_ = (t << 15) / (ogni_ << 12);
    durata_ = (passo_ * 0x2e9c >> 15) / CIA * Musica::HZ;
    da_capo();
  }
  int giri() const override { return giri_; }

  void aggiungi(float* o, int n, float da, float a, std::array<float, 16>& livelli) override {
    for (int i = 0; i < n; ++i) {
      if (manca_ <= 0) { manca_ += durata_; interruzione(); }
      manca_ -= 1;
      const float g = da + (a - da) * static_cast<float>(i) / static_cast<float>(n);
      for (std::size_t c = 0; c < 4; ++c) {
        Voce& v = voci_[c];
        if (!v.viva) continue;
        const float x = campiona(v);
        v.volume += (v.voluto - v.volume) * .02f;                // l'originale scatta: qui il gradino dura mezzo millisecondo
        const float y = x * v.volume * g * .8f;
        const bool sinistra = c == 0 || c == 3;                  // Paula ha due canali per lato; qui i lati si parlano
        o[2 * i] += y * (sinistra ? .62f : .34f); o[2 * i + 1] += y * (sinistra ? .34f : .62f);
        livelli[c] = std::max(livelli[c], std::abs(y));
      }
    }
  }

 private:
  struct Canale { std::size_t p = 0; bool acceso = false; int tiene = 0, pausa = 1, casella = -1; };
  struct Voce {
    std::shared_ptr<Strumento> chi;
    bool viva = false, tenuta = false, nuova = false;
    int nota = 0, forza = 0, fase = 0, attesa = 0, onda = 0, lfo = 0, giostra = 0, verso = 1;
    std::int64_t env = 0;
    double periodo = 0, scivola = 0, resta = 0;
    const std::int8_t* da = nullptr;
    double pos = 0, passo = 0, lungo = 0, ciclo = 0;
    int tavola = 0; double taglio = .5, sfasa = 0;
    float volume = 0, voluto = 0;
  };

  void da_capo() {
    for (std::size_t c = 0; c < 4; ++c) {
      Canale& q = canali_[c];
      const std::uint32_t dove = b32(&d_[0x30 + c * 4]);
      q = {dove, dove != 0, 0, 1, -1};
      muti_[c] = !b32(&d_[0x20 + c * 4]);
      if (voci_[c].viva) voci_[c].tenuta = false;
    }
  }

  void interruzione() {
    if (--attesa_ <= 0) { attesa_ = ogni_; if (!spartito()) { ++giri_; da_capo(); spartito(); } }
    for (Voce& v : voci_) if (v.viva) v.chi->sintesi ? regola_sintesi(v) : regola_campione(v);
  }

  bool spartito() {                                              // falso quando tutti i canali sono arrivati in fondo
    int fermi = 0;
    for (std::size_t c = 0; c < 4; ++c) {
      Canale& q = canali_[c];
      if (q.tiene) { if (!--q.tiene) voci_[c].tenuta = false; continue; }
      if (q.pausa && --q.pausa) continue;
      for (;;) {
        if (!q.acceso || q.p + 1 >= d_.size()) { ++fermi; break; }
        const int v = b16(&d_[q.p]);
        if (v == 0xffff) { ++fermi; break; }
        q.p += 2;
        const int alto = v >> 8, basso = v & 255;
        if (!v || alto > 0x81) continue;
        if (alto == 0x81) { q.casella = basso; continue; }
        q.pausa = basso;
        if (alto == 0x80) break;
        if (!muti_[c] && q.casella >= 0) {
          attacca(voci_[c], q.casella, alto + trasporto_, b16(&d_[0x12 + c * 4]) >> (b32(&d_[0x20 + c * 4]) == 1 ? 0 : 1));
          q.tiene = basso * 3 / 4; q.pausa = basso - q.tiene;
        }
        break;
      }
    }
    return fermi < 4;
  }

  void attacca(Voce& v, int casella, int nota, int forza) {
    const auto s = static_cast<std::size_t>(casella) < caselle_.size() ? caselle_[static_cast<std::size_t>(casella)] : nullptr;
    if (!s || nota < 0) { v.tenuta = false; return; }
    if (!s->sintesi) { const int o = 10 - nota / 12; if (o < s->suono->da || o > s->suono->a) { v.tenuta = false; return; } }
    else if (nota < 36 || nota >= 108) { v.tenuta = false; return; }
    if (!v.viva || v.chi != s) { v.env = 0; v.fase = 0; v.volume = 0; v.periodo = 0; }
    if (!v.tenuta) v.fase = 0;
    v.chi = s; v.nota = nota; v.forza = forza & 255; v.tenuta = v.viva = true; v.pos = 0;
    if (s->sintesi) {
      const double nuovo = static_cast<double>(PERIODO) * SEMITONI[static_cast<std::size_t>(nota % 12)] / std::pow(2., nota / 12 - 3 + 17);
      if (v.periodo > 0 && s->w(0x196)) { v.resta = ((s->w(0x196) << 15) / passo_ >> 3) + 1; v.scivola = (nuovo - v.periodo) / v.resta; }
      else { v.periodo = nuovo; v.resta = 0; }
      if (!s->w(0x1a6)) v.giostra = 0;
      v.verso = 1; v.attesa = 0;
      if (s->w(0x1a2)) { v.onda = 0; v.attesa = (s->w(0x1a4) << 15) / passo_ >> 2; }
      v.da = s->onde.data();
    } else {
      const Campione& c = *s->suono;
      const int o = 10 - nota / 12;
      v.periodo = PERIODO * SEMITONI[static_cast<std::size_t>(nota % 12)] >> 15;
      v.da = c.px.data() + static_cast<std::ptrdiff_t>(c.base) * ((1 << o) - (1 << c.da));
      v.lungo = static_cast<double>(c.base << o); v.ciclo = static_cast<double>((c.base - c.giro) << o);
      v.onda = 0; v.attesa = (s->w(0x1e) << 15) / passo_ >> 1;
    }
  }

  // Un gradino dell'inviluppo verso il suo traguardo: velocità in virgola mobile, tre bit di esponente e cinque di mantissa
  void inviluppo(Voce& v, int traguardi, int velocita) {
    const int k = v.tenuta ? v.fase : 6, r = v.chi->w(velocita + k);
    const std::int64_t meta = static_cast<std::int64_t>(v.chi->w(traguardi + k)) << 16;
    const std::int64_t d = (static_cast<std::int64_t>((r & 31) + 33) * passo_ << 3) >> ((r >> 5) ^ 7);
    if (std::abs(meta - v.env) <= d) { v.env = meta; if (v.tenuta && v.fase < 4) v.fase += 2; }
    else v.env += v.env < meta ? d : -d;
  }

  void regola_campione(Voce& v) {
    const Strumento& s = *v.chi;
    if (v.attesa) --v.attesa; else v.onda = (v.onda + static_cast<int>((static_cast<std::int64_t>(s.w(0x1c)) * passo_ << 7) >> 16) + 0x40) & 0xffff;
    int t = (v.onda >> 7) + 0x80;
    if (t & 0x100) t ^= 0xff;
    const int vibrato = -static_cast<std::int8_t>(t ^ 0x80);
    inviluppo(v, 0xa, 0x12);
    v.passo = PAULA / std::max(100., v.periodo * ((vibrato * s.s(0x1a) >> 7) - (intona_ - 0x80) + 0x1000) / 4096 / 128) / Musica::HZ;
    const int f = ((((maestro_ + 1) * v.forza >> 8) + 1) * s.w(8) >> 8) * static_cast<int>(v.env >> 16) >> 10;
    v.voluto = static_cast<float>(std::min(f, 64)) / 64;
  }

  void regola_sintesi(Voce& v) {
    const Strumento& s = *v.chi;
    if (v.attesa > 0) --v.attesa;
    else if (!v.attesa) {
      const int x = v.onda + static_cast<int>(static_cast<std::int64_t>(s.w(0x1a0)) * passo_ >> 10);
      if (x > 0xffff && s.s(0x1a2) > 0) v.attesa = -1; else v.onda = x & 0xffff;
    }
    const int lfo = static_cast<std::int8_t>(s.p[static_cast<std::size_t>(0x88 + (v.onda >> 8))]);
    inviluppo(v, 0x1aa, 0x1b2);
    const int env = static_cast<int>(v.env >> 16);
    if (v.resta > 0) { --v.resta; v.periodo += v.scivola; }
    const double p = v.periodo * ((lfo * s.s(0x198) >> 7) - (intona_ - 0x80) + 0x1000) / 4096;
    v.passo = PAULA / std::max(1., p * 4) * 128 / Musica::HZ;
    int f = s.w(0x190) + (-lfo * s.s(0x194) >> 8);
    if (s.w(0x192)) f = f * env >> 8; else if (!v.tenuta) f = 0;
    f = (((((f & 255) + 1) * maestro_ >> 8) + 1) * v.forza >> 8) + 1;
    v.voluto = static_cast<float>(f >> 2) / 64;
    v.tavola = (((s.w(0x19a) ^ 255) - (env * s.w(0x19c) >> 8) + (lfo * s.s(0x19e) >> 8)) & 255) >> 2;
    v.sfasa = 0; v.taglio = .5;
    if (s.w(0x1a6) && !s.w(0x1a8)) { v.giostra = (v.giostra + static_cast<int>(static_cast<std::int64_t>(s.w(0x1a6)) * passo_ >> 13)) & 0xffff; v.sfasa = v.giostra >> 9; }
    else if (s.w(0x1a6)) {                                       // le due metà dell'onda si allargano e si stringono
      v.giostra += static_cast<int>(static_cast<std::int64_t>(s.w(0x1a6)) * passo_ >> 11) * v.verso;
      if (std::abs(v.giostra) > 32767) { v.giostra = v.giostra > 0 ? 65535 - v.giostra : -65535 - v.giostra; v.verso = -v.verso; }
      v.taglio = std::clamp(.5 + static_cast<double>(v.giostra) * s.s(0x1a8) / 131072 / 128, .02, .98);
    }
  }

  float campiona(Voce& v) const {
    if (v.chi->sintesi) {
      const std::int8_t* w = v.da + v.tavola * 128;
      const auto punto = [&](double q) { const int i = static_cast<int>(q); const double r = q - i; return static_cast<float>(w[i & 127] * (1 - r) + w[(i + 1) & 127] * r); };
      const double q = v.pos / 128;
      float x = v.sfasa > 0 ? (punto(v.pos) + punto(v.pos + v.sfasa)) / 2 : punto(q < v.taglio ? q / v.taglio * 64 : 64 + (q - v.taglio) / (1 - v.taglio) * 64);
      v.pos += v.passo;
      while (v.pos >= 128) v.pos -= 128;
      return x / 128;
    }
    if (v.pos >= v.lungo) { if (v.ciclo < 2) return 0; v.pos = v.lungo - v.ciclo + std::fmod(v.pos - v.lungo, v.ciclo); }
    const auto i = static_cast<std::ptrdiff_t>(v.pos);
    const double r = v.pos - static_cast<double>(i);
    const std::ptrdiff_t j = static_cast<double>(i + 1) < v.lungo ? i + 1 : v.ciclo >= 2 ? static_cast<std::ptrdiff_t>(v.lungo - v.ciclo) : i;
    const float x = static_cast<float>(v.da[i] * (1 - r) + v.da[j] * r);
    v.pos += v.passo;
    return x / 128;
  }

  Byte d_;
  std::array<std::shared_ptr<Strumento>, 64> caselle_;
  std::array<Canale, 4> canali_;
  std::array<Voce, 4> voci_;
  std::array<bool, 4> muti_{};
  int maestro_ = 255, trasporto_ = 0, intona_ = 128, ogni_ = 4, passo_ = 32768, attesa_ = 0, giri_ = 0;
  double durata_ = 800, manca_ = 0;
};

// ---- I MIDI per la Roland MT-32 ------------------------------------------------------------------------------------
// I numeri degli strumenti sono quelli della MT-32: qui ognuno trova la sua famiglia, sintetizzata per somma di armoniche.

struct Famiglia {
  float attacco, calo, tenuta, rilascio;                         // secondi, e livello di tenuta
  float vibrato, soffio, coro, forza;                            // semitoni, rumore, scordatura in centesimi, volume
  std::array<float, 10> armoniche;
  float scivola = 0;                                             // semitoni in più all'attacco, per i tamburi
};
enum Suono { piano, organo, basso_s, fantasia, coro_s, campana, archi, pizzicato, violoncello, arpa, chitarra, elettrica, basso, flauto, sassofono, clarinetto, ottoni, tromba, vibrafono, koto, fischio, bottiglia, timpano, tamburo, rullante, piatto, legni };
constexpr std::array<Famiglia, 27> FAMIGLIE{{
    {.004f, 1.6f, 0, .25f, 0, 0, 4, .8f, {1, .6f, .35f, .25f, .14f, .1f, .05f}},
    {.012f, .1f, .9f, .08f, .06f, 0, 6, .5f, {1, .7f, .5f, .3f, .1f, .25f, 0, .15f}},
    {.005f, .5f, .35f, .12f, 0, 0, 5, .8f, {1, .8f, .6f, .45f, .3f, .2f, .12f, .08f}},
    {.03f, 1.8f, .3f, .6f, .1f, 0, 14, .55f, {1, .2f, .5f, .1f, .3f, 0, .2f, 0, .1f}},
    {.14f, .3f, .85f, .5f, .16f, .03f, 12, .6f, {1, .55f, .3f, .3f, .22f, .1f, .04f}},
    {.002f, 2.6f, 0, .9f, 0, 0, 3, .55f, {1, 0, .1f, .5f, 0, .05f, 0, .3f, 0, .12f}},
    {.09f, .3f, .85f, .28f, .14f, 0, 13, .55f, {1, .62f, .45f, .34f, .26f, .2f, .14f, .1f, .07f, .05f}},
    {.003f, .28f, 0, .1f, 0, 0, 8, .9f, {1, .5f, .35f, .2f, .12f, .06f}},
    {.05f, .3f, .85f, .2f, .16f, 0, 7, .65f, {1, .85f, .6f, .42f, .4f, .24f, .15f, .1f, .06f}},
    {.002f, 1.3f, 0, .4f, 0, 0, 4, .85f, {1, .42f, .2f, .14f, .06f, .03f}},
    {.002f, .9f, 0, .18f, 0, .01f, 5, .85f, {1, .7f, .5f, .22f, .25f, .12f, .1f, .05f}},
    {.003f, 1.4f, .1f, .2f, .05f, 0, 9, .6f, {1, .8f, .7f, .5f, .4f, .3f, .22f, .15f, .1f, .06f}},
    {.004f, .8f, .2f, .1f, 0, 0, 3, 1.05f, {1, .5f, .3f, .12f, .06f}},
    {.05f, .1f, .9f, .1f, .2f, .05f, 0, .7f, {1, .28f, .1f, .03f}},
    {.03f, .15f, .85f, .1f, .18f, .03f, 4, .55f, {1, .8f, .75f, .5f, .45f, .3f, .2f, .12f, .08f}},
    {.03f, .1f, .9f, .1f, .08f, .015f, 0, .65f, {1, .05f, .6f, .06f, .4f, .06f, .2f, .04f, .1f}},
    {.05f, .2f, .8f, .14f, .08f, 0, 8, .55f, {1, .85f, .7f, .6f, .45f, .34f, .24f, .16f, .1f, .06f}},
    {.02f, .15f, .85f, .09f, .12f, 0, 3, .5f, {.8f, 1, .85f, .65f, .5f, .35f, .25f, .16f, .1f, .06f}},
    {.002f, 2, 0, .5f, .22f, 0, 2, .75f, {1, 0, 0, .32f, 0, 0, 0, 0, 0, .08f}},
    {.002f, .8f, 0, .2f, 0, .02f, 5, .8f, {1, .85f, .3f, .4f, .2f, .22f, .08f, .1f}},
    {.05f, .1f, .95f, .12f, .28f, .06f, 0, .55f, {1, .06f, .02f}},
    {.04f, .4f, .6f, .16f, .1f, .16f, 0, .7f, {1, .16f, .2f, .03f}},
    {.002f, .9f, 0, .5f, 0, .02f, 9, 1.5f, {1, .6f, .35f, .2f, .08f}, 1.2f},
    {.001f, .45f, 0, .2f, 0, .06f, 7, 1.4f, {1, .4f, .16f}, 5},
    {.001f, .17f, 0, .08f, 0, 1.1f, 0, .8f, {.6f, .3f}, 3},
    {.001f, 1.3f, 0, .6f, 0, 1, 0, .4f, {0}},
    {.001f, .1f, 0, .05f, 0, .15f, 0, .9f, {1, 0, .45f, 0, .2f}, 1},
}};
Suono famiglia(int p) {
  constexpr std::array<std::pair<int, Suono>, 34> FINO{{{7, piano}, {15, organo}, {18, piano}, {21, arpa}, {23, campana}, {27, ottoni}, {31, basso_s}, {33, fantasia}, {34, coro_s}, {35, campana}, {37, fantasia}, {38, campana}, {39, coro_s}, {41, campana}, {47, fantasia}, {50, archi}, {51, pizzicato}, {53, archi}, {56, violoncello}, {58, arpa}, {60, chitarra}, {62, elettrica}, {63, koto}, {71, basso}, {77, flauto}, {81, sassofono}, {87, clarinetto}, {89, tromba}, {96, ottoni}, {99, vibrafono}, {104, campana}, {107, koto}, {109, fischio}, {111, bottiglia}}};
  for (const auto& [n, s] : FINO) if (p <= n) return s;
  return p == 112 ? timpano : p == 113 ? tamburo : p == 114 ? rullante : p == 119 ? piatto : p <= 118 ? tamburo : legni;
}

class Midi : public Musica::Suonatore {
 public:
  explicit Midi(const Byte& f) {
    const int parti = b16(&f[12]);
    std::size_t p = 14;
    const auto intero = [&] { int v = 0; for (;;) { const int c = f.at(p++); v = v << 7 | (c & 127); if (c < 128) return v; } };
    const auto traccia = [&](std::size_t fine) {
      long t = 0; int stato = 0;
      while (p < fine) {
        t += intero();
        if (f.at(p) >= 128) stato = f[p++];
        if (stato == 255) { ++p; const auto n = static_cast<std::size_t>(intero()); p += n; continue; }
        if (stato >= 0xf0) { const auto n = static_cast<std::size_t>(intero()); p += n; continue; }
        const int a = f.at(p++), b = stato >> 4 == 12 || stato >> 4 == 13 ? 0 : f.at(p++);
        fatti_.push_back({static_cast<double>(t) / parti / 2 * Musica::HZ, stato, a, b});         // centoventi al minuto: nessun brano cambia passo
      }
      lungo_ = std::max(lungo_, static_cast<double>(t) / parti / 2 * Musica::HZ);
    };
    while (p + 8 <= f.size()) { const std::size_t n = b32(&f[p + 4]); p += 8; const std::size_t fine = std::min(p + n, f.size()); traccia(fine); p = fine; }
    std::stable_sort(fatti_.begin(), fatti_.end(), [](const Evento& a, const Evento& b) { return a.quando < b.quando; });
    // Molti brani hanno battute leggerissime, perché la MT-32 le rendeva quasi come le altre: si porta ogni brano allo stesso livello
    std::map<int, std::pair<double, double>> giu;
    double energia = 0;
    for (const Evento& e : fatti_) {
      const int chi = (e.stato & 15) << 8 | e.a;
      if (e.stato >> 4 != 9 && e.stato >> 4 != 8) continue;
      if (const auto i = giu.find(chi); i != giu.end()) { energia += i->second.second * std::min(e.quando - i->second.first, 1.5 * Musica::HZ); giu.erase(i); }
      if (e.stato >> 4 == 9 && e.b) giu[chi] = {e.quando, static_cast<double>(tocco(e.b)) * static_cast<double>(tocco(e.b))};
    }
    if (energia > 0) livello_ = static_cast<float>(std::clamp(1.1 / std::sqrt(energia / lungo_), .5, 3.));
    lungo_ += Musica::HZ * .5;
    for (std::size_t k = 0; k < FAMIGLIE.size(); ++k) {
      float forte = 0;
      for (std::size_t i = 0; i < 1024; ++i) {
        double x = 0;
        for (std::size_t h = 0; h < 10; ++h) x += FAMIGLIE[k].armoniche[h] * std::sin(GIRO * static_cast<double>((h + 1) * i) / 1024 + static_cast<double>(h) * .7);
        onde_[k][i] = static_cast<float>(x); forte = std::max(forte, std::abs(onde_[k][i]));
      }
      if (forte > 0) for (float& x : onde_[k]) x /= forte;
    }
  }
  int giri() const override { return giri_; }

  void aggiungi(float* o, int n, float da, float a, std::array<float, 16>& livelli) override {
    for (int i = 0; i < n; ++i) {
      while (prossimo_ < fatti_.size() && fatti_[prossimo_].quando <= tempo_) fai(fatti_[prossimo_++]);
      if ((tempo_ += 1) >= lungo_) { tempo_ = 0; prossimo_ = 0; ++giri_; for (Nota& q : note_) q.giu = false; }
      const float g = da + (a - da) * static_cast<float>(i) / static_cast<float>(n);
      for (Nota& q : note_) if (q.viva) {
        const Canale& c = canali_[q.canale];
        const float x = campiona(q, c) * g * livello_ * 1.1f, lato = static_cast<float>(c.lato);
        o[2 * i] += x * (1 - lato); o[2 * i + 1] += x * lato;
        livelli[q.canale] = std::max(livelli[q.canale], std::abs(x));
      }
    }
  }

 private:
  struct Evento { double quando; int stato, a, b; };
  struct Canale { int strumento = 0; float volume = .8f, espressione = 1; double piega = 0, lato = .5; };
  struct Nota { bool viva = false, giu = false; std::size_t canale = 0, suono = 0; int tasto = 0; float forza = 0, env = 0; bool sale = true; double f1 = 0, f2 = 0, eta = 0; float rumore = 0; };

  void fai(const Evento& e) {
    const auto c = static_cast<std::size_t>(e.stato & 15);
    switch (e.stato >> 4) {
      case 8: molla(c, e.a); break;
      case 9: if (e.b) attacca(c, e.a, e.b); else molla(c, e.a); break;
      case 11: if (e.a == 7) canali_[c].volume = static_cast<float>(e.b) / 127; else if (e.a == 10) canali_[c].lato = std::clamp(.5 + (64 - e.b) / 127. * .8, .1, .9); else if (e.a == 11) canali_[c].espressione = static_cast<float>(e.b) / 127; else if (e.a == 123) for (Nota& q : note_) if (q.canale == c) q.giu = false; break;
      case 12: canali_[c].strumento = e.a; break;
      case 14: canali_[c].piega = ((e.b << 7 | e.a) - 8192) / 8192. * 12; break;                   // la MT-32 piega di un'ottava
      default: break;
    }
  }
  static float tocco(int forza) { return .3f + .7f * static_cast<float>(forza) / 127; }
  void molla(std::size_t c, int tasto) { for (Nota& q : note_) if (q.viva && q.giu && q.canale == c && q.tasto == tasto) q.giu = false; }
  void attacca(std::size_t c, int tasto, int forza) {
    molla(c, tasto);
    Nota* scelta = &note_[0];
    for (Nota& q : note_) { if (!q.viva) { scelta = &q; break; } if (q.giu < scelta->giu || (q.giu == scelta->giu && q.eta > scelta->eta)) scelta = &q; }
    *scelta = {true, true, c, static_cast<std::size_t>(famiglia(canali_[c].strumento)), tasto, tocco(forza), 0, true, 0, 0, 0, 0};
  }
  float campiona(Nota& q, const Canale& c) {
    const Famiglia& k = FAMIGLIE[q.suono];
    constexpr float H = Musica::HZ;
    if (!q.giu) { q.env -= std::max(q.env, .05f) / (k.rilascio * H) * 2.2f; if (q.env < .0005f) { q.viva = false; return 0; } }
    else if (q.sale) { q.env += 1 / (k.attacco * H); if (q.env >= 1) { q.env = 1; q.sale = false; } }
    else { q.env += (k.tenuta - q.env) * 3 / (k.calo * H); if (k.tenuta <= 0 && q.env < .001f) { q.viva = false; return 0; } }
    if (static_cast<long>(q.eta) % 32 == 0) {
      const double s = q.eta / H, v = k.vibrato * std::sin(GIRO * 5.4 * s) * std::min(1., s * 2.5) + k.scivola * std::exp(-s * 30);
      const double base = 440 * std::pow(2., (q.tasto - 69 + c.piega + v) / 12) / H * 1024;
      passi_[static_cast<std::size_t>(&q - note_.data())] = {base * std::pow(2., k.coro / 2400), base * std::pow(2., -k.coro / 2400)};
    }
    const auto& [p1, p2] = passi_[static_cast<std::size_t>(&q - note_.data())];
    q.eta += 1;
    q.f1 += p1; if (q.f1 >= 1024) q.f1 = std::fmod(q.f1, 1024);
    q.f2 += p2; if (q.f2 >= 1024) q.f2 = std::fmod(q.f2, 1024);
    const auto& w = onde_[q.suono];
    float x = (w[static_cast<std::size_t>(q.f1)] + w[static_cast<std::size_t>(q.f2)]) / 2;
    if (k.soffio > 0) {
      caso_ = caso_ * 1664525u + 1013904223u;
      const float r = static_cast<float>(static_cast<std::int32_t>(caso_)) / 2147483648.f;
      q.rumore += (r - q.rumore) * (q.suono == piatto ? .9f : q.suono == rullante ? .5f : .25f);
      x += (q.suono == piatto ? r - q.rumore : q.rumore) * k.soffio;
    }
    return x * q.env * q.forza * k.forza * c.volume * c.espressione;
  }

  std::vector<Evento> fatti_;
  double lungo_ = 0, tempo_ = 0;
  float livello_ = 1;
  std::size_t prossimo_ = 0;
  int giri_ = 0;
  std::array<Canale, 16> canali_;
  std::array<Nota, 40> note_{};
  std::array<std::pair<double, double>, 40> passi_{};
  std::array<std::array<float, 1024>, 27> onde_{};
  std::uint32_t caso_ = 57;
};

}  // namespace

const std::array<Musica::Brano, Musica::BRANI>& Musica::brani() {
  static constexpr std::array<Brano, BRANI> B{{
      {"maintitle", "Titoli di testa", "Main titles", "Menu", "Menu"},
      {"map", "Lizard Breath dall’alto", "Lizard Breath from above", "Carta della valle, taccuino", "Valley map, notebook"},
      {"generic0", "Qualcosa sotto la sabbia", "Something under the sand", "Interferenze KBUG, colonia", "KBUG interference, colony"},
      {"generic1", "Pomeriggio in paese", "Afternoon in town", "Scene del pomeriggio, visite", "Afternoon scenes, house calls"},
      {"generic2", "Allarme", "Alarm", "Incendi, distretto in pericolo", "Fires, district at risk"},
      {"generic3", "Passi nella galleria", "Footsteps in the tunnel", "Nel formicaio", "Inside the nest"},
      {"generic4", "L’ora della prova", "Hour of proof", "Prove decisive, ultima scelta", "Decisive tests, final decision"},
      {"farmers", "La fattoria", "The farm", "Fattorie e campi", "Farms and fields"},
      {"elmer", "Il deposito di Elmer", "Elmer’s yard", "Da Elmer", "At Elmer’s"},
      {"ida", "La sfera di Ida", "Ida’s crystal ball", "Da Ida, inchieste, sala di Nettuno", "At Ida’s, cases, Neptune hall"},
      {"ice", "Polvere e cromo", "Dust and chrome", "Sfide in auto con Ice", "Car duels with Ice"},
      {"fight", "Lame", "Blades", "Duelli al coltello", "Knife fights"},
      {"hospital", "Corsia di notte", "The ward at night", "Ospedale Melville", "Melville Hospital"},
      {"overhead2", "La strada del ritorno", "The road back", "Soccorsi, volo con Louie", "Rescues, flight with Louie"},
      {"military", "La Guardia", "The Guard", "Carri e convogli", "Tanks and convoys"},
      {"windmusic", "Vento nel deserto", "Desert wind", "Uscite notturne", "Nights out"},
      {"end", "Fine della pellicola", "End of the reel", "Finali", "Endings"},
  }};
  return B;
}

int Musica::numero(const std::string& nome) {
  for (int i = 0; i < BRANI; ++i) if (nome == brani()[static_cast<std::size_t>(i)].nome) return i;
  return -1;
}

namespace {
// Un brano registrato: hz (4 byte), canali (1), campioni a 16 bit
class Registrato : public Musica::Suonatore {
 public:
  explicit Registrato(const std::vector<std::uint8_t>& b) : b_(&b), hz_(b[0] | b[1] << 8 | b[2] << 16 | b[3] << 24), canali_(b[4]), quanti_((b.size() - 5) / 2 / canali_) {}
  void aggiungi(float* o, int n, float da, float a, std::array<float, 16>& livelli) override {
    std::array<float, 2> picco{};
    for (int i = 0; i < n; ++i) {
      const auto p = static_cast<std::size_t>(dove_);
      const auto f = static_cast<float>(dove_ - static_cast<double>(p)), k = da + (a - da) * static_cast<float>(i) / static_cast<float>(n);
      for (std::size_t c = 0; c < 2; ++c) {
        const float v = (campione(p, c) * (1 - f) + campione((p + 1) % quanti_, c) * f) * k;
        o[static_cast<std::size_t>(i) * 2 + c] += v; picco[c] = std::max(picco[c], std::abs(v));
      }
      dove_ += static_cast<double>(hz_) / Musica::HZ;
      while (dove_ >= static_cast<double>(quanti_)) { dove_ -= static_cast<double>(quanti_); ++giri_; }
    }
    for (std::size_t c = 0; c < 4; ++c) livelli[c] = std::max(livelli[c], picco[c & 1]);
  }
  int giri() const override { return giri_; }
 private:
  float campione(std::size_t i, std::size_t c) const { const std::size_t p = 5 + (i * canali_ + (canali_ == 2 ? c : 0)) * 2; return static_cast<float>(static_cast<std::int16_t>((*b_)[p] | (*b_)[p + 1] << 8)) / 32768.f; }
  const std::vector<std::uint8_t>* b_;
  int hz_;
  std::size_t canali_, quanti_;
  double dove_ = 0;
  int giri_ = 0;
};
}  // namespace

Musica::Musica(const grafica::Archivio& a) : a_(&a), eco_(2 * 6000, 0.f) {
  for (const Brano& b : brani()) if (!a.grezzo(std::string("brano/") + b.nome)) throw std::runtime_error(std::string("manca il brano ") + b.nome + ", rilanciare engine/strumenti/estrai.mjs");
}
Musica::~Musica() = default;

bool Musica::ha(int brano, Versione v) const { return brano >= 0 && brano < BRANI && (v == amiga || a_->grezzo(std::string("midi/") + brani()[static_cast<std::size_t>(brano)].nome)); }

std::unique_ptr<Musica::Suonatore> Musica::prepara(int brano, Versione v) const {
  const std::string nome = brani()[static_cast<std::size_t>(brano)].nome;
  if (const auto* w = a_->grezzo("wav/" + nome)) return std::make_unique<Registrato>(*w);               // quello di una mod, per tutte e due le versioni
  if (v == dos && ha(brano, dos)) return std::make_unique<Midi>(*a_->grezzo("midi/" + nome));
  return std::make_unique<Sonix>(*a_, nome);
}

void Musica::suona(int brano, Versione v, int giri) {
  if (brano >= BRANI) brano = -1;
  if (brano >= 0 && !ha(brano, v)) v = amiga;
  giri_ = giri;
  if (brano == brano_ && (brano < 0 || v == versione_) && !(brano >= 0 && !ora_)) return;
  if (ora_) { prima_ = std::move(ora_); volume_prima_ = volume_; }
  brano_ = brano; versione_ = v; volume_ = 0; secondi_ = 0;
  if (brano >= 0) ora_ = prepara(brano, v);
}

int Musica::brano() const { return brano_; }
bool Musica::finito() const { return !ora_; }
double Musica::secondi() const { return secondi_; }

void Musica::genera(float* o, int n) {
  std::fill(o, o + 2 * n, 0.f);
  for (float& l : livelli_) l *= std::pow(.86f, static_cast<float>(n) / 960);
  const float tratto = static_cast<float>(n) / HZ;
  if (prima_) {
    const float a = std::max(0.f, volume_prima_ - tratto / .9f);
    prima_->aggiungi(o, n, volume_prima_, a, livelli_);
    if ((volume_prima_ = a) <= 0) prima_.reset();
  }
  if (ora_) {
    const bool basta = giri_ > 0 && ora_->giri() >= giri_;
    const float a = basta ? std::max(0.f, volume_ - tratto / 1.2f) : std::min(1.f, volume_ + tratto / .35f);
    ora_->aggiungi(o, n, volume_, a, livelli_);
    volume_ = a; secondi_ += tratto;
    if (basta && a <= 0) ora_.reset();
  }
  // il filtro in uscita dell'Amiga, e un filo di stanza: due rimbalzi incrociati
  for (int i = 0; i < n; ++i) {
    for (std::size_t c = 0; c < 2; ++c) { float& x = o[static_cast<std::size_t>(2 * i) + c]; sordo_[c] += (x - sordo_[c]) * .62f; x = sordo_[c]; }
    float *e = &eco_[testa_ * 2], &s = o[2 * i], &d = o[2 * i + 1];
    const float* f = &eco_[(testa_ + 2300) % 6000 * 2];
    const float es = e[0] * .55f + f[1] * .45f, ed = e[1] * .55f + f[0] * .45f;
    e[0] = s + ed * .34f; e[1] = d + es * .34f;
    testa_ = (testa_ + 1) % 6000;
    s = std::tanh((s + es * .2f) * 1.1f); d = std::tanh((d + ed * .2f) * 1.1f);
    if (i % 3 == 0) { onda_[scritto_] = (s + d) / 2; scritto_ = (scritto_ + 1) % onda_.size(); }
  }
}
