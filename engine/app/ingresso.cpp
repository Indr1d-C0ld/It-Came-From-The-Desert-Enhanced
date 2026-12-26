#include "app/ingresso.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iterator>

using namespace grafica;
namespace fs = std::filesystem;

namespace {
constexpr int CIELO = 0, QUANTI = 24, TERRA = 32;                 // la tavolozza di questa schermata: 24 gradini di cielo, poi rocce, luci, dischi
constexpr int PX = 60, PY = 236, PW = 840, PH = 280, TY = PY + PH - 46;
std::string prima_riga(const fs::path& p) { std::ifstream f(p); std::string s; std::getline(f, s); return s; }
int rumore(int x) { const unsigned v = static_cast<unsigned>(x) * 2654435761u; return static_cast<int>((v ^ v >> 15) >> 8 & 0xffff); }
// Un profilo di tavolati: quote ferme, pareti ripide, bordo mosso
int profilo(int x, int seme, int base, int alto) {
  const auto quota = [&](int k) { return rumore(k + seme) % 5 < 2 ? alto - rumore(k * 3 + seme) % (alto / 3) : rumore(k * 7 + seme) % (alto / 4); };
  const int passo = 74, k = x / passo, f = x % passo;
  const double q = f < 60 ? quota(k) : quota(k) + (quota(k + 1) - quota(k)) * std::pow((f - 60) / 14., .6);
  return base - static_cast<int>(q) - rumore(x / 3 + seme) % 3;
}
}  // namespace

std::string Ingresso::estratti(const std::string& dati, const std::string& casa) {
  std::error_code e;
  return casa.empty() || fs::exists(dati + "/estratti/risorse.bin", e) ? dati + "/estratti" : casa + "/estratti";
}

bool Ingresso::a_posto(const std::string& dati, const std::string& casa) {
  const std::string d = estratti(dati, casa);
  std::error_code e;
  if (!fs::exists(d + "/risorse.bin", e) || !fs::exists(d + "/testi.tsv", e)) return false;
  return d.starts_with(dati) || prima_riga(d + "/ricetta.txt") == impronta_ricetta(dati + "/ricetta.bin");
}

Ingresso::Ingresso(std::string dati, std::string casa, bool italiano)
    : dati_(std::move(dati)), casa_(std::move(casa)), piccolo_(dati_ + "/caratteri/t14.psf"), medio_(dati_ + "/caratteri/t16.psf"), grande_(dati_ + "/caratteri/t24.psf"), it_(italiano) {
  detto_ = {"Trascina qui la cartella o i file dei dischi, oppure scegli con i pulsanti.", "Drop the folder or the disk files here, or use the buttons to pick them."};
}

bool Ingresso::da_solo(const std::vector<std::string>& posti) {
  std::vector<std::string> v;
  { std::ifstream f(casa_ + "/estratti/da.txt"); for (std::string r; std::getline(f, r);) if (!r.empty()) v.push_back(r); }
  v.insert(v.end(), posti.begin(), posti.end());
  std::error_code e;
  for (const auto& p : v) if (fs::exists(p, e) && o_.cerca(p)) usati_.push_back(p);
  if (o_.completi()) return completa();
  return false;
}

bool Ingresso::guarda(const std::string& percorso) {
  male_ = false;
  const int prima = o_.estranei();
  const int nuovi = o_.cerca(percorso);
  if (nuovi) usati_.push_back(percorso);
  if (o_.completi()) return completa();
  int mancano = 0;
  for (int i = 0; i < Originali::DISCHI; ++i) mancano += !o_.disco(i);
  const std::string n = std::to_string(mancano);
  if (nuovi) detto_ = mancano == 1 ? std::array<std::string, 2>{"Trovato. Manca ancora un disco.", "Found. One disk is still missing."} : std::array<std::string, 2>{"Trovato. Mancano ancora " + n + " dischi.", "Found. " + n + " disks are still missing."};
  else if (o_.estranei() > prima) { male_ = true; detto_ = {"Questi dischi non sono quelli dell’edizione che il gioco conosce, o sono rovinati.", "These disks are not from the edition the game knows, or they are damaged."}; }
  else { male_ = true; detto_ = {"Qui non ci sono i dischi del gioco: servono file .adf, anche dentro uno .zip.", "The game disks are not here: .adf files are needed, a .zip is fine too."}; }
  return false;
}

bool Ingresso::completa() {
  try {
    const fs::path d = fs::path(casa_) / "estratti";
    ricostruisci(dati_ + "/ricetta.bin", o_, d);
    { std::ofstream f(d / "da.txt"); for (const auto& p : usati_) { std::error_code e; const auto a = fs::absolute(p, e); f << (e ? p : a.string()) << "\n"; } }
    std::ofstream f(d / "ricetta.txt");                           // per ultimo: è il segno che il resto è finito
    f << impronta_ricetta(dati_ + "/ricetta.bin") << "\n";
    if (!f.flush()) throw std::runtime_error("ricetta.txt");
    pronto_ = true; scelto_ = 0;
    detto_ = {"Tutto pronto. I dischi non servono più.", "All set. The disks are no longer needed."};
  } catch (const std::exception& e) { male_ = true; detto_ = {std::string("Non è riuscito: ") + e.what(), std::string("That did not work: ") + e.what()}; }
  return pronto_;
}

const std::array<Ingresso::Tasto, 4>& Ingresso::tasti() {
  static const std::array<Tasto, 4> v{{{PX + 24, 250, {"Scegli la cartella", "Choose the folder"}, cartella}, {PX + 286, 200, {"Scegli i file", "Choose the files"}, file}, {PX + 498, 170, {"English", "Italiano"}, niente}, {PX + 680, 136, {"Esci", "Quit"}, esci}}};
  return v;
}

Ingresso::Esito Ingresso::premi(std::size_t i) {
  if (i == 2) { it_ = !it_; return niente; }
  if (i == 0 && pronto_) return gioca;
  return pronto_ && i == 1 ? niente : tasti()[i].fa;
}
Ingresso::Esito Ingresso::clic(int x, int y) {
  for (std::size_t i = 0; i < tasti().size(); ++i) if (const auto& q = tasti()[i]; x >= q.x && x < q.x + q.w && y >= TY && y < TY + 30) return premi(i);
  return niente;
}
Ingresso::Esito Ingresso::tasto(const std::string& nome) {
  if (nome == "Left") scelto_ = (scelto_ + 3) % 4;
  if (nome == "Right" || nome == "Tab") scelto_ = (scelto_ + 1) % 4;
  if (nome == "Return" || nome == "Space" || nome == "Keypad Enter") return premi(static_cast<std::size_t>(scelto_));
  return nome == "Escape" ? esci : niente;
}
void Ingresso::muovi(int x, int y) { for (std::size_t i = 0; i < tasti().size(); ++i) if (const auto& q = tasti()[i]; x >= q.x && x < q.x + q.w && y >= TY && y < TY + 30) scelto_ = static_cast<int>(i); }

void Ingresso::disegna(Tela& t, Tavolozza& p) const {
  const auto mescola = [](std::uint32_t a, std::uint32_t b, double k) { std::uint32_t o = 0; for (int s = 0; s < 24; s += 8) o |= static_cast<std::uint32_t>((a >> s & 255) * (1 - k) + (b >> s & 255) * k + .5) << s; return o; };
  p.fill(0);
  constexpr std::array<std::uint32_t, 6> ALBA{0x0c0a1e, 0x1b1438, 0x3c1f4e, 0x7a3352, 0xc05c48, 0xf2a65a};
  for (int i = 0; i < QUANTI; ++i) { const double k = i * 5. / (QUANTI - 1); const auto j = std::min<std::size_t>(static_cast<std::size_t>(k), 4); p[static_cast<std::size_t>(CIELO + i)] = mescola(ALBA[j], ALBA[j + 1], k - static_cast<double>(j)); }
  constexpr std::array<std::uint32_t, 16> COSE{0x4e2a48, 0x6a3850, 0x2a1830, 0x3a2038, 0x120c1a, 0x1c1222, 0xfff4d8, 0xffd890, 0xff8a4a, 0xff3c2c, 0x3c4a78, 0x5870a8, 0x27304f, 0xe8e0cc, 0xa89c88, 0x8890a0};
  std::copy(COSE.begin(), COSE.end(), p.begin() + TERRA);
  constexpr std::array<std::uint32_t, 13> TINTE{0xffeccb, 0xb7a08c, 0xffb660, 0x7fe6d3, 0xff7050, 0x191522, 0x0b0912, 0x6d4c5c, 0x9fdc7c, 0xffffff, 0x2c2536, 0x573a4c, 0xc8a8f0};
  std::copy(TINTE.begin(), TINTE.end(), p.begin() + CREMA);
  const auto cosa = [](int i) { return static_cast<Colore>(TERRA + i); };

  for (int y = 0; y < ALTO; ++y) for (int x = 0; x < LARGO; ++x) {
    const float k = std::min(1.f, static_cast<float>(y) / 236) * (QUANTI - 1.001f);
    t.riga(y)[x] = static_cast<Colore>(std::min(QUANTI - 1, static_cast<int>(k + retino(x, y))));
  }
  for (int i = 0; i < 170; ++i) { const int x = rumore(i) % LARGO, y = rumore(i + 500) % 150; if ((t_ / 12 + i) % 23) t.pixel(x, y, rumore(i + 900) % 4 ? static_cast<Colore>(CIELO + 14) : cosa(6)); }
  // La meteora: scende sempre verso lo stesso punto, e per un attimo l'orizzonte si accende
  const int giro = t_ % 260;
  if (giro < 60) for (int k = 0; k < 90; ++k) {
    const int d = giro * 7 - k, x = 820 - d, y = 12 + d * 4 / 9;
    if (d < 0 || y > 178) continue;
    const Colore c = k < 6 ? cosa(6) : k < 24 ? cosa(7) : k < 50 ? cosa(8) : static_cast<Colore>(CIELO + 15);
    if (k < 50 || (x + y) % 2) { t.pixel(x, y, c); if (k < 34) t.pixel(x, y - 1, c); if (k < 12) t.pixel(x, y + 1, c); }
  }
  if (giro >= 54 && giro < 72) for (int j = -26; j <= 0; ++j) for (int i = -60; i <= 60; ++i) { const float r = std::sqrt(static_cast<float>(i * i) / 5.f + static_cast<float>(j * j)) / static_cast<float>(27 - (giro - 54)); if (r < 1 && 1 - r > retino(i & 1023, j & 1023)) t.pixel(446 + i, 200 + j, r < .4f ? cosa(6) : cosa(7)); }
  for (int x = 0; x < LARGO; ++x) {
    const int a = profilo(x, 11, 206, 44), b = profilo(x + 31, 47, 226, 30);
    for (int y = a; y < ALTO; ++y) t.pixel(x, y, y < a + 2 || (y - a) / 5 % 3 == 1 ? cosa(retino(x, y) > .5f ? 1 : 0) : cosa(0));
    for (int y = b; y < ALTO; ++y) t.pixel(x, y, y < b + 2 ? cosa(3) : retino(x, y) > .8f ? cosa(3) : cosa(2));
  }
  // L'antenna di KBUG
  for (int y = 96; y < 236; ++y) { const int w = 2 + (y - 96) / 11; t.pixel(120 - w, y, cosa(4)); t.pixel(120 + w, y, cosa(4)); if (y % 9 < 9) { const int f = (y - 96) % 18, s = f < 9 ? f : 18 - f; t.pixel(120 - w + 2 * w * s / 9, y, cosa(4)); } if ((y - 96) % 18 == 0) t.rettangolo(120 - w, y, 2 * w + 1, 1, cosa(4)); }
  t.rettangolo(119, 84, 2, 14, cosa(4)); if (t_ % 34 < 20) { t.disco(119, 83, 2, cosa(9)); t.pixel(119, 82, cosa(7)); }

  grande_.al_centro(t, 480, 40, "SEGNALE 57", BIANCO);
  medio_.al_centro(t, 480, 70, "Lizard Breath, Nevada · 1951", AMBRA);

  t.rettangolo(PX, PY, PW, PH, NOTTE); t.cornice(PX, PY, PW, PH, BORDO); t.cornice(PX + 3, PY + 3, PW - 6, PH - 6, TASTO);
  int y = PY + 16;
  grande_.scrivi(t, PX + 24, y, pronto_ ? T("I dischi ci sono", "The disks are in") : T("Servono i dischi del 1989", "The 1989 disks are needed"), AMBRA); y += 32;
  y = medio_.paragrafo(t, PX + 24, y, 470, T("Segnale 57 è un motore nuovo, ma volti, fondali, suoni e musiche sono quelli di It Came from the Desert, di Cinemaware, e non si possono distribuire. Il gioco li ricava dalla tua copia per Amiga: tre dischi in formato .adf, anche dentro uno .zip.",
                                               "Segnale 57 is a new engine, but its faces, backdrops, sounds and music come from Cinemaware’s It Came from the Desert and cannot be distributed. The game builds them from your own Amiga copy: three disks in .adf format, zipped or not."), CREMA) + 8;
  piccolo_.paragrafo(t, PX + 24, y, 470, T("Se nella cartella ci sono anche i file .MID della versione DOS, avrai anche quelle musiche. Si fa una volta sola e niente esce dal tuo computer.",
                                         "If the folder also holds the .MID files of the DOS version, you get that music too. This is done once, and nothing leaves your computer."), SPENTO, 3);
  for (int i = 0; i < Originali::DISCHI; ++i) {                   // i tre dischetti: vuoti finché mancano
    const int x = PX + 530 + i * 98, a = PY + 24;
    const bool si = o_.disco(i) || pronto_;
    if (!si) { t.cornice(x, a, 82, 86, BORDO); for (int j = 2; j < 84; ++j) for (int k = 2; k < 80; ++k) if ((j + k) % 6 == 0) t.pixel(x + k, a + j, TASTO); }
    else {
      t.rettangolo(x, a, 82, 86, cosa(10)); t.rettangolo(x, a, 82, 2, cosa(11)); t.rettangolo(x, a, 2, 86, cosa(11)); t.rettangolo(x + 80, a + 2, 2, 84, cosa(12)); t.rettangolo(x + 2, a + 84, 80, 2, cosa(12));
      for (int j = 0; j < 6; ++j) t.rettangolo(x + 82 - 6 + j, a + j, 6 - j, 1, NOTTE);
      t.rettangolo(x + 20, a, 44, 28, cosa(15)); t.rettangolo(x + 20, a, 44, 1, cosa(13)); t.rettangolo(x + 48, a + 4, 9, 20, cosa(12)); t.rettangolo(x + 20, a + 28, 44, 1, cosa(12));
      t.rettangolo(x + 9, a + 38, 64, 46, cosa(13)); t.rettangolo(x + 9, a + 38, 64, 5, cosa(9)); for (int j = 0; j < 3; ++j) t.rettangolo(x + 14, a + 66 + j * 6, 54, 1, cosa(14));
      t.rettangolo(x + 4, a + 78, 4, 4, NOTTE);
    }
    const std::string n = T("Disco ", "Disk ") + std::to_string(i + 1);
    if (si) piccolo_.al_centro(t, x + 41, a + 47, std::to_string(i + 1), BUIO);
    piccolo_.al_centro(t, x + 41, a + 92, n, si ? VERDE : SPENTO);
  }
  const auto midi = static_cast<int>(o_.midi().size());
  piccolo_.al_centro(t, PX + 669, PY + 136, midi ? T("Musiche DOS: ", "DOS music: ") + std::to_string(midi) + T(" file", " files") : T("Musiche DOS: facoltative", "DOS music: optional"), midi ? VERDE : SPENTO);
  { int q = PY + 162; for (const auto& r : medio_.righe(messaggio(), 290)) { medio_.al_centro(t, PX + 669, q, r, male_ ? ROSSO : pronto_ ? VERDE : ACQUA); q += 18; if (q > PY + 216) break; } }
  for (std::size_t i = 0; i < tasti().size(); ++i) {
    const auto& q = tasti()[i];
    if (pronto_ && i == 1) continue;
    const bool si = static_cast<int>(i) == scelto_;
    t.rettangolo(q.x, TY, q.w, 30, si ? TASTO_VIVO : TASTO); t.cornice(q.x, TY, q.w, 30, si ? AMBRA : BORDO);
    medio_.al_centro(t, q.x + q.w / 2, TY + 7, pronto_ && !i ? T("Gioca", "Play") : q.nome[it_ ? 0 : 1], si ? BIANCO : CREMA);
  }
}
