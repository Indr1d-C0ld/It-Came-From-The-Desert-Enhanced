// Scrive data/ricetta.bin dalle risorse estratte e dai dischi, oppure la applica.
//   ricetta fai DISCHI ESTRATTI RICETTA [minimo]     e dice, pezzo per pezzo, quanto è scritto per intero e quanto si copia dai dischi
//   ricetta usa DISCHI RICETTA USCITA                come fa il gioco la prima volta
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <stdexcept>

#include "grafica/origini.hpp"
#include "nucleo/pacco.hpp"

using namespace grafica;
using U = std::size_t;

static Byte leggi(const std::string& p) { std::ifstream f(p, std::ios::binary); if (!f) throw std::runtime_error("manca " + p); return {std::istreambuf_iterator<char>(f), {}}; }
static void numero(Byte& b, U v) { for (; v > 127; v >>= 7) b.push_back(static_cast<std::uint8_t>(v | 128)); b.push_back(static_cast<std::uint8_t>(v)); }
static void parola(Byte& b, const std::string& s) { numero(b, s.size()); b.insert(b.end(), s.begin(), s.end()); }

// Cerca le copie più lunghe: catene di posti che cominciano con gli stessi otto byte
class Cercatore {
 public:
  explicit Cercatore(const Byte& m) : m_(m), testa_(1u << 22, -1), prima_(m.size(), -1) {
    for (U i = 0; i + 8 <= m.size(); ++i) { auto& t = testa_[chiave(m.data() + i)]; prima_[i] = t; t = static_cast<int>(i); }
  }
  std::pair<U, U> migliore(const Byte& b, U p, U vicino) const {
    U lungo = 0, dove = 0;
    const auto prova = [&](U q) { U n = 0; while (p + n < b.size() && q + n < m_.size() && b[p + n] == m_[q + n]) ++n; if (n > lungo) { lungo = n; dove = q; } };
    if (vicino < m_.size()) prova(vicino);
    if (p + 8 <= b.size()) { int giri = 3000; for (int q = testa_[chiave(b.data() + p)]; q >= 0 && giri--; q = prima_[static_cast<U>(q)]) prova(static_cast<U>(q)); }
    return {lungo, dove};
  }
 private:
  static U chiave(const std::uint8_t* d) { std::uint64_t v; std::memcpy(&v, d, 8); return static_cast<U>(v * 0x9E3779B97F4A7C15ull >> 42); }
  const Byte& m_;
  std::vector<int> testa_, prima_;
};

static U fai(Byte& r, const Byte& b, const Cercatore& c, U minimo, const Byte& m) {
  Byte ops, scritti;
  U quante = 0, interi = 0, ultimo = 0;
  const auto chiudi = [&](U lungo, U dove) {
    numero(ops, scritti.size()); ops.insert(ops.end(), scritti.begin(), scritti.end()); interi += scritti.size(); scritti.clear();
    numero(ops, lungo);
    if (lungo) { const long d = static_cast<long>(dove) - static_cast<long>(ultimo); numero(ops, d < 0 ? static_cast<U>(-d - 1) << 1 | 1 : static_cast<U>(d) << 1); ultimo = dove + lungo; }
    ++quante;
  };
  for (U p = 0; p < b.size();) {
    const bool uguali = p + 24 <= b.size() && std::all_of(b.begin() + static_cast<long>(p), b.begin() + static_cast<long>(p + 24), [&](auto v) { return v == b[p]; });
    const auto [n, q] = c.migliore(b, p, ultimo + scritti.size());
    if (n >= minimo && !(uguali && n < 24)) { chiudi(n, q); p += n; } else scritti.push_back(b[p++]);
  }
  if (!scritti.empty()) chiudi(0, 0);
  numero(r, quante); r.insert(r.end(), ops.begin(), ops.end());
  (void)m;
  return interi;
}

int main(int n, char** v) try {
  if (n < 5) { std::fputs("uso: ricetta fai DISCHI ESTRATTI RICETTA [minimo] | ricetta usa DISCHI RICETTA USCITA\n", stderr); return 2; }
  Originali o;
  o.cerca(v[2]);
  std::fprintf(stderr, "dischi %d%d%d, midi %zu\n", o.disco(0), o.disco(1), o.disco(2), o.midi().size());
  if (!std::strcmp(v[1], "usa")) { ricostruisci(v[3], o, v[4]); return 0; }
  const U minimo = n > 5 ? static_cast<U>(std::atoi(v[5])) : 8;
  const Byte m = o.miniera();
  std::fprintf(stderr, "miniera %zu byte\n", m.size());
  const Cercatore c(m);
  Byte r;
  parola(r, sha256(m));
  const Byte b = leggi(std::string(v[3]) + "/risorse.bin");
  const auto u32 = [&](U p) { return static_cast<U>(b.at(p)) | static_cast<U>(b.at(p + 1)) << 8 | static_cast<U>(b.at(p + 2)) << 16 | static_cast<U>(b.at(p + 3)) << 24; };
  parola(r, "risorse.bin"); parola(r, sha256(b));
  const U pezzi = u32(4);
  numero(r, pezzi);
  U p = 8;
  for (U k = 0; k < pezzi; ++k) {
    const U q = static_cast<U>(b[p + 1] | b[p + 2] << 8), l = u32(p + 3 + q), testa = 7 + q;
    const std::string nome(b.begin() + static_cast<long>(p + 3), b.begin() + static_cast<long>(p + 3 + q));
    const Byte tutto(b.begin() + static_cast<long>(p), b.begin() + static_cast<long>(p + testa + l)), corpo(tutto.begin() + static_cast<long>(testa), tutto.end());
    p += testa + l;
    if (nome.starts_with("midi/")) {
      const auto f = std::find_if(o.midi().begin(), o.midi().end(), [&](const auto& x) { return x.second == corpo; });
      if (f == o.midi().end()) throw std::runtime_error("manca il MIDI di " + nome);
      parola(r, f->first); numero(r, 1); numero(r, testa); r.insert(r.end(), tutto.begin(), tutto.begin() + static_cast<long>(testa)); numero(r, 0); parola(r, sha256(corpo));
      std::printf("%s\t%zu\t%zu\n", nome.c_str(), l, U{0});
      continue;
    }
    parola(r, "");
    const U interi = fai(r, tutto, c, minimo, m);
    std::printf("%s\t%zu\t%zu\n", nome.c_str(), l, interi);
  }
  const Byte t = leggi(std::string(v[3]) + "/testi.tsv");
  parola(r, "testi.tsv"); parola(r, sha256(t)); numero(r, 1); parola(r, "");
  std::printf("testi.tsv\t%zu\t%zu\n", t.size(), fai(r, t, c, minimo, m));
  const std::string z = nucleo::gonfia(std::string(r.begin(), r.end()));
  std::ofstream f(v[4], std::ios::binary);
  f << "SG5R";
  for (int i = 0; i < 32; i += 8) f.put(static_cast<char>(r.size() >> i));
  f << z;
  std::fprintf(stderr, "ricetta %zu byte, %zu prima di comprimere\n", z.size() + 8, r.size());
  return 0;
} catch (const std::exception& e) { std::fprintf(stderr, "%s\n", e.what()); return 1; }
