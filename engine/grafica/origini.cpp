#include "grafica/origini.hpp"

#include <algorithm>
#include <bit>
#include <fstream>
#include <iterator>
#include <stdexcept>

#include "nucleo/pacco.hpp"

namespace fs = std::filesystem;

namespace grafica {
namespace {

using U = std::size_t;
__extension__ typedef unsigned __int128 Grande;
[[noreturn]] void rovinato(const char* s) { throw std::runtime_error(s); }
std::uint32_t be16(const Byte& b, U p) { if (p + 2 > b.size()) rovinato("disco rovinato"); return static_cast<std::uint32_t>(b[p] << 8 | b[p + 1]); }
std::uint32_t be32(const Byte& b, U p) { return be16(b, p) << 16 | be16(b, p + 2); }
std::uint32_t le16(const Byte& b, U p) { if (p + 2 > b.size()) rovinato("archivio rovinato"); return static_cast<std::uint32_t>(b[p] | b[p + 1] << 8); }
std::uint32_t le32(const Byte& b, U p) { return le16(b, p) | le16(b, p + 2) << 16; }
void unisci(Byte& a, const Byte& b) { a.insert(a.end(), b.begin(), b.end()); }

Byte leggi(const fs::path& p) { std::ifstream f(p, std::ios::binary); return {std::istreambuf_iterator<char>(f), {}}; }

// Le impronte dei tre dischi riconosciuti
constexpr std::array<const char*, Originali::DISCHI> DISCHI_NOTI{"5197cba52b42d6736685a48cd2a86f7d663bcd073c56b123647aa5463b017e69", "c82c939c52708965b43ab944efe0d258010f4e5cf77bd838499dc9f171d224be", "8c41a158f49dda7465484342633afde8799c467534e2ca9fd0e26db822e74060"};

struct File { std::string nome; Byte b; };

// Il file system OFS di un disco Amiga: ogni blocco porta la sua somma di controllo
class Floppy {
 public:
  explicit Floppy(const Byte& d) : d_(d), visti_(1760) { cartella(880, ""); std::sort(file.begin(), file.end(), [](const File& a, const File& b) { return a.nome < b.nome; }); }
  std::vector<File> file;
 private:
  U blocco(U i) {
    if (!i || i >= 1760 || visti_[i]) rovinato("disco rovinato");
    visti_[i] = true;
    std::uint32_t s = 0;
    for (U k = 0; k < 128; ++k) s += be32(d_, i * 512 + k * 4);
    if (s) rovinato("disco rovinato");
    return i * 512;
  }
  U cartella(U i, const std::string& dove) {
    const U p = blocco(i);
    const auto w = [&](U q, U k) { return be32(d_, q + k * 4); };
    const std::string nome(d_.begin() + static_cast<long>(p + 433), d_.begin() + static_cast<long>(p + 433 + std::min<U>(d_[p + 432], 30)));
    const std::string qui = dove + "/" + nome;
    if (w(p, 127) == 1 || w(p, 127) == 2) {
      for (U k = 6; k < 78; ++k) for (U n = w(p, k); n;) n = cartella(n, qui);
    } else {
      Byte b;
      std::uint32_t seq = 1;
      for (U n = w(p, 4); n; ++seq) {
        const U q = blocco(n);
        const U quanti = w(q, 3);
        if (w(q, 0) != 8 || w(q, 2) != seq || quanti > 488) rovinato("disco rovinato");
        b.insert(b.end(), d_.begin() + static_cast<long>(q + 24), d_.begin() + static_cast<long>(q + 24 + quanti));
        n = w(q, 4);
      }
      if (b.size() != w(p, 81)) rovinato("disco rovinato");
      file.push_back({qui, std::move(b)});
    }
    return w(p, 124);
  }
  const Byte& d_;
  std::vector<bool> visti_;
};

// La compressione LZW degli archivi del gioco
Byte spacchetta(const Byte& b) {
  if (b.size() < 7 || b[0] != 'L' || b[1] != 'Z') return b;
  const U n = be32(b, 3);
  if (n > 1u << 22) rovinato("disco rovinato");
  Byte o;
  std::vector<Byte> t;
  const auto daccapo = [&] { t.clear(); for (int i = 0; i < 256; ++i) t.push_back({static_cast<std::uint8_t>(i)}); };
  daccapo();
  std::uint32_t acc = 0;
  int bit = 0, misura = 9;
  Byte prima;
  for (U i = 7; i < b.size(); ++i) {
    acc = acc << 8 | b[i]; bit += 8;
    if (bit < misura) continue;
    bit -= misura;
    const U codice = acc >> bit;
    acc &= (1u << bit) - 1;
    if (codice == (1u << misura) - 1) break;
    if (codice == (1u << misura) - 2) { daccapo(); misura = std::min(misura + 1, 12); prima.clear(); continue; }
    if (codice > t.size() || (codice == t.size() && prima.empty())) rovinato("disco rovinato");
    Byte ora = codice < t.size() ? t[codice] : prima;
    if (codice == t.size()) ora.push_back(prima[0]);
    if (!prima.empty()) { prima.push_back(ora[0]); t.push_back(std::move(prima)); }
    unisci(o, ora);
    prima = std::move(ora);
  }
  o.push_back(b[2]);
  if (o.size() != n) rovinato("disco rovinato");
  return o;
}

// Le figure SMS: piani di bit compressi, da mettere un byte per punto; e la tavolozza a quattro bit portata a otto
void figure(const Byte& d, Byte& m) {
  for (U p = 0; p + 26 <= d.size() && d[p] == 'S' && d[p + 1] == 'M' && d[p + 2] == 'S';) {
    const U n = be32(d, p + 4), w = be16(d, p + 8), h = be16(d, p + 10), profondo = d[p + 16];
    const std::uint32_t maschera = be32(d, p + 20);
    const bool colori = d[p + 24], modo = d[p + 25];
    const U da = p + 26 + (colori ? 128 : 0), fine = da + n;
    if (fine > d.size() || profondo > 8 || w * h > 1u << 22) return;
    const auto piano = [&](U i) { return maschera >> (4 * i) & 15; };
    U quanti = 0;
    for (U i = 0; i < profondo; ++i) quanti += piano(i) != 8 && piano(i) != 12 && piano(i) != 13;
    const U passo = 2 * ((w + 15) / 16), attesi = passo * h * quanti;
    Byte q;
    for (U i = da; i < fine && q.size() < attesi;) {
      const auto x = d[i++];
      if (x == 174 && i + 1 < fine) { q.insert(q.end(), static_cast<U>(d[i + 1]) + 1, d[i]); i += 2; } else q.push_back(x);
    }
    q.resize(attesi);
    Byte punti(w * h);
    U k = 0;
    for (U i = 0; i < profondo; ++i) {
      if (piano(i) == 13) for (auto& v : punti) v |= static_cast<std::uint8_t>(1u << i);
      if (piano(i) == 8 || piano(i) == 12 || piano(i) == 13) continue;
      for (U y = 0; y < h; ++y) for (U x = 0; x < w; ++x) {
        const U s = x / 8, a = modo ? (k * passo + s) * h + y : (s * quanti + k) * h + y;
        if (q[a] >> (7 - x % 8) & 1) punti[y * w + x] |= static_cast<std::uint8_t>(1u << i);
      }
      ++k;
    }
    if (colori) for (U i = 0; i < 96; ++i) m.push_back(static_cast<std::uint8_t>((d[p + 26 + i] >> 4) * 17));
    unisci(m, punti);
    p = fine;
  }
}

// Le parole dell'Amiga hanno prima il byte alto: qui girate, contando da un byte pari e da uno dispari
void girate(const Byte& b, Byte& m) { for (U s = 0; s < 2; ++s) for (U i = s; i + 1 < b.size(); i += 2) { m.push_back(b[i + 1]); m.push_back(b[i]); } }

constexpr std::uint32_t CHIUSI = 2753404973u;                                        // i colori delle tessere su cui non si cammina
const char* const ARCHIVI = " ANI INSTS OPEN SCORES UNDER BACKS PEOPLE BACKS1 BIGANT CHICK FIGHT FIRE HOSP WANI OPENIBM2 ";

// I labirinti del formicaio: le caselle per righe, e dove si cammina. Ogni quattro punti per tre, con tre punti liberi attorno, solo la zona più grande
void labirinto(const Byte& d, const Byte& tessere, Byte& m) {
  constexpr U C = 50, R = 37, L = 1600, A = 999, NX = 400, NY = 333;
  const auto casella = [&](U x, U y) { return static_cast<U>(d[8 + (x * R + y) * 2 + 1]); };
  for (U y = 0; y < R; ++y) for (U x = 0; x < C; ++x) m.push_back(static_cast<std::uint8_t>(casella(x, y)));
  if (tessere.size() != 608 * 216) return;
  std::vector<std::uint32_t> pieni((L + 1) * (A + 1));                          // somme: quanti punti chiusi ci sono in un riquadro
  for (U y = 0; y < A; ++y) for (U x = 0; x < L; ++x) {
    const U k = casella(x / 32, y / 27);
    const std::uint8_t v = k ? tessere[((k - 1) % 8 * 27 + y % 27) * 608 + (k - 1) / 8 * 32 + x % 32] : 0;
    pieni[(y + 1) * (L + 1) + x + 1] = (CHIUSI >> (v & 31) & 1) + pieni[y * (L + 1) + x + 1] + pieni[(y + 1) * (L + 1) + x] - pieni[y * (L + 1) + x];
  }
  std::vector<int> zona(NX * NY, -1);
  for (U y = 0; y < NY; ++y) for (U x = 0; x < NX; ++x) {
    const U px = x * 4 + 2, py = y * 3 + 1;
    if (px < 3 || py < 3 || px + 4 > L || py + 4 > A) continue;
    const U x0 = px - 3, y0 = py - 3, x1 = px + 4, y1 = py + 4;
    if (pieni[y1 * (L + 1) + x1] + pieni[y0 * (L + 1) + x0] == pieni[y0 * (L + 1) + x1] + pieni[y1 * (L + 1) + x0]) zona[y * NX + x] = 0;
  }
  int quale = 0, scelta = 0;
  U massima = 0;
  for (U i = 0; i < zona.size(); ++i) if (!zona[i]) {
    std::vector<U> fila{i};
    zona[i] = ++quale;
    for (U k = 0; k < fila.size(); ++k) {
      const U q = fila[k], x = q % NX, y = q / NX;
      const auto prova = [&](U n) { if (!zona[n]) { zona[n] = quale; fila.push_back(n); } };
      if (x) prova(q - 1);
      if (x + 1 < NX) prova(q + 1);
      if (y) prova(q - NX);
      if (y + 1 < NY) prova(q + NX);
    }
    if (fila.size() > massima) { massima = fila.size(); scelta = quale; }
  }
  for (U i = 0; i < zona.size(); i += 8) { int v = 0; for (U k = 0; k < 8; ++k) v = v << 1 | (i + k < zona.size() && zona[i + k] == scelta); m.push_back(static_cast<std::uint8_t>(v)); }
}

void archivio(const Byte& b, Byte& m) {
  std::vector<Byte> labirinti;
  Byte tessere;
  const U n = be16(b, 0), testa = 6 + be32(b, 2);
  U i = 6;
  for (U k = 0; k < n; ++k) {
    const U nome = i;
    while (i < b.size() && b[i]) ++i;
    const std::string chi(b.begin() + static_cast<long>(nome), b.begin() + static_cast<long>(i));
    const U da = testa + be32(b, i + 1), quanti = be32(b, i + 5);
    i += 9;
    if (da + quanti > b.size()) rovinato("disco rovinato");
    const Byte d = spacchetta({b.begin() + static_cast<long>(da), b.begin() + static_cast<long>(da + quanti)});
    unisci(m, d); girate(d, m); figure(d, m);
    if (chi == "tilemaps") for (U k2 = 0; k2 + 1 < d.size(); k2 += 2) { const auto v = be16(d, k2) - 1; m.push_back(static_cast<std::uint8_t>(v)); m.push_back(static_cast<std::uint8_t>(v >> 8)); }      // la valle: qui le tessere si contano da zero
    if (chi.ends_with(".til") && d.size() >= 8 + 50 * 37 * 2) labirinti.push_back(d);
    if (chi == "tilz.pic" && m.size() >= 608 * 216) tessere.assign(m.end() - 608 * 216, m.end());
  }
  for (const auto& d : labirinti) labirinto(d, tessere, m);
}

Byte gonfi(const std::string& s) { return {s.begin(), s.end()}; }

// I file dentro uno zip, dalla sua tabella in fondo
std::vector<File> zip(const Byte& b) {
  std::vector<File> v;
  if (b.size() < 22) return v;
  U f = b.size() - 22;
  while (f && le32(b, f) != 0x06054b50 && b.size() - f < 66000) --f;
  if (le32(b, f) != 0x06054b50) return v;
  U p = le32(b, f + 16);
  for (U n = le16(b, f + 10); n--;) {
    if (le32(b, p) != 0x02014b50) rovinato("archivio rovinato");
    const U modo = le16(b, p + 10), stretto = le32(b, p + 20), largo = le32(b, p + 24), nomi = le16(b, p + 28), q = le32(b, p + 42);
    if (p + 46 + nomi > b.size()) rovinato("archivio rovinato");
    const std::string nome(b.begin() + static_cast<long>(p + 46), b.begin() + static_cast<long>(p + 46 + nomi));
    p += 46 + nomi + le16(b, p + 30) + le16(b, p + 32);
    const U da = q + 30 + le16(b, q + 26) + le16(b, q + 28);
    if (largo > 1u << 26 || (modo && modo != 8) || nome.empty() || nome.back() == '/') continue;
    if (da > b.size() || stretto > b.size() - da) rovinato("archivio rovinato");
    v.push_back({nome, modo ? gonfi(nucleo::sgonfia(std::string(b.begin() + static_cast<long>(da), b.begin() + static_cast<long>(da + stretto)), 0, stretto, largo)) : Byte(b.begin() + static_cast<long>(da), b.begin() + static_cast<long>(da + stretto))});
  }
  return v;
}

std::string minuscolo(std::string s) { for (char& c : s) if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32); return s; }

// Un intero a gruppi di sette bit
U numero(const Byte& b, U& p) { U v = 0; for (int s = 0; s < 35; s += 7) { if (p >= b.size()) rovinato("ricetta rovinata"); const U c = b[p++]; v |= (c & 127) << s; if (c < 128) return v; } rovinato("ricetta rovinata"); }
std::string parola(const Byte& b, U& p) { const U n = numero(b, p); if (n > b.size() - p) rovinato("ricetta rovinata"); std::string s(b.begin() + static_cast<long>(p), b.begin() + static_cast<long>(p + n)); p += n; return s; }

void scrivi(const fs::path& p, const Byte& b) {
  fs::path q = p;
  q += ".nuovo";
  { std::ofstream f(q, std::ios::binary); f.write(reinterpret_cast<const char*>(b.data()), static_cast<std::streamsize>(b.size())); if (!f.flush()) throw std::runtime_error("non riesco a scrivere " + p.string()); }
  fs::rename(q, p);
}

}  // namespace

std::string sha256(const std::uint8_t* d, std::size_t n) {
  static const auto K = [] {                                                   // le costanti sono radici di numeri primi: si calcolano, a interi
    std::array<std::uint32_t, 72> k{};
    const auto radice = [](unsigned primo, int grado) {                        // i primi 32 bit dopo la virgola
      Grande a = 0;
      for (int b = 35; b >= 0; --b) { const Grande c = a | static_cast<Grande>(1) << b; const auto q = grado == 2 ? c * c : c * c * c; if (q <= static_cast<Grande>(primo) << (32 * grado)) a = c; }
      return static_cast<std::uint32_t>(a);
    };
    U i = 0;
    for (unsigned p = 2; i < 64; ++p) { bool ok = true; for (unsigned q = 2; q * q <= p; ++q) ok = ok && p % q; if (ok) { k[i] = radice(p, 3); if (i < 8) k[64 + i] = radice(p, 2); ++i; } }
    return k;
  }();
  std::array<std::uint32_t, 8> h{};
  std::copy_n(K.begin() + 64, 8, h.begin());
  Byte coda(d + n / 64 * 64, d + n);
  coda.push_back(128);
  while (coda.size() % 64 != 56) coda.push_back(0);
  for (int i = 7; i >= 0; --i) coda.push_back(static_cast<std::uint8_t>(static_cast<std::uint64_t>(n) * 8 >> (8 * i)));
  const auto giro = [&](const std::uint8_t* b) {
    std::array<std::uint32_t, 64> w{};
    for (U i = 0; i < 16; ++i) w[i] = static_cast<std::uint32_t>(b[i * 4]) << 24 | static_cast<std::uint32_t>(b[i * 4 + 1]) << 16 | static_cast<std::uint32_t>(b[i * 4 + 2]) << 8 | b[i * 4 + 3];
    const auto r = [](std::uint32_t x, int k) { return std::rotr(x, k); };
    for (U i = 16; i < 64; ++i) w[i] = w[i - 16] + (r(w[i - 15], 7) ^ r(w[i - 15], 18) ^ w[i - 15] >> 3) + w[i - 7] + (r(w[i - 2], 17) ^ r(w[i - 2], 19) ^ w[i - 2] >> 10);
    auto q = h;
    for (U i = 0; i < 64; ++i) {
      const auto a = q[7] + (r(q[4], 6) ^ r(q[4], 11) ^ r(q[4], 25)) + ((q[4] & q[5]) ^ (~q[4] & q[6])) + K[i] + w[i];
      const auto c = (r(q[0], 2) ^ r(q[0], 13) ^ r(q[0], 22)) + ((q[0] & q[1]) ^ (q[0] & q[2]) ^ (q[1] & q[2]));
      q = {a + c, q[0], q[1], q[2], q[3] + a, q[4], q[5], q[6]};
    }
    for (U i = 0; i < 8; ++i) h[i] += q[i];
  };
  for (U i = 0; i + 64 <= n; i += 64) giro(d + i);
  for (U i = 0; i < coda.size(); i += 64) giro(coda.data() + i);
  std::string s;
  for (const auto v : h) for (int i = 28; i >= 0; i -= 4) s += "0123456789abcdef"[v >> i & 15];
  return s;
}

void Originali::guarda(const std::string& nome, const Byte& b, int profondo) {
  const std::string m = minuscolo(nome);
  if (b.size() > 4 && b[0] == 'P' && b[1] == 'K' && b[2] == 3 && b[3] == 4) { if (profondo < 3) for (const auto& f : zip(b)) guarda(f.nome, f.b, profondo + 1); return; }
  if (b.size() == DISCO && b[0] == 'D' && b[1] == 'O' && b[2] == 'S') {
    const std::string h = sha256(b);
    for (U i = 0; i < DISCHI; ++i) if (h == DISCHI_NOTI[i]) { if (dischi_[i].empty()) { dischi_[i] = b; ++nuovi_; } return; }
    ++estranei_;
  } else if (m.ends_with(".mid") && b.size() > 4 && b.size() < 1u << 20) {
    const auto barra = m.find_last_of("/\\");
    if (midi_.emplace(m.substr(barra == std::string::npos ? 0 : barra + 1), b).second) ++nuovi_;
  }
}

int Originali::cerca(const fs::path& p) {
  const int prima = nuovi_;
  std::error_code e;
  int visti = 0;
  const auto uno = [&](const fs::path& f) {
    const auto n = fs::file_size(f, e);
    const auto u8 = f.filename().u8string();
    const std::string nome(u8.begin(), u8.end()), m = minuscolo(nome);
    if (e || n < 4 || n > 1u << 28 || !(m.ends_with(".zip") || m.ends_with(".adf") || m.ends_with(".mid"))) return;
    try { guarda(nome, leggi(f), 0); } catch (const std::exception&) { ++estranei_; }
  };
  if (fs::is_directory(p, e)) { for (fs::recursive_directory_iterator i(p, fs::directory_options::skip_permission_denied, e), z; !e && i != z && ++visti < 20000; i.increment(e)) if (std::error_code q; i->is_regular_file(q)) uno(i->path()); }
  else uno(p);
  return nuovi_ - prima;
}

Byte Originali::miniera() const {
  Byte m;
  m.reserve(1u << 25);
  for (const auto& d : dischi_) for (const auto& f : Floppy(d).file) {
    const auto& b = f.b;
    unisci(m, b); girate(b, m);
    if (std::string(ARCHIVI).find(" " + f.nome.substr(f.nome.rfind('/') + 1) + " ") != std::string::npos) { archivio(b, m); continue; }
    if (b.size() < 12 || std::string(b.begin() + 8, b.begin() + 12) != "8SVX") continue;
    for (U i = 12; i + 8 <= b.size();) {                                       // un suono campionato: il motore vuole i valori senza segno
      const U n = std::min<U>(be32(b, i + 4), b.size() - i - 8);
      if (b[i] == 'B' && b[i + 1] == 'O' && b[i + 2] == 'D' && b[i + 3] == 'Y') for (U k = 0; k < n; ++k) m.push_back(b[i + 8 + k] ^ 128);
      i += 8 + n + n % 2;
    }
  }
  return m;
}

// SG5R e la misura; poi, compressi: impronta della miniera, poi due uscite: per ognuna impronta (con tutti i pezzi), testa, pezzi.
// Un pezzo: nome del MIDI da cui dipende (o niente) e la lista «scrivi questi byte, copiane tanti da lì»
void ricostruisci(const std::string& ricetta, const Originali& o, const fs::path& dove) {
  if (!o.completi()) throw std::runtime_error("servono tutti e tre i dischi Amiga");
  Byte r = leggi(ricetta);
  if (r.size() < 8 || std::string(r.begin(), r.begin() + 4) != "SG5R") throw std::runtime_error("manca " + ricetta);
  r = gonfi(nucleo::sgonfia(std::string(r.begin() + 8, r.end()), 0, r.size() - 8, le32(r, 4)));
  const Byte m = o.miniera();
  U p = 0;
  if (parola(r, p) != sha256(m)) throw std::runtime_error("i dischi non corrispondono alla ricetta");
  std::vector<std::pair<std::string, Byte>> uscite;
  while (p < r.size()) {
    const std::string nome = parola(r, p), impronta = parola(r, p);
    const U pezzi = numero(r, p);
    Byte b;
    std::uint32_t messi = 0;
    bool tutti = true;
    for (U k = 0; k < pezzi; ++k) {
      const std::string midi = parola(r, p);
      Byte q;
      long ultimo = 0;
      for (U n = numero(r, p); n--;) {
        const U scritti = numero(r, p);
        if (scritti > r.size() - p) rovinato("ricetta rovinata");
        q.insert(q.end(), r.begin() + static_cast<long>(p), r.begin() + static_cast<long>(p + scritti)); p += scritti;
        const U copiati = numero(r, p);
        if (!copiati) continue;
        const U salto = numero(r, p);
        ultimo += salto & 1 ? -static_cast<long>(salto >> 1) - 1 : static_cast<long>(salto >> 1);
        if (ultimo < 0 || static_cast<U>(ultimo) > m.size() || copiati > m.size() - static_cast<U>(ultimo)) rovinato("ricetta rovinata");
        q.insert(q.end(), m.begin() + ultimo, m.begin() + ultimo + static_cast<long>(copiati));
        ultimo += static_cast<long>(copiati);
      }
      if (!midi.empty()) {
        const std::string h = parola(r, p);
        const auto f = o.midi().find(midi);
        if (f == o.midi().end() || sha256(f->second) != h) { tutti = false; continue; }
        unisci(q, f->second);
      }
      unisci(b, q); ++messi;
    }
    if (nome == "risorse.bin") { Byte t{'S', 'G', '5', '7'}; for (int i = 0; i < 32; i += 8) t.push_back(static_cast<std::uint8_t>(messi >> i)); unisci(t, b); b = std::move(t); }
    if (tutti && sha256(b) != impronta) rovinato("ricetta rovinata");
    uscite.emplace_back(nome, std::move(b));
  }
  fs::create_directories(dove);
  for (const auto& [n, b] : uscite) scrivi(dove / n, b);
}

std::string impronta_ricetta(const std::string& ricetta) { return sha256(leggi(ricetta)); }

}  // namespace grafica
