#include "grafica/caratteri.hpp"

#include <fstream>
#include <iterator>
#include <stdexcept>

namespace grafica {

std::vector<char32_t> utf8(std::string_view s) {
  std::vector<char32_t> v;
  for (std::size_t i = 0; i < s.size();) {
    const auto b = static_cast<unsigned char>(s[i++]);
    int n = b < 0x80 ? 0 : b >> 5 == 6 ? 1 : b >> 4 == 14 ? 2 : b >> 3 == 30 ? 3 : 0;
    char32_t c = n ? b & (0x3f >> n) : b;
    for (; n && i < s.size(); --n) c = c << 6 | (static_cast<unsigned char>(s[i++]) & 0x3f);
    v.push_back(c);
  }
  return v;
}

namespace { Sigle sigle; }
void imposta_sigle(Sigle s) { sigle = std::move(s); }
std::string espandi(std::string_view s) {
  std::string o;
  for (std::size_t i = 0; i < s.size();) {
    const std::size_t a = s.find('{', i), b = a == std::string_view::npos ? a : s.find('}', a);
    if (b == std::string_view::npos) { o += s.substr(i); break; }
    o += s.substr(i, a - i);
    const auto k = sigle.find(std::string(s.substr(a + 1, b - a - 1)));
    if (k == sigle.end()) { o += '{'; i = a + 1; } else { o += k->second; i = b + 1; }
  }
  return o;
}

Carattere::Carattere(const std::string& file) {
  std::ifstream f(file, std::ios::binary);
  const std::vector<std::uint8_t> b{std::istreambuf_iterator<char>(f), {}};
  std::size_t inizio = 0, quanti = 0;
  if (b.size() > 32 && b[0] == 0x72 && b[1] == 0xb5 && b[2] == 0x4a && b[3] == 0x86) {
    const auto n = [&](std::size_t p) { return static_cast<std::size_t>(b[p] | b[p + 1] << 8 | b[p + 2] << 16); };
    inizio = n(8); quanti = n(16); passo_ = static_cast<int>(n(20)); h_ = static_cast<int>(n(24)); w_ = static_cast<int>(n(28));
  } else if (b.size() > 4 && b[0] == 0x36 && b[1] == 0x04) {                      // PSF1: sempre largo 8
    inizio = 4; quanti = b[2] & 1 ? 512 : 256; passo_ = h_ = b[3]; w_ = 8;
  } else throw std::runtime_error(file + ": manca o non è un carattere PSF");
  const std::size_t tabella = inizio + quanti * static_cast<std::size_t>(passo_);
  if (tabella > b.size()) throw std::runtime_error(file + ": file troncato");
  bit_.assign(b.begin() + static_cast<std::ptrdiff_t>(inizio), b.begin() + static_cast<std::ptrdiff_t>(tabella));
  std::size_t p = tabella;
  for (std::size_t g = 0; g < quanti && p < b.size(); ++g) {
    if (inizio == 4) {
      bool sequenza = false;
      for (; p + 1 < b.size(); p += 2) {
        const int c = b[p] | b[p + 1] << 8;
        if (c == 0xffff) { p += 2; break; }
        if (c == 0xfffe) sequenza = true;
        if (!sequenza) dove_.emplace(static_cast<char32_t>(c), static_cast<int>(g));
      }
    } else {
      std::string s;
      bool sequenza = false;
      for (; p < b.size() && b[p] != 0xff; ++p) { sequenza |= b[p] == 0xfe; if (!sequenza) s += static_cast<char>(b[p]); }
      ++p;
      for (const char32_t c : utf8(s)) dove_.emplace(c, static_cast<int>(g));
    }
  }
}

int Carattere::misura(std::string_view s) const {
  if (s.find('{') != std::string_view::npos) { const std::string e = espandi(s); return static_cast<int>(utf8(e).size()) * w_; }
  return static_cast<int>(utf8(s).size()) * w_;
}

int Carattere::scrivi(Tela& t, int x, int y, std::string_view grezzo, Colore c, bool ombra) const {
  const std::string s = espandi(grezzo);
  for (const char32_t u : utf8(s)) {
    auto i = dove_.find(u);
    if (i == dove_.end()) i = dove_.find(U'?');
    const std::uint8_t* g = bit_.data() + i->second * passo_;
    const int byte = passo_ / h_;
    for (int giro = ombra ? 0 : 1; giro < 2; ++giro)
      for (int j = 0; j < h_; ++j) for (int k = 0; k < w_; ++k)
        if (g[j * byte + k / 8] & (0x80 >> (k & 7))) t.pixel(x + k + 1 - giro, y + j + 1 - giro, giro ? c : static_cast<Colore>(BUIO));
    x += w_;
  }
  return x;
}

std::vector<std::string> Carattere::righe(std::string_view grezzo, int largo) const {
  const std::string s = espandi(grezzo);
  std::vector<std::string> v(1);
  for (std::size_t i = 0; i < s.size();) {
    const std::size_t f = std::min(s.find(' ', i), s.size());
    const std::string parola = s.substr(i, f - i);
    if (!v.back().empty() && misura(v.back()) + misura(parola) + w_ > largo) v.emplace_back();
    if (!v.back().empty()) v.back() += ' ';
    v.back() += parola;
    i = f + 1;
  }
  return v;
}

int Carattere::paragrafo(Tela& t, int x, int y, int largo, std::string_view s, Colore c, int righe_max) const {
  auto v = righe(s, largo);
  if (static_cast<int>(v.size()) > righe_max) { v.resize(static_cast<std::size_t>(righe_max)); v.back() += "…"; }
  for (const auto& r : v) { scrivi(t, x, y, r, c); y += h_ + 1; }
  return y;
}

}  // namespace grafica
