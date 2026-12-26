#pragma once
// Offline constexpr chord dictionary for IL CANTATORE (Flash only, 0 fixed RAM).
// Notation: Anglo-Saxon (C, C#, D, Eb, E, F, F#, G, Ab, A, Bb, B).
// Qualities (advanced level, NO expert): maj, m, 7, maj7, m7, dim, m7b5, 6, m6, 5.
// Instruments: Guitar (6 strings, E A D G B e) and Ukulele (4 strings, G C E A).
// Up to 4 real playable voicings per chord shape.

#include <cstdint>
#include <cstdio>
#include <cstring>

namespace chitarra {

constexpr int kRootCount = 12;
constexpr int kQualityCount = 10;
constexpr int kMaxVoicings = 4;

enum class Instrument : uint8_t { Guitar = 0, Ukulele = 1 };

enum class Quality : uint8_t {
  Maj = 0,
  Min = 1,
  Dom7 = 2,
  Maj7 = 3,
  Min7 = 4,
  Dim = 5,
  Min7b5 = 6,
  Six = 7,
  Min6 = 8,
  Five = 9,
};

struct GuitarVoicing {
  uint8_t baseFret;  // 1 = open position, >1 shown inline as e.g. "Bm 2f"
  int8_t frets[6];   // -1 = x (mute), 0 = o (open), 1..4 = relative fret within diagram window
  uint8_t barre;     // 0 = none, else packed (fretOffset << 4) | startString(0..5)
};

struct UkeVoicing {
  uint8_t baseFret;
  int8_t frets[4];   // -1 = x, 0 = o, 1..4 = relative fret
  uint8_t barre;
};

inline constexpr const char* kRootNamesSharp[kRootCount] = {
    "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
inline constexpr const char* kRootNamesDisplay[kRootCount] = {
    "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};

inline constexpr const char* kQualitySuffix[kQualityCount] = {
    "", "m", "7", "maj7", "m7", "dim", "m7b5", "6", "m6", "5"};

// Canonical root-relative semitone templates (0 = C) for constructing transposable moveable shapes.
// Common open shapes are hardcoded explicitly below for maximum playability!

// Helper to build a barred guitar voicing from an E-shape or A-shape root fret (0..11)
constexpr GuitarVoicing gE(uint8_t fret, int8_t f0, int8_t f1, int8_t f2, int8_t f3, int8_t f4, int8_t f5,
                           uint8_t barre = 0) {
  return GuitarVoicing{fret, {f0, f1, f2, f3, f4, f5}, barre};
}

constexpr UkeVoicing uV(uint8_t fret, int8_t f0, int8_t f1, int8_t f2, int8_t f3, uint8_t barre = 0) {
  return UkeVoicing{fret, {f0, f1, f2, f3}, barre};
}

// Lookup movable E-shape / A-shape base frets for guitar
// Open E string = root 4 (E); Open A string = root 9 (A); Open D string = root 2 (D).
constexpr uint8_t eShapeFret(int root) { return static_cast<uint8_t>((root - 4 + 12) % 12); }
constexpr uint8_t aShapeFret(int root) { return static_cast<uint8_t>((root - 9 + 12) % 12); }
constexpr uint8_t dShapeFret(int root) { return static_cast<uint8_t>((root - 2 + 12) % 12); }

// Guitar movable shape offsets (relative to barre fret 1 when baseFret > 0)
constexpr GuitarVoicing makeGuitarShape(int root, Quality q, int variant) {
  // Hand-crafted primary open chords for the most common guitar keys
  if (variant == 0) {
    switch (q) {
      case Quality::Maj:
        if (root == 0) return gE(1, -1, 3, 2, 0, 1, 0);          // C
        if (root == 2) return gE(1, -1, -1, 0, 2, 3, 2);         // D
        if (root == 4) return gE(1, 0, 2, 2, 1, 0, 0);           // E
        if (root == 5) return gE(1, 1, 3, 3, 2, 1, 1, 0x10);     // F
        if (root == 7) return gE(1, 3, 2, 0, 0, 0, 3);           // G
        if (root == 9) return gE(1, -1, 0, 2, 2, 2, 0);          // A
        if (root == 11) return gE(2, -1, 1, 3, 3, 3, 1, 0x11);   // B
        break;
      case Quality::Min:
        if (root == 2) return gE(1, -1, -1, 0, 2, 3, 1);         // Dm
        if (root == 4) return gE(1, 0, 2, 2, 0, 0, 0);           // Em
        if (root == 5) return gE(1, 1, 3, 3, 1, 1, 1, 0x10);     // Fm
        if (root == 9) return gE(1, -1, 0, 2, 2, 1, 0);          // Am
        if (root == 11) return gE(2, -1, 1, 3, 3, 2, 1, 0x11);   // Bm
        break;
      case Quality::Dom7:
        if (root == 0) return gE(1, -1, 3, 2, 3, 1, 0);          // C7
        if (root == 2) return gE(1, -1, -1, 0, 2, 1, 2);         // D7
        if (root == 4) return gE(1, 0, 2, 0, 1, 0, 0);           // E7
        if (root == 7) return gE(1, 3, 2, 0, 0, 0, 1);           // G7
        if (root == 9) return gE(1, -1, 0, 2, 0, 2, 0);          // A7
        if (root == 11) return gE(1, -1, 2, 1, 2, 0, 2);         // B7
        break;
      case Quality::Maj7:
        if (root == 0) return gE(1, -1, 3, 2, 0, 0, 0);          // Cmaj7
        if (root == 2) return gE(1, -1, -1, 0, 2, 2, 2);         // Dmaj7
        if (root == 5) return gE(1, -1, -1, 3, 2, 1, 0);         // Fmaj7
        if (root == 7) return gE(1, 3, 2, 0, 0, 0, 2);           // Gmaj7
        if (root == 9) return gE(1, -1, 0, 2, 1, 2, 0);          // Amaj7
        break;
      case Quality::Min7:
        if (root == 2) return gE(1, -1, -1, 0, 2, 1, 1);         // Dm7
        if (root == 4) return gE(1, 0, 2, 0, 0, 0, 0);           // Em7
        if (root == 9) return gE(1, -1, 0, 2, 0, 1, 0);          // Am7
        break;
      default:
        break;
    }
  }

  // Moveable E-shape (variant 0/1) & A-shape (variant 1/2) & high voicing (variant 2/3)
  const uint8_t ef = eShapeFret(root) == 0 ? 12 : eShapeFret(root);
  const uint8_t af = aShapeFret(root) == 0 ? 12 : aShapeFret(root);
  const uint8_t df = dShapeFret(root) == 0 ? 12 : dShapeFret(root);
  const bool useA = (variant % 2 == 1);
  const uint8_t bf = (variant >= 2) ? (useA ? static_cast<uint8_t>(df) : static_cast<uint8_t>(ef)) : (useA ? af : ef);
  const uint8_t safeBf = (bf > 12) ? 1 : bf;

  if (variant == 3 && !useA) {
    // 4th voicing shifted cleanly
    return gE(safeBf, -1, -1, 1, 3, 3, 1);
  }

  switch (q) {
    case Quality::Maj:
      return useA ? gE(af, -1, 1, 3, 3, 3, 1, 0x11) : gE(ef, 1, 3, 3, 2, 1, 1, 0x10);
    case Quality::Min:
      return useA ? gE(af, -1, 1, 3, 3, 2, 1, 0x11) : gE(ef, 1, 3, 3, 1, 1, 1, 0x10);
    case Quality::Dom7:
      return useA ? gE(af, -1, 1, 3, 1, 3, 1, 0x11) : gE(ef, 1, 3, 1, 2, 1, 1, 0x10);
    case Quality::Maj7:
      return useA ? gE(af, -1, 1, 3, 2, 3, 1, 0x11) : gE(ef, 1, -1, 2, 2, 1, -1);
    case Quality::Min7:
      return useA ? gE(af, -1, 1, 3, 1, 2, 1, 0x11) : gE(ef, 1, -1, 1, 1, 1, -1);
    case Quality::Dim:
      return useA ? gE(af, -1, 1, 2, 3, 2, -1) : gE(ef, 1, -1, 2, 3, 2, -1);
    case Quality::Min7b5:
      return useA ? gE(af, -1, 1, 2, 1, 2, -1) : gE(ef, 1, -1, 1, 1, 0, -1);
    case Quality::Six:
      return useA ? gE(af, -1, 1, 3, 3, 3, 3, 0x11) : gE(ef, 1, -1, 0, 2, 1, -1);
    case Quality::Min6:
      return useA ? gE(af, -1, 1, 3, 3, 2, 3, 0x11) : gE(ef, 1, -1, 0, 1, 1, -1);
    case Quality::Five:
      return useA ? gE(af, -1, 1, 3, 3, -1, -1) : gE(ef, 1, 3, 3, -1, -1, -1);
  }
  return gE(1, 0, 0, 0, 0, 0, 0);
}

// Ukulele (G C E A) voicings — primary open chords + moveable shapes across 4 variants.
constexpr UkeVoicing makeUkeShape(int root, Quality q, int variant) {
  if (variant == 0) {
    switch (q) {
      case Quality::Maj:
        if (root == 0) return uV(1, 0, 0, 0, 3);            // C
        if (root == 2) return uV(1, 2, 2, 2, 0);            // D
        if (root == 4) return uV(1, 4, 4, 4, 2);            // E
        if (root == 5) return uV(1, 2, 0, 1, 0);            // F
        if (root == 7) return uV(1, 0, 2, 3, 2);            // G
        if (root == 9) return uV(1, 2, 1, 0, 0);            // A
        if (root == 10) return uV(1, 3, 2, 1, 1, 0x12);     // Bb
        if (root == 11) return uV(2, 3, 2, 1, 1, 0x12);     // B
        break;
      case Quality::Min:
        if (root == 0) return uV(1, 0, 3, 3, 3);            // Cm
        if (root == 2) return uV(1, 2, 2, 1, 0);            // Dm
        if (root == 4) return uV(1, 0, 4, 3, 2);            // Em
        if (root == 5) return uV(1, 1, 0, 1, 3);            // Fm
        if (root == 7) return uV(1, 0, 2, 3, 1);            // Gm
        if (root == 9) return uV(1, 2, 0, 0, 0);            // Am
        if (root == 11) return uV(2, 3, 1, 1, 1, 0x11);     // Bm
        break;
      case Quality::Dom7:
        if (root == 0) return uV(1, 0, 0, 0, 1);            // C7
        if (root == 2) return uV(1, 2, 2, 2, 3);            // D7
        if (root == 4) return uV(1, 1, 2, 0, 2);            // E7
        if (root == 5) return uV(1, 2, 3, 1, 3);            // F7
        if (root == 7) return uV(1, 0, 2, 1, 2);            // G7
        if (root == 9) return uV(1, 0, 1, 0, 0);            // A7
        if (root == 11) return uV(2, 1, 2, 1, 1, 0x10);     // B7
        break;
      case Quality::Maj7:
        if (root == 0) return uV(1, 0, 0, 0, 2);            // Cmaj7
        if (root == 5) return uV(1, 2, 4, 1, 3);            // Fmaj7
        if (root == 7) return uV(1, 0, 2, 2, 2);            // Gmaj7
        if (root == 9) return uV(1, 1, 1, 0, 0);            // Amaj7
        break;
      case Quality::Min7:
        if (root == 2) return uV(1, 2, 2, 1, 3);            // Dm7
        if (root == 4) return uV(1, 0, 2, 0, 2);            // Em7
        if (root == 9) return uV(1, 0, 0, 0, 0);            // Am7
        break;
      default:
        break;
    }
  }

  // Moveable Bb-shape (root 10) / F-shape (root 5) / D-shape (root 2) across variants
  const uint8_t bf = static_cast<uint8_t>(((root - 9 + 12) % 12) + (variant >= 2 ? 2 : 1));
  const uint8_t safeBf = (bf == 0) ? 1 : bf;
  switch (q) {
    case Quality::Maj:
      return (variant % 2 == 0) ? uV(safeBf, 2, 1, 0, 0) : uV(static_cast<uint8_t>((root + 1) % 12 + 1), 3, 2, 1, 1, 0x12);
    case Quality::Min:
      return uV(safeBf, 2, 0, 0, 0);
    case Quality::Dom7:
      return uV(safeBf, 0, 1, 0, 0);
    case Quality::Maj7:
      return uV(safeBf, 1, 1, 0, 0);
    case Quality::Min7:
      return uV(safeBf, 0, 0, 0, 0);
    case Quality::Dim:
      return uV(safeBf, 1, 2, 1, 2);
    case Quality::Min7b5:
      return uV(safeBf, 2, 3, 1, 3);
    case Quality::Six:
      return uV(safeBf, 2, 1, 2, 0);
    case Quality::Min6:
      return uV(safeBf, 2, 0, 2, 0);
    case Quality::Five:
      return uV(safeBf, -1, 0, 0, 2);
  }
  return uV(1, 0, 0, 0, 0);
}

struct ParsedChord {
  int8_t root = -1;       // 0..11, -1 invalid
  Quality quality = Quality::Maj;
  int8_t bass = -1;       // -1 if no slash bass
  bool valid = false;
};

inline int parseNoteName(const char* s, int& consumed) {
  consumed = 0;
  if (!s || s[0] == '\0') return -1;
  int base = -1;
  switch (s[0]) {
    case 'C': base = 0; break;
    case 'D': base = 2; break;
    case 'E': base = 4; break;
    case 'F': base = 5; break;
    case 'G': base = 7; break;
    case 'A': base = 9; break;
    case 'B': base = 11; break;
    default: return -1;
  }
  consumed = 1;
  if (s[1] == '#') {
    base = (base + 1) % 12;
    consumed = 2;
  } else if (s[1] == 'b') {
    base = (base + 11) % 12;
    consumed = 2;
  }
  return base;
}

inline ParsedChord parseChord(const char* symbol) {
  ParsedChord out{};
  if (!symbol || symbol[0] == '\0') return out;
  int n = 0;
  const int r = parseNoteName(symbol, n);
  if (r < 0) return out;
  out.root = static_cast<int8_t>(r);

  const char* q = symbol + n;
  // Optional slash bass
  const char* slash = std::strchr(q, '/');
  const size_t qLen = slash ? static_cast<size_t>(slash - q) : std::strlen(q);

  if (qLen == 0 || (qLen == 3 && std::strncmp(q, "maj", 3) == 0)) {
    out.quality = Quality::Maj;
  } else if ((qLen == 1 && q[0] == 'm') || (qLen == 3 && std::strncmp(q, "min", 3) == 0)) {
    out.quality = Quality::Min;
  } else if (qLen == 1 && q[0] == '7') {
    out.quality = Quality::Dom7;
  } else if (qLen == 4 && std::strncmp(q, "maj7", 4) == 0) {
    out.quality = Quality::Maj7;
  } else if (qLen == 2 && std::strncmp(q, "m7", 2) == 0) {
    out.quality = Quality::Min7;
  } else if (qLen == 3 && std::strncmp(q, "dim", 3) == 0) {
    out.quality = Quality::Dim;
  } else if (qLen == 4 && std::strncmp(q, "m7b5", 4) == 0) {
    out.quality = Quality::Min7b5;
  } else if (qLen == 1 && q[0] == '6') {
    out.quality = Quality::Six;
  } else if (qLen == 2 && std::strncmp(q, "m6", 2) == 0) {
    out.quality = Quality::Min6;
  } else if (qLen == 1 && q[0] == '5') {
    out.quality = Quality::Five;
  } else {
    // Unsupported expert quality (add9, 9, sus, aug, 11, 13, alt)
    return out;
  }

  if (slash) {
    int bn = 0;
    const int b = parseNoteName(slash + 1, bn);
    if (b < 0 || slash[1 + bn] != '\0') return out;
    out.bass = static_cast<int8_t>(b);
  }
  out.valid = true;
  return out;
}

inline void formatTransposedChord(const ParsedChord& pc, int semitones, char* out, size_t outSize) {
  if (!out || outSize == 0) return;
  if (!pc.valid) {
    out[0] = '\0';
    return;
  }
  const int r = (pc.root + semitones + 24) % 12;
  const char* suffix = kQualitySuffix[static_cast<int>(pc.quality)];
  if (pc.bass >= 0) {
    const int b = (pc.bass + semitones + 24) % 12;
    std::snprintf(out, outSize, "%s%s/%s", kRootNamesDisplay[r], suffix, kRootNamesDisplay[b]);
  } else {
    std::snprintf(out, outSize, "%s%s", kRootNamesDisplay[r], suffix);
  }
}

inline void transposeChordSymbol(const char* symbol, int semitones, char* out, size_t outSize) {
  const ParsedChord pc = parseChord(symbol);
  if (!pc.valid) {
    if (out && outSize > 0) std::snprintf(out, outSize, "%s", symbol ? symbol : "");
    return;
  }
  formatTransposedChord(pc, semitones, out, outSize);
}

inline GuitarVoicing guitarVoicingFor(const ParsedChord& pc, int semitones, int variant) {
  const int r = (pc.root + semitones + 24) % 12;
  const int v = (variant < 0) ? 0 : (variant % kMaxVoicings);
  return makeGuitarShape(r, pc.quality, v);
}

inline UkeVoicing ukeVoicingFor(const ParsedChord& pc, int semitones, int variant) {
  const int r = (pc.root + semitones + 24) % 12;
  const int v = (variant < 0) ? 0 : (variant % kMaxVoicings);
  return makeUkeShape(r, pc.quality, v);
}

}  // namespace chitarra
