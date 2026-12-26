#include "nucleo/sfida.hpp"

#include <algorithm>
#include <cmath>

namespace nucleo {

Sfida::Sfida(std::uint32_t seme, int giro) : seme_(seme), fase_(static_cast<double>((static_cast<std::uint64_t>(seme) * 173 + static_cast<unsigned>(giro) * 53u) % 360) * 3.141592653589793 / 180) {
  s_.giro = giro;
  s_.limite = 250 - 12 * giro;
  s_.x = seme % 2 ? 54 : 326;
}

double Sfida::margine() const { return std::min(s_.x - fascia()[0], fascia()[1] - s_.x); }

double Sfida::vento() const {
  const double raffica = std::sin(s_.tempo * .051 + fase_) + .48 * std::sin(s_.tempo * .109 + 3 * fase_);
  return raffica * (.32 + s_.giro * .05) + (seme_ % 2 ? -1 : 1) * (.18 + .05 * s_.giro);
}

void Sfida::passo(int sterzo, bool freno) {
  if (s_.esito) { s_.dopo = std::min(CODA, s_.dopo + 1); return; }
  if (freno && s_.distanza >= 3) { s_.esito = 2; return; }
  const double avanti = static_cast<double>(++s_.tempo) / s_.limite;
  const double raffica = std::sin(s_.tempo * .051 + fase_) + .48 * std::sin(s_.tempo * .109 + 3 * fase_), pende = (seme_ % 2 ? -1 : 1) * (.18 + .05 * s_.giro);
  s_.spinta = std::max(-5., std::min(5., s_.spinta * .69 + sterzo * 1.35 + raffica * (.32 + s_.giro * .05) + pende));
  s_.x = std::max(0., std::min(363., s_.x + s_.spinta));
  s_.distanza = std::max(1, 17 - static_cast<int>(std::floor(avanti * 16)));
  if (s_.distanza == 1) s_.esito = in_fascia() ? 1 : 3;

  t_.traccia.push_back(static_cast<float>(s_.x));
  t_.in_fascia += in_fascia();
  t_.spinta_max = std::max(t_.spinta_max, std::abs(s_.spinta));
  if (sterzo && sterzo != ultimo_) { t_.correzioni += ultimo_ != 0; ultimo_ = sterzo; }
}

std::string impronta(const Sfida& f) {
  const Corsa& s = f.stato();
  std::string o;
  const auto n = [&](long long v) { o += std::to_string(v); o += ','; };
  // al milionesimo: il seno del C++ e quello del JavaScript possono differire nell'ultima cifra
  n(s.tempo); n(s.limite); n(s.dopo); n(std::llround(s.x * 1e6)); n(std::llround(s.spinta * 1e6)); n(s.distanza); n(s.esito);
  return o;
}

}  // namespace nucleo
