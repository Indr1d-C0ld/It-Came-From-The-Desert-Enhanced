// Gioca partite a caso e ne stampa l'impronta: engine/test/oracolo.mjs fa lo stesso con il JavaScript.
//   banco PRIMO QUANTI [--tutto | --discesa | --ospedale | --sfida | --lame | --incendio | --volo]
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include <algorithm>
#include <iterator>
#include <array>

#include "grafica/archivio.hpp"
#include "nucleo/fronte.hpp"
#include "nucleo/soccorso.hpp"
#include "nucleo/fuga.hpp"
#include "nucleo/incendio.hpp"
#include "nucleo/lame.hpp"
#include "nucleo/sfida.hpp"
#include "nucleo/volo.hpp"

using namespace nucleo;

// Spedizioni con un pilota che ogni tanto sbaglia: abbastanza bravo da vincere spesso, abbastanza distratto da morire
static int discese(const Nidi& nidi, std::uint32_t primo, std::uint32_t quante) {
  for (std::uint32_t i = 0; i < quante; ++i) {
    const std::uint32_t seme = i % 2 ? primo + i : static_cast<std::uint32_t>((primo + static_cast<std::uint64_t>(i) * 7919) % 1000000);
    std::uint32_t x = seme + 1, h = 2166136261u;
    const auto dado = [&](std::uint32_t k) { x = x * 1664525u + 1013904223u; return static_cast<int>((x >> 16) % k); };
    const int bonus = dado(4), aiuti = dado(4), taniche = dado(5), errore = dado(4) * 12;
    const bool dosato = dado(2);
    Discesa d(nidi, seme, bonus, aiuti, taniche, dosato);
    const auto& s = d.stato();
    const auto segna = [&] { for (const char k : impronta(d)) h = (h ^ static_cast<unsigned char>(k)) * 16777619u; };
    segna();
    int mano = -1, giri = 0;
    for (; giri < 11000 && !s.esito; ++giri) {
      const int caso = dado(1000);
      if (caso < errore) {
        switch (caso % 6) {
          case 0: mano = dado(4); break;
          case 1: d.spara(); break;
          case 2: { int c = dado(65536) * 2; while (c < GN && !d.grotta().aperto[static_cast<std::size_t>(c)]) ++c; if (c < GN) d.vai(c); break; }
          case 3: d.cambia_meta(); break;
          case 4: if (dosato) d.getto(!s.breve); break;
          default: d.usa();
        }
        if (s.esito) break;
      } else if (caso < errore + 60) mano = -1;
      if (s.avviso == Avviso::allarme && !s.attesa && dado(100) >= errore) d.spara();
      if (mano < 0) {
        if (d.vicino()) { d.usa(); segna(); continue; }
        if (s.pista.empty()) d.segui();
      }
      d.passo(mano);
      segna();
    }
    Discesa r(nidi, seme, bonus, aiuti, taniche, dosato);
    if (!r.ripeti(d.mosse(), d.tempo()) || impronta(r) != impronta(d)) { std::fprintf(stderr, "ripresa della discesa diversa, seme %u\n", seme); return 1; }
    std::printf("%u %x %d %d/%d\n", seme, h, giri, s.esito, s.soccorsi);
  }
  return 0;
}

// Fughe a caso, più o meno prudenti, con qualche mossa impossibile. In più: da ogni ingresso deve esistere una via, con e senza kit
static int ospedale(std::uint32_t primo, std::uint32_t quante) {
  for (std::uint32_t i = 0; i < quante; ++i) {
    const std::uint32_t seme = static_cast<std::uint32_t>((primo + static_cast<std::uint64_t>(i) * 7919) % 1000000);
    std::uint32_t x = seme + 1, h = 2166136261u;
    const auto dado = [&](std::uint32_t k) { x = x * 1664525u + 1013904223u; return static_cast<int>((x >> 16) % k); };
    Fuga f(seme);
    const auto segna = [&] { for (const char k : impronta(f)) h = (h ^ static_cast<unsigned char>(k)) * 16777619u; };
    segna();
    const int prudenza = dado(101);
    for (int giri = 0; giri < 400 && !f.stato().esito; ++giri) {
      int j = dado(15) - 1;
      if (dado(5)) {
        const auto m = f.mosse();
        j = m[static_cast<std::size_t>(dado(static_cast<std::uint32_t>(m.size())))];
        if (dado(100) < prudenza) for (const int k : m) { if (!f.rischio(j)) break; j = k; }
      }
      h = (h ^ static_cast<std::uint32_t>(f.muovi(j))) * 16777619u;
      segna();
    }
    for (const bool kit : {false, true}) {
      Fuga g(seme);
      for (const int j : g.via(kit)) if (g.rischio(j) || !g.muovi(j)) return 1;
      if (g.stato().esito < 1 + kit || g.stato().fermi) { std::fprintf(stderr, "nessuna via, seme %u\n", seme); return 1; }
    }
    // con i biglietti in mezzo, il registro deve ricostruire la stessa fuga
    Fuga a(seme), b(seme);
    while (!a.stato().esito) { if (dado(4) == 0) a.chiedi(); const auto m = a.mosse(); a.muovi(a.stato().consiglio >= 0 ? a.stato().consiglio : m[static_cast<std::size_t>(dado(static_cast<std::uint32_t>(m.size())))]); }
    if (!b.ripeti(a.registro()) || impronta(a) != impronta(b) || a.stato().consigli != b.stato().consigli) { std::fprintf(stderr, "ripresa della fuga diversa, seme %u\n", seme); return 1; }
    std::printf("%u %x %d %d\n", seme, h, f.stato().mosse, f.stato().esito);
  }
  return 0;
}

// Corse con un pilota più o meno sveglio. In più: a ogni sfida il pilota attento deve vincere
static int sfide(std::uint32_t primo, std::uint32_t quante) {
  for (std::uint32_t i = 0; i < quante; ++i) {
    const std::uint32_t seme = static_cast<std::uint32_t>((primo + static_cast<std::uint64_t>(i) * 7919) % 1000000);
    std::uint32_t x = seme + 1, h = 2166136261u;
    const auto dado = [&](std::uint32_t k) { x = x * 1664525u + 1013904223u; return static_cast<int>((x >> 16) % k); };
    const int giro = static_cast<int>(i % 6), mira = 60 + dado(260), pigro = 1 + dado(12), frena = dado(4) ? 9999 : dado(260);
    Sfida f(seme, giro);
    const auto segna = [&] { for (const char k : impronta(f)) h = (h ^ static_cast<unsigned char>(k)) * 16777619u; };
    segna();
    int sterzo = 0, passi = 0;
    for (; f.stato().dopo < 34; ++passi) {
      if (passi % pigro == 0) { const double e = mira - f.stato().x - 2 * f.stato().spinta; sterzo = (e > 0) - (e < 0); }
      f.passo(sterzo, passi >= frena);
      segna();
    }
    Sfida g(seme, giro);
    while (!g.stato().esito) { const double e = 190 - g.stato().x - 2 * g.stato().spinta; g.passo((e > 0) - (e < 0), false); }
    if (g.stato().esito != 1) { std::fprintf(stderr, "sfida impossibile, seme %u giro %d\n", seme, giro); return 1; }
    std::printf("%u %x %d %d\n", seme, h, passi, f.stato().esito);
  }
  return 0;
}

// Duelli più o meno accorti, con mosse impossibili in mezzo. In più: chi risponde sempre bene deve vincere
static int lame(std::uint32_t primo, std::uint32_t quanti) {
  for (std::uint32_t i = 0; i < quanti; ++i) {
    const std::uint32_t seme = static_cast<std::uint32_t>((primo + static_cast<std::uint64_t>(i) * 7919) % 1000000);
    std::uint32_t x = seme + 1, h = 2166136261u;
    const auto dado = [&](std::uint32_t k) { x = x * 1664525u + 1013904223u; return static_cast<int>((x >> 16) % k); };
    const bool ice = i % 2 == 0;
    Lame l(seme, ice);
    const auto segna = [&](const std::string& t) { for (const char k : t) h = (h ^ static_cast<unsigned char>(k)) * 16777619u; };
    segna(impronta(l));
    for (const int accorto = dado(101); !l.stato().esito;) {
      const int m = dado(100) < accorto ? l.consiglio() : dado(9) - 1;
      const auto q = l.scambia(m);
      std::string o = q ? "" : "no";
      if (q) for (const int k : {q->mia, q->sua, q->persi, q->dati, static_cast<int>(q->difesa), static_cast<int>(q->fermato), q->contatto}) o += std::to_string(k) + ",";
      segna(o + impronta(l));
    }
    Lame r(seme, ice), g(seme, ice);
    if (!r.ripeti(l.registro()) || impronta(r) != impronta(l)) { std::fprintf(stderr, "ripresa del duello diversa, seme %u\n", seme); return 1; }
    while (!g.stato().esito) g.scambia(g.consiglio());
    if (g.stato().esito != 1) { std::fprintf(stderr, "duello impossibile, seme %u\n", seme); return 1; }
    std::printf("%u %x %d %d\n", seme, h, l.stato().scambi, l.stato().esito);
  }
  return 0;
}

// Incendi domati più o meno bene, con ordini impossibili in mezzo. In più: conta quante volte vince il pompiere prudente
static int incendi(std::uint32_t primo, std::uint32_t quanti) {
  std::array<int, 9> vinti{}, provati{};
  for (std::uint32_t i = 0; i < quanti; ++i) {
    const std::uint32_t seme = static_cast<std::uint32_t>((primo + static_cast<std::uint64_t>(i) * 7919) % 1000000);
    std::uint32_t x = seme + 1, h = 2166136261u;
    const auto dado = [&](std::uint32_t k) { x = x * 1664525u + 1013904223u; return static_cast<int>((x >> 16) % k); };
    const int focolai = 1 + static_cast<int>(i % 8), accorto = dado(101);
    const int pianta = static_cast<int>(i / 8 % 4);
    const bool isolata = i / 32 % 2;
    Incendio q(seme, focolai, pianta, isolata);
    const auto segna = [&](const std::string& t) { for (const char k : t) h = (h ^ static_cast<unsigned char>(k)) * 16777619u; };
    segna(impronta(q));
    while (!q.stato().esito && q.stato().tempo < 3000) {
      int tipo = dado(7), a = 0, b = 0;
      if (tipo == Ordine::zona) a = dado(10) - 1;
      if (tipo == Ordine::libero) { const int z = dado(8); a = q.pianta().x[static_cast<std::size_t>(z)] + dado(19) - 9; b = q.pianta().y[static_cast<std::size_t>(z)] + 64 + dado(19) - 9; }
      if (dado(100) < accorto) { const Ordine o = q.consiglio(); tipo = o.tipo; a = o.a; b = 0; }
      segna(q.ordina(tipo, a, b) ? "s" : "n");
      for (int k = dado(8); k--;) { q.passo(); segna(impronta(q)); }
    }
    Incendio r(seme, focolai, pianta, isolata), g(seme, focolai, pianta, isolata);
    if (!r.ripeti(q.registro(), q.stato().tempo) || impronta(r) != impronta(q)) { std::fprintf(stderr, "ripresa dell'incendio diversa, seme %u\n", seme); return 1; }
    while (!g.stato().esito) { const Ordine o = g.consiglio(); g.ordina(o.tipo, o.a, o.b); if (o.tipo != Ordine::attrezzo) for (int k = 0; k < Incendio::TURNO; ++k) g.passo(); }
    ++provati[static_cast<std::size_t>(focolai)]; vinti[static_cast<std::size_t>(focolai)] += g.stato().esito == 1;
    std::printf("%u %x %d %d\n", seme, h, q.stato().tempo, q.stato().esito);
  }
  for (std::size_t k = 1; k < 9; ++k) std::fprintf(stderr, "%zu focolai: %d/%d  ", k, vinti[k], provati[k]);
  std::fputs("\n", stderr);
  return 0;
}

// Ricognizioni più o meno accorte, con mosse impossibili in mezzo. In più: chi segue la rotta migliore torna sempre, con due unità di scorta
static int voli(const Terra& terra, std::uint32_t primo, std::uint32_t quanti) {
  for (std::uint32_t i = 0; i < quanti; ++i) {
    const std::uint32_t seme = static_cast<std::uint32_t>((primo + static_cast<std::uint64_t>(i) * 7919) % 1000000);
    std::uint32_t x = seme + 1, h = 2166136261u;
    const auto dado = [&](std::uint32_t k) { x = x * 1664525u + 1013904223u; return static_cast<int>((x >> 16) % k); };
    const int capitolo = static_cast<int>(i % 3), accorto = 40 + dado(61);
    const bool libero = i % 7 == 0;
    Volo f(terra, seme, capitolo, libero);
    const auto segna = [&](const std::string& t) { for (const char k : t) h = (h ^ static_cast<unsigned char>(k)) * 16777619u; };
    for (int p = 0; p < VN; ++p) h = (h ^ static_cast<std::uint32_t>(f.disegno(p))) * 16777619u;
    segna(impronta(f));
    for (int giri = 0; giri < 120 && !f.stato().esito; ++giri) {
      const int v = dado(100) < accorto ? f.consiglio(f.meta()) : dado(5);
      segna(f.vola(v) ? "s" : "n");
      segna(impronta(f));
    }
    Volo r(terra, seme, capitolo, libero), g(terra, seme, capitolo);
    if (!r.ripeti(f.registro()) || impronta(r) != impronta(f)) { std::fprintf(stderr, "ripresa del volo diversa, seme %u\n", seme); return 1; }
    const auto rotta = g.rotta(g.meta());
    if (rotta.empty() || rotta.back() != g.meta()) return 1;
    while (!g.stato().esito) g.vola(g.consiglio(g.meta()));
    if (g.stato().esito != 1 || g.stato().serbatoio != 2) { std::fprintf(stderr, "volo impossibile, seme %u\n", seme); return 1; }
    std::printf("%u %x %zu %d\n", seme, h, f.registro().size(), f.stato().esito);
  }
  return 0;
}

// Battaglie con ordini a caso o consigliati. In più: quanti carri salva chi gioca al meglio, secondo i jet e la tempesta
static int fronti(std::uint32_t primo, std::uint32_t quanti) {
  std::array<std::array<int, 4>, 4> conti{};
  for (std::uint32_t i = 0; i < quanti; ++i) {
    const std::uint32_t seme = static_cast<std::uint32_t>((primo + static_cast<std::uint64_t>(i) * 7919) % 1000000);
    std::uint32_t x = seme + 1, h = 2166136261u;
    const auto dado = [&](std::uint32_t k) { x = x * 1664525u + 1013904223u; return static_cast<int>((x >> 16) % k); };
    const int zona = static_cast<int>(i % 3), jet = 2 + static_cast<int>(i / 3 % 2);
    const bool tempesta = i / 6 % 2, accorto = dado(2);
    Fronte f(seme, zona, tempesta, jet);
    const auto segna = [&](const std::string& t) { for (const char k : t) h = (h ^ static_cast<unsigned char>(k)) * 16777619u; };
    for (const auto& o : f.stato().ondate) for (const int k : o) h = (h ^ static_cast<std::uint32_t>(k)) * 16777619u;
    segna(impronta(f));
    while (!f.stato().esito) {
      int o = dado(8) - 1;
      if (accorto) { for (int k = 0; k < 6; ++k) if (f.posso(k) && f.stato().linee[static_cast<std::size_t>(k % 3)][0] == 1) { o = k; break; } }
      segna(f.ordina(o) ? "s" : "n");
      segna(impronta(f));
    }
    Fronte r(seme, zona, tempesta, jet), g(seme, zona, tempesta, jet);
    if (!r.ripeti(f.registro()) || impronta(r) != impronta(f)) { std::fprintf(stderr, "ripresa del fronte diversa, seme %u\n", seme); return 1; }
    const int meglio = g.salvabili();
    while (!g.stato().esito) if (!g.ordina(g.consiglio())) return 1;
    if (g.stato().esito != 83 - meglio) { std::fprintf(stderr, "consiglio sbagliato, seme %u\n", seme); return 1; }
    ++conti[i / 3 % 4][static_cast<std::size_t>(meglio)];
    std::printf("%u %x %zu %d\n", seme, h, f.registro().size(), f.stato().esito);
  }
  for (std::size_t k = 0; k < 4; ++k) std::fprintf(stderr, "%d jet%s: %d/%d/%d/%d carri salvi 3/2/1/0\n", static_cast<int>(2 + k % 2), k / 2 ? " tempesta" : "", conti[k][3], conti[k][2], conti[k][1], conti[k][0]);
  return 0;
}

// Soccorsi più o meno accorti con le regole del prototipo. In più: da ogni partenza si torna a casa, con ognuno dei cinque contatti
static int soccorsi(std::uint32_t primo, std::uint32_t quanti) {
  std::array<std::array<int, 4>, 6> conti{};
  for (std::uint32_t i = 0; i < quanti; ++i) {
    const std::uint32_t seme = static_cast<std::uint32_t>((primo + static_cast<std::uint64_t>(i) * 7919) % 1000000);
    std::uint32_t x = seme + 1, h = 2166136261u;
    const auto dado = [&](std::uint32_t k) { x = x * 1664525u + 1013904223u; return static_cast<int>((x >> 16) % k); };
    const int zona = static_cast<int>(i % 3);
    Soccorso f(seme, zona);
    const int accorto = dado(101);
    const auto segna = [&](const std::string& t) { for (const char k : t) h = (h ^ static_cast<unsigned char>(k)) * 16777619u; };
    segna(impronta(f));
    while (!f.stato().esito) {
      int o = dado(6) - 1;
      if (dado(100) < accorto) {
        const Stato_soccorso& s = f.stato();
        const Posto t = s.insieme ? s.base : s.amico;
        const int a = t.x - s.doc.x, b = t.y - s.doc.y;
        o = !s.dura && s.razzi && !dado(8) ? 4 : a && (!b || dado(2)) ? (a > 0 ? 1 : 3) : b > 0 ? 2 : 0;
      }
      segna(f.ordina(o) ? "s" : "n");
      segna(impronta(f));
    }
    for (int chi = -1; chi < 5; ++chi) {
      if (i % 13 != 0 || chi != static_cast<int>(i / 13 % 6) - 1) continue;       // cercare la via costa: una partita ogni tredici, un contatto a turno
      Soccorso g(seme, zona, chi), r(seme, zona, chi);
      const auto v = g.piano();
      if (!g.ripeti(v) || g.stato().esito != 100) { ++conti[static_cast<std::size_t>(chi + 1)][0]; continue; }
      if (!r.ripeti(g.registro()) || impronta(r) != impronta(g)) return 1;
      ++conti[static_cast<std::size_t>(chi + 1)][static_cast<std::size_t>(g.stato().salute)];
    }
    std::printf("%u %x %zu %d\n", seme, h, f.registro().size(), f.stato().esito);
  }
  for (std::size_t k = 0; k < 6; ++k) std::fprintf(stderr, "contatto %d: si torna con salute 3/2/1: %d/%d/%d, nessuna via %d\n", static_cast<int>(k) - 1, conti[k][3], conti[k][2], conti[k][1], conti[k][0]);
  return 0;
}

// Partite guidate: il giorno 9 si salva Elmer, poi si ritirano le taniche e si accendono i generatori; metà delle chiamate si rifiuta
static int riserve(const Orari& orari, std::uint32_t primo, std::uint32_t quanti) {
  for (std::uint32_t i = 0; i < quanti; ++i) {
    const auto seme = static_cast<std::uint32_t>((primo + static_cast<std::uint64_t>(i) * 7919) % 1000000);
    Campagna c(orari, seme, i % 2 ? 1023u : 511u);
    std::uint32_t x = seme + 1, h = 2166136261u;
    const auto dado = [&](std::uint32_t k) { x = x * 1664525u + 1013904223u; return (x >> 16) % k; };
    const auto segna = [&] { for (const char k : impronta(c)) h = (h ^ static_cast<unsigned char>(k)) * 16777619u; };
    const auto& s = c.stato();
    const Contea& k = s.contea;
    segna();
    while (s.fase != Fase::conclusa) {
      const auto o = c.scelte(), v = c.azioni();
      const auto c_e = [](const std::vector<int>& q, int id) { return std::find(q.begin(), q.end(), id) != q.end(); };
      int id = -1;
      if (c.filo_aperto() && !c.ricoverato() && dado(2)) id = RIAGGANCIA;
      else if (c.interruzione() && dado(2)) id = SPEGNI;
      else if (c_e(v, SALVA_ELMER)) id = SALVA_ELMER;
      else if (c_e(v, TANICA)) id = TANICA;
      else if (!v.empty()) {
        for (int g = GENERATORE; g < GENERATORE + 3; ++g) if (c_e(v, g) && dado(2)) id = g;
        const int giorno = s.giorno;
        const int meta = giorno == 8 && !k.elmer ? 18 : (giorno == 9 || giorno == 10 || giorno == 11 || giorno == 13) && k.elmer && !c_e(k.ritiri, giorno + 1) ? 31 : k.taniche && dado(2) ? LUOGO_DISTRETTO[dado(3)] : 0;
        if (id < 0 && meta && s.luogo != meta && c_e(v, VAI + meta)) id = VAI + meta;
        if (id < 0 && meta == 31 && s.luogo == 31 && c_e(v, ASPETTA_ORA)) id = ASPETTA_ORA;
      }
      if (id < 0) id = c_e(o, ASPETTA) ? int{ASPETTA} : o[dado(static_cast<std::uint32_t>(o.size()))];
      if (!c.scegli(id)) { std::fprintf(stderr, "mossa %d rifiutata, seme %u\n", id, seme); return 1; }
      segna();
    }
    std::printf("%u %x %zu %zu/%d\n", seme, h, s.registro.size(), k.ritiri.size(), k.taniche);
  }
  return 0;
}

// Una persona al giorno: ascolto, aiuto, segreti, biglietti, tradimenti; poi nastri e chiamate
static int paese(const Orari& orari, std::uint32_t primo, std::uint32_t quanti) {
  for (std::uint32_t i = 0; i < quanti; ++i) {
    const auto seme = static_cast<std::uint32_t>((primo + static_cast<std::uint64_t>(i) * 7919) % 1000000);
    Campagna c(orari, seme, 16383u);
    std::uint32_t x = seme + 1, h = 2166136261u;
    const auto dado = [&](std::size_t k) { x = x * 1664525u + 1013904223u; return static_cast<std::size_t>((x >> 16) % k); };
    const auto segna = [&] { for (const char k : impronta(c)) h = (h ^ static_cast<unsigned char>(k)) * 16777619u; };
    const auto& s = c.stato();
    const auto c_e = [](const std::vector<int>& q, int id) { return std::find(q.begin(), q.end(), id) != q.end(); };
    const auto primo_che = [&](auto f) { for (int k = 0; k < ABITANTI; ++k) if (f(s.gente[static_cast<std::size_t>(k)])) return k; return -1; };
    segna();
    int chi = static_cast<int>((seme + i) % 38), fatti = 0;
    while (s.fase != Fase::conclusa) {
      const auto o = c.scelte(), v = c.azioni();
      auto q = c.gesti();
      if (dado(6)) q.erase(std::remove_if(q.begin(), q.end(), [](int k) { return k == DA_RAGIONE || k == DA_RAGIONE + 1 || k == AL_RADAR || k == AL_RADAR + 1; }), q.end());      // di solito si cerca la prova prima di dare ragione a qualcuno
      std::vector<int> persone;
      for (const int k : q) if (k >= ASCOLTA) persone.push_back(k);
      int id = -1;
      if (c.filo_aperto() && !c.ricoverato() && dado(2)) id = RIAGGANCIA;
      else if (c.interruzione() && !c.ricoverato() && dado(2)) id = SPEGNI;
      else if (!persone.empty() && dado(8)) { id = persone[dado(persone.size())]; ++fatti; }
      else if (!q.empty() && dado(3)) id = q[dado(q.size())];
      else if (!v.empty() && dado(6)) {
        const int a = primo_che([](const Abitante& r) { return r.confidato >= 0 && r.mantenuto < 0 && !r.tradito; });
        const int b = primo_che([&](const Abitante& r) { return r.scritto >= 0 && !r.tradito && r.consegnato < 0 && s.giorno <= r.scritto + 2; });
        if (dado(4) == 0) chi = static_cast<int>(dado(38));
        const Nastro& f = s.nastri.back();
        const auto e = std::find_if(s.nastri.begin(), s.nastri.end(), [](const Nastro& n) { return n.eco.giorno >= 0 && n.eco.esito == Esito::perso && !n.eco.pronto; });
        int meta = 0;
        if (e != s.nastri.end() && dado(2)) meta = e->eco.luogo;
        else if (!f.modo && !f.prova && dado(2)) meta = f.luogo;
        else meta = c.dove_abitante(a >= 0 && dado(2) ? profilo(a).rivale : b >= 0 && dado(3) ? profilo(b).rivale : chi);
        if (meta && meta != s.luogo && c_e(v, VAI + meta)) id = VAI + meta;
        else if (c_e(v, ASPETTA_POCO) && dado(2)) id = ASPETTA_POCO;
      }
      if (id < 0) id = c_e(o, ASPETTA) ? int{ASPETTA} : o[dado(o.size())];
      if (!c.scegli(id)) { std::fprintf(stderr, "mossa %d rifiutata, seme %u\n", id, seme); return 1; }
      segna();
    }
    const auto conta = [&](auto f) { return static_cast<int>(std::count_if(s.gente.begin(), s.gente.end(), f)); };
    std::printf("%u %x %zu %d %d/%d/%d/%d %d\n", seme, h, s.registro.size(), fatti, conta([](const Abitante& r) { return r.mantenuto >= 0; }), conta([](const Abitante& r) { return r.tradito; }),
                conta([](const Abitante& r) { return r.consegnato >= 0; }), conta([](const Abitante& r) { return r.finito >= 0; }), static_cast<int>(std::count_if(s.nastri.begin(), s.nastri.end(), [](const Nastro& f) { return f.giusta; })));
  }
  return 0;
}

// Il giro del cronista: incendi, luoghi delle piste, fonti di una notizia, riscontri, radio
static int voci(const Orari& orari, std::uint32_t primo, std::uint32_t quanti) {
  for (std::uint32_t i = 0; i < quanti; ++i) {
    const auto seme = static_cast<std::uint32_t>((primo + static_cast<std::uint64_t>(i) * 7919) % 1000000);
    Campagna c(orari, seme, 131071u);
    std::uint32_t x = seme + 1, h = 2166136261u;
    const auto dado = [&](std::size_t k) { x = x * 1664525u + 1013904223u; return static_cast<std::size_t>((x >> 16) % k); };
    const auto segna = [&] { for (const char k : impronta(c)) h = (h ^ static_cast<unsigned char>(k)) * 16777619u; };
    const auto& s = c.stato();
    const auto c_e = [](const std::vector<int>& q, int id) { return std::find(q.begin(), q.end(), id) != q.end(); };
    const auto solo = [](const std::vector<int>& q, auto f) { std::vector<int> w; std::copy_if(q.begin(), q.end(), std::back_inserter(w), f); return w; };
    segna();
    while (s.fase != Fase::conclusa) {
      const auto o = c.scelte(), v = c.azioni(), q = c.gesti();
      const auto roghi = solo(q, [](int k) { return k >= ROGO_SPENTO && k <= ISOLA; }), dette = solo(q, [](int k) { return k >= RISCUOTI; }), aiuti = solo(q, [](int k) { return k >= ASCOLTA && k < ROGO_SPENTO; });
      int id = -1;
      if (c.filo_aperto() && !c.ricoverato() && dado(3)) id = RIAGGANCIA;
      else if (c.interruzione() && !c.ricoverato() && dado(3)) id = SPEGNI;
      else if (!roghi.empty() && dado(2)) id = roghi[dado(roghi.size())];
      else if (!dette.empty() && dado(4)) {
        const auto forti = solo(dette, [](int k) { return k < VOCE || (k - VOCE) % 100 >= CHIARISCI; });
        id = !forti.empty() && dado(4) ? forti[dado(forti.size())] : dette[dado(dette.size())];
      } else if (!aiuti.empty() && dado(3)) id = aiuti[dado(aiuti.size())];
      else if (!v.empty() && dado(7)) {
        int k = static_cast<int>(s.notizie.size()) - 1;
        while (k >= 0 && !(s.notizie[static_cast<std::size_t>(k)].trasmessa < 0 && s.giorno - s.notizie[static_cast<std::size_t>(k)].giorno < 4)) --k;
        const auto sa = [&](int j, bool storta) { const auto& w = s.gente[static_cast<std::size_t>(j)].voci; return std::any_of(w.begin(), w.end(), [&](const Versione& n) { return n.notizia == k && (!storta || (n.modo && !n.certa)); }); };
        int meta = 0;
        if (c.rogo() && dado(3)) meta = sale()[static_cast<std::size_t>(c.rogo()->sala)].luogo;
        else if (k >= 0 && dado(5)) {
          const Notizia& f = s.notizie[static_cast<std::size_t>(k)];
          int j = 0;
          if (f.verificata >= 0) { if (dado(2)) meta = 28; else { while (j < ABITANTI && !sa(j, true)) ++j; meta = c.dove_abitante(j % ABITANTI); } }
          else if (dado(2)) meta = f.luogo;
          else { j = ABITANTI - 1; while (!sa(j, false)) --j; meta = c.dove_abitante(j); }
        } else { const auto j = dado(38); meta = dado(2) ? s.gente[j].trama.indizio : c.dove_abitante(static_cast<int>(dado(38))); }
        if (meta && meta != s.luogo && c_e(v, VAI + meta)) id = VAI + meta;
        else if (c_e(v, ASPETTA_POCO) && dado(2)) id = ASPETTA_POCO;
      }
      if (id < 0) id = c_e(o, ASPETTA) ? int{ASPETTA} : o[dado(o.size())];
      if (!c.scegli(id)) { std::fprintf(stderr, "mossa %d rifiutata, seme %u\n", id, seme); return 1; }
      segna();
    }
    const auto r = Campagna::riprendi(orari, seme, s.registro, c.episodi());
    if (!r || impronta(*r) != impronta(c)) { std::fprintf(stderr, "ripresa diversa, seme %u\n", seme); return 1; }
    const auto e = [&](int k) { return static_cast<int>(std::count_if(s.roghi.begin(), s.roghi.end(), [&](const Rogo& a) { return a.esito == k; })); };
    const auto t = [&](Trama::Fine k) { return static_cast<int>(std::count_if(s.gente.begin(), s.gente.end(), [&](const Abitante& a) { return a.trama.esito == k; })); };
    const auto m = [&](Cosa k) { int w = 0; for (const Abitante& a : s.gente) for (const Memoria& d : a.diario) w += d.cosa == k; return w; };
    const auto f = [&](auto k) { return static_cast<int>(std::count_if(s.notizie.begin(), s.notizie.end(), k)); };
    std::printf("%u %x %zu %d/%d/%d %d/%d/%d %zu %d %d %d %d %d %d %d %d\n", seme, h, s.registro.size(), t(Trama::patto), t(Trama::rottura), t(Trama::mancata), e(Rogo::salvo), e(Rogo::perso), e(Rogo::domato), s.notizie.size(),
                f([](const Notizia& w) { return w.verificata >= 0; }), f([](const Notizia& w) { return w.trasmessa >= 0; }), m(Cosa::fonte), m(Cosa::chiarito), m(Cosa::ripensa), m(Cosa::ricambia), m(Cosa::invidia), m(Cosa::staffetta));
  }
  return 0;
}

// Sere in casa d'altri, poi le carte: la foto e la lettera alla Star, l'oggetto sul posto, l'alibi, la consegna; e le tre inchieste sulle scorte
static int visite(const Orari& orari, std::uint32_t primo, std::uint32_t quanti) {
  for (std::uint32_t i = 0; i < quanti; ++i) {
    const auto seme = static_cast<std::uint32_t>((primo + static_cast<std::uint64_t>(i) * 7919) % 1000000);
    Campagna c(orari, seme, 1048575u);
    std::uint32_t x = seme + 1, h = 2166136261u;
    const auto dado = [&](std::size_t k) { x = x * 1664525u + 1013904223u; return static_cast<std::size_t>((x >> 16) % k); };
    const auto segna = [&] { for (const char k : impronta(c)) h = (h ^ static_cast<unsigned char>(k)) * 16777619u; };
    const auto& s = c.stato();
    const auto c_e = [](const std::vector<int>& q, int id) { return std::find(q.begin(), q.end(), id) != q.end(); };
    const auto solo = [](const std::vector<int>& q, auto f) { std::vector<int> w; std::copy_if(q.begin(), q.end(), std::back_inserter(w), f); return w; };
    const auto primo_che = [&](auto f) { for (int k = 0; k < ABITANTI; ++k) if (f(s.gente[static_cast<std::size_t>(k)])) return k; return -1; };
    std::array<int, 30> usi{};
    segna();
    int chi = static_cast<int>(dado(38));
    while (s.fase != Fase::conclusa) {
      const auto o = c.scelte(), v = c.azioni(), q = c.gesti();
      const auto carte = solo(q, [](int k) { return k >= FASCICOLO; }), inviti = solo(q, [](int k) { return k >= INVITA && k < INVITA + ABITANTI; }), aiuti = solo(q, [](int k) { return k >= ASCOLTA && k < ROGO_SPENTO; });
      int id = -1;
      if (s.visita) id = !q.empty() && dado(8) ? q[dado(q.size())] : int{SALUTA};
      else if (c.filo_aperto() && !c.ricoverato() && dado(4)) id = RIAGGANCIA;
      else if (c.interruzione() && !c.ricoverato() && dado(4)) id = SPEGNI;
      else if (!inviti.empty() && dado(4)) id = inviti[dado(inviti.size())];
      else if (!carte.empty() && dado(6)) id = carte[dado(carte.size())];
      else if (!aiuti.empty() && dado(3)) id = aiuti[dado(aiuti.size())];
      else if (!q.empty() && dado(8) == 0) id = q[dado(q.size())];
      else if (!v.empty() && dado(9)) {
        const auto f = std::find_if(s.ombre.begin(), s.ombre.end(), [](const Ombra& w) { return !w.chiusa; });
        const int j = primo_che([](const Abitante& r) { return r.fascicolo.aperto && !r.fascicolo.chiuso; });
        if (dado(4) == 0) chi = static_cast<int>(dado(38));
        int meta = 0;
        if (f != s.ombre.end() && dado(2)) meta = !f->registro_da ? f->luogo : !f->copia_da ? 33 : dado(2) ? 33 : c.dove_abitante(dado(2) ? f->testimone : f->accusato);
        else if (j >= 0 && dado(5)) {
          const Abitante& r = s.gente[static_cast<std::size_t>(j)];
          const Fascicolo& w = r.fascicolo;
          meta = !w.foto ? 33 : !w.lettera ? (dado(2) ? 33 : c.dove_abitante(r.trama.compagno)) : !w.preso ? r.trama.indizio : std::array{26, c.dove_abitante(j), c.dove_abitante(r.trama.compagno)}[dado(3)];
        } else if (!s.invito && dado(3)) {
          const int k = primo_che([](const Abitante& r) { return r.confidenza > 0 && r.casa.giorno < 0 && !r.tradito; });
          meta = c.dove_abitante(k < 0 ? chi : k);
        } else meta = c.dove_abitante(chi);
        if (meta && meta != s.luogo && c_e(v, VAI + meta)) id = VAI + meta;
        else if (c_e(v, ASPETTA_POCO) && dado(2)) id = ASPETTA_POCO;
      }
      if (id < 0) id = c_e(o, ASPETTA) ? int{ASPETTA} : o[dado(o.size())];
      if (id >= FASCICOLO) ++usi[static_cast<std::size_t>((id < INCHIESTA ? 0 : 20) + id % 10)];
      if (!c.scegli(id)) { std::fprintf(stderr, "mossa %d rifiutata, seme %u\n", id, seme); return 1; }
      segna();
    }
    const auto r = Campagna::riprendi(orari, seme, s.registro, c.episodi());
    if (!r || impronta(*r) != impronta(c)) { std::fprintf(stderr, "ripresa diversa, seme %u\n", seme); return 1; }
    const auto m = [&](Cosa k) { int w = 0; for (const Abitante& a : s.gente) for (const Memoria& d : a.diario) w += d.cosa == k; return w; };
    std::printf("%u %x %zu %d/%d/%d/%d/%d/%d ", seme, h, s.registro.size(), m(Cosa::serata), m(Cosa::disdetta), m(Cosa::ospite), m(Cosa::telefonata), m(Cosa::appuntamento), m(Cosa::gelo));
    for (const int k : {0, 1, 2, 3, 4, 5, 6, 7, 8, 20, 21, 22, 23, 24}) std::printf(k ? "/%d" : "%d", usi[static_cast<std::size_t>(k)]);
    std::putchar(' ');
    for (const Ombra& f : s.ombre) std::printf("%d%s", f.chiusa, f.chiusa && f.chiusa_da >= 0 ? "a" : "");
    std::putchar('\n');
  }
  return 0;
}

// Chi resta e chi esce: ricerche dopo gli incendi, ricordi, colloqui, seconde visite e notti fra le finestre
static int notti(const Orari& orari, std::uint32_t primo, std::uint32_t quanti) {
  for (std::uint32_t i = 0; i < quanti; ++i) {
    const auto seme = static_cast<std::uint32_t>((primo + static_cast<std::uint64_t>(i) * 7919) % 1000000);      // con i semi dispari il Doc non cerca nessuno
    Campagna c(orari, seme, 8388607u);
    std::uint32_t x = seme + 1, h = 2166136261u;
    const auto dado = [&](std::size_t k) { x = x * 1664525u + 1013904223u; return static_cast<std::size_t>((x >> 16) % k); };
    const auto segna = [&] { for (const char k : impronta(c)) h = (h ^ static_cast<unsigned char>(k)) * 16777619u; };
    const auto& s = c.stato();
    const auto c_e = [](const std::vector<int>& q, int id) { return std::find(q.begin(), q.end(), id) != q.end(); };
    const auto solo = [](const std::vector<int>& q, auto f) { std::vector<int> w; std::copy_if(q.begin(), q.end(), std::back_inserter(w), f); return w; };
    std::array<int, 6> usi{};
    std::array<int, 9> passi{};
    segna();
    int chi = static_cast<int>(dado(38));
    while (s.fase != Fase::conclusa) {
      const auto o = c.scelte(), v = c.azioni(), q = c.gesti();
      const auto lasciti = solo(q, [&](int k) { return k >= LASCITO && (seme % 2 == 0 || k % 10 > MANDA_SQUADRA); }), inviti = solo(q, [](int k) { return k >= INVITA && k < INVITA + ABITANTI; }), aiuti = solo(q, [](int k) { return k >= ASCOLTA && k < ROGO_SPENTO; });
      int id = -1;
      if (s.notte) {
        const auto forti = solo(o, [](int k) { return k >= CENTRALINO && k != FAI_IL_PIENO; }), altre = solo(o, [](int k) { return k != RIENTRA; });
        id = !forti.empty() && dado(5) ? forti[dado(forti.size())] : !altre.empty() && dado(9) ? altre[dado(altre.size())] : int{RIENTRA};
      } else if (s.visita) {
        const auto w = solo(q, [](int k) { return k < ESCI; });
        id = !s.uscita && dado(2) ? int{ESCI} : !w.empty() && dado(8) ? w[dado(w.size())] : int{SALUTA};
      }
      else if (c.filo_aperto() && !c.ricoverato() && dado(4)) id = RIAGGANCIA;
      else if (c.interruzione() && !c.ricoverato() && dado(4)) id = SPEGNI;
      else if (!lasciti.empty() && dado(3)) id = lasciti[dado(lasciti.size())];
      else if (!inviti.empty() && dado(3)) id = inviti[dado(inviti.size())];
      else if (c_e(q, ESCI) && !s.uscita && dado(3)) id = ESCI;
      else if (!aiuti.empty() && dado(3)) id = aiuti[dado(aiuti.size())];
      else if (!v.empty() && dado(9)) {
        const auto f = std::find_if(s.lasciti.begin(), s.lasciti.end(), [](const Lascito& w) { return w.stato != Lascito::lavora && !w.fine; });
        if (dado(4) == 0) chi = static_cast<int>(dado(38));
        int meta = 0;
        if (f != s.lasciti.end() && dado(4)) meta = f->stato == Lascito::disperso || f->preso < 0 ? f->casa : dado(2) ? 33 : c.dove_abitante(f->erede);
        else if (!s.invito && dado(2)) {
          const auto k = std::find_if(s.gente.begin(), s.gente.end(), [&](const Abitante& r) { return r.casa.giorno >= 0 && r.confidenza > 0 && !r.tradito && r.casa.giorno < s.giorno; });
          meta = c.dove_abitante(k == s.gente.end() ? chi : static_cast<int>(k - s.gente.begin()));
        } else meta = c.dove_abitante(chi);
        if (meta && meta != s.luogo && c_e(v, VAI + meta)) id = VAI + meta;
        else if (c_e(v, FRUGA) && dado(2)) id = FRUGA;
        else if (c_e(v, ASPETTA_POCO) && dado(2)) id = ASPETTA_POCO;
      }
      if (id < 0) id = c_e(o, ASPETTA) ? int{ASPETTA} : o[dado(o.size())];
      if (id >= LASCITO) ++usi[static_cast<std::size_t>(id % 10)];
      if (id > ESCI && id < 1840) ++passi[static_cast<std::size_t>(id < A_PIEDI ? 0 : id < ATTENDI ? 1 : id <= ORIGLIA ? id - 1808 : id == FAI_IL_PIENO ? 6 : id < CUSTODISCI ? 7 : 8)];
      if (!c.scegli(id)) { std::fprintf(stderr, "mossa %d rifiutata, seme %u\n", id, seme); return 1; }
      segna();
    }
    const auto r = Campagna::riprendi(orari, seme, s.registro, c.episodi());
    if (!r || impronta(*r) != impronta(c)) { std::fprintf(stderr, "ripresa diversa, seme %u\n", seme); return 1; }
    const auto m = [&](Cosa k) { int w = 0; for (const Abitante& a : s.gente) for (const Memoria& d : a.diario) w += d.cosa == k; return w; };
    std::printf("%u %x %zu ", seme, h, s.registro.size());
    for (const Lascito& f : s.lasciti) std::printf("%d", static_cast<int>(f.stato));
    for (std::size_t k = 0; k < usi.size(); ++k) std::printf(k ? "/%d" : " %d", usi[k]);
    std::printf(" %zu", s.notti.size());
    for (std::size_t k = 0; k < passi.size(); ++k) std::printf(k ? "/%d" : " %d", passi[k]);
    std::printf(" %d/%d/%d/%d/%d/%d/%d\n", m(Cosa::rinvio), m(Cosa::rinuncia), m(Cosa::seduto), m(Cosa::sorpreso), m(Cosa::rivelato), m(Cosa::rancore), m(Cosa::ripreso));
  }
  return 0;
}

// La figlia di Nettuno: partite a caso che agli appuntamenti con Billy Bob e Jackie ci vanno quasi sempre
static int nettuno(const Orari& orari, std::uint32_t primo, std::uint32_t quanti) {
  for (std::uint32_t i = 0; i < quanti; ++i) {
    const auto seme = static_cast<std::uint32_t>((primo + static_cast<std::uint64_t>(i) * 7919) % 1000000);
    Campagna c(orari, seme, 8388607u | NETTUNO);
    std::uint32_t x = seme + 1, h = 2166136261u;
    const auto dado = [&](std::size_t k) { x = x * 1664525u + 1013904223u; return static_cast<std::size_t>((x >> 16) % k); };
    const auto segna = [&] { for (const char k : impronta(c)) h = (h ^ static_cast<unsigned char>(k)) * 16777619u; };
    const auto& s = c.stato();
    segna();
    while (s.fase != Fase::conclusa) {
      if (dado(6) == 0) {                                           // spesso impossibile: deve essere rifiutata allo stesso modo
        const int id = dado(2) ? 405 + static_cast<int>(dado(16)) : 658 + static_cast<int>(dado(12));
        h = (h ^ static_cast<std::uint32_t>(c.scegli(id))) * 16777619u;
        segna();
        if (s.fase == Fase::conclusa) break;
      }
      const auto o = c.scelte();
      std::vector<int> mosse, q;
      std::copy_if(o.begin(), o.end(), std::back_inserter(mosse), [](int k) { return k >= CHIAVE && k <= JACKIE_PARLA; });
      if (!s.visita && !s.notte) { q = c.azioni(); const auto g = c.gesti(); q.insert(q.end(), g.begin(), g.end()); }
      int id;
      if (!mosse.empty() && dado(4)) id = mosse[dado(mosse.size())];
      else if (std::find(q.begin(), q.end(), CHIEDI_JACKIE) != q.end() && dado(3)) id = CHIEDI_JACKIE;
      else if (!q.empty() && dado(5)) id = q[dado(q.size())];
      else id = o[dado(o.size())];
      if (!c.scegli(id)) { std::fprintf(stderr, "mossa %d rifiutata, seme %u\n", id, seme); return 1; }
      segna();
    }
    const auto r = Campagna::riprendi(orari, seme, s.registro, c.episodi());
    if (!r || impronta(*r) != impronta(c)) { std::fprintf(stderr, "ripresa diversa, seme %u\n", seme); return 1; }
    std::printf("%u %x %zu %d/%d/%d/%d\n", seme, h, s.registro.size(), s.nettuno.via, s.nettuno.duello, s.nettuno.trovata, static_cast<int>(std::count(s.registro.begin(), s.registro.end(), int{CHIEDI_JACKIE})));
  }
  return 0;
}

int main(int n, char** v) {
  if (n < 3) { std::fputs("uso: banco PRIMO QUANTI [--tutto]\n", stderr); return 2; }
  const grafica::Archivio archivio(SEGNALE_DATI "/estratti/risorse.bin");
  const Orari& orari = archivio.orari();
  const auto primo = static_cast<std::uint32_t>(std::atoi(v[1])), quanti = static_cast<std::uint32_t>(std::atoi(v[2]));
  const bool tutto = n > 3 && !std::strcmp(v[3], "--tutto");
  if (n > 3 && !std::strcmp(v[3], "--lame")) return lame(primo, quanti);
  if (n > 3 && !std::strcmp(v[3], "--incendio")) return incendi(primo, quanti);
  if (n > 3 && !std::strcmp(v[3], "--fronte")) return fronti(primo, quanti);
  if (n > 3 && !std::strcmp(v[3], "--soccorso")) return soccorsi(primo, quanti);
  if (n > 3 && !std::strcmp(v[3], "--riserva")) return riserve(orari, primo, quanti);
  if (n > 3 && !std::strcmp(v[3], "--voci")) return voci(orari, primo, quanti);
  if (n > 3 && !std::strcmp(v[3], "--visite")) return visite(orari, primo, quanti);
  if (n > 3 && !std::strcmp(v[3], "--notti")) return notti(orari, primo, quanti);
  if (n > 3 && !std::strcmp(v[3], "--nettuno")) return nettuno(orari, primo, quanti);
  if (n > 3 && !std::strcmp(v[3], "--paese")) return paese(orari, primo, quanti);
  if (n > 3 && !std::strcmp(v[3], "--volo")) return voli(archivio.terra(), primo, quanti);
  if (n > 3 && !std::strcmp(v[3], "--sfida")) return sfide(primo, quanti);
  if (n > 3 && !std::strcmp(v[3], "--ospedale")) return ospedale(primo, quanti);
  if (n > 3 && !std::strcmp(v[3], "--discesa")) return discese(archivio.nidi(), primo, quanti);
  for (std::uint32_t i = 0; i < quanti; ++i) {
    const auto seme = static_cast<std::uint32_t>((primo + static_cast<std::uint64_t>(i) * 7919) % 1000000);
    Campagna c(orari, seme, std::array{0u, 1u, 3u, 7u, 15u, 31u, 63u, 127u, 255u, 511u, 1023u, 2047u, 4095u, 8191u, 16383u, 32767u, 65535u, 131071u, 262143u, 524287u, 1048575u, 2097151u, 4194303u, 8388607u}[i % 24]);     // anche senza episodi o con uno solo, come i salvataggi vecchi
    std::uint32_t x = seme + 1, h = 2166136261u;
    const auto dado = [&] { x = x * 1664525u + 1013904223u; return x >> 16; };
    const auto segna = [&] {
      const auto t = impronta(c);
      if (tutto) std::puts(t.c_str());
      for (const char k : t) h = (h ^ static_cast<unsigned char>(k)) * 16777619u;
    };
    const auto& s = c.stato();
    segna();
    while (s.fase != Fase::conclusa) {
      if (dado() % 4 == 0) {
        const int id = i % 24 > 20 && dado() % 4 == 0 ? (dado() % 2 ? LASCITO + static_cast<int>(dado() % 40) : GUARDA + static_cast<int>(dado() % 150)) : i % 24 <= 7 || dado() % 2 == 0 ? static_cast<int>(dado() % 115) : i % 24 > 18 && dado() % 2 ? (dado() % 2 ? FASCICOLO + static_cast<int>(dado() % 400) : INCHIESTA + static_cast<int>(dado() % 40))
                       : 500 + static_cast<int>(dado() % (i % 24 > 15 ? 3200 : i % 24 > 10 ? 700 : 145));
        h = (h ^ static_cast<std::uint32_t>(c.scegli(id))) * 16777619u;
        segna();
        if (s.fase == Fase::conclusa) break;
      }
      auto azioni = c.azioni();
      const auto gesti = c.gesti();
      azioni.insert(azioni.end(), gesti.begin(), gesti.end());
      if (!azioni.empty() && dado() % 8) {                          // si gira la valle: più spesso si agisce, ogni tanto si viaggia
        std::vector<int> opere;
        for (const int k : azioni) if (k >= LAVORA && k != ASPETTA_ORA) opere.push_back(k);
        const auto& da = !opere.empty() && dado() % 2 ? opere : azioni;
        const int mossa = da[dado() % da.size()];
        if (!c.scegli(mossa)) { std::fprintf(stderr, "azione %d rifiutata, seme %u\n", mossa, seme); return 1; }
        segna();
        continue;
      }
      const auto o = c.scelte();
      int id = o[dado() % o.size()];
      if (s.fase == Fase::finale && dado() % 2) id = 23 + static_cast<int>(dado() % 5);
      if (!c.scegli(id)) { std::fprintf(stderr, "scelta %d rifiutata, seme %u\n", id, seme); return 1; }
      segna();
    }
    // il registro da solo deve ricostruire la stessa partita
    const auto r = Campagna::riprendi(orari, seme, s.registro, c.episodi());
    if (!r || impronta(*r) != impronta(c)) { std::fprintf(stderr, "ripresa diversa, seme %u\n", seme); return 1; }
    std::printf("%u %x %zu %d%d\n", seme, h, s.registro.size(), c.finale(), c.segreto());
  }
}
