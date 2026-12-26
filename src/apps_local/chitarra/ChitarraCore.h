#pragma once
// Freestanding data structures, line wrapping (hanging indent 2 spaces),
// chord transposition, and pagination engine for IL CANTATORE.
// Zero Arduino / ESP / HalStorage dependencies for host unit testing.

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "ChordDict.h"

namespace chitarra {

constexpr int kMaxSongs = 64;
constexpr int kMaxSections = 12;
constexpr int kMaxChordsPerSong = 24;
constexpr int kMaxLyricLines = 160;
constexpr int kMaxWrappedLines = 320;
constexpr int kMaxChordPrefsPerSong = 24;

// Exact geometry from my_mod/specs/chitarra.md (§3.2)
constexpr int16_t kScreenW = 480;
constexpr int16_t kScreenH = 800;
constexpr int16_t kLeftColW = 398;
constexpr int16_t kLeftPad = 10;
constexpr int16_t kTextContentW = 376;  // 398 - 2 (border) - 2*10 (padding)
constexpr int16_t kRightColX = 398;
constexpr int16_t kRightColW = 82;
constexpr int16_t kMaxChordsHeaderH = 330;
constexpr int16_t kBottomSafePad = 12;
constexpr int16_t kHangingIndentPx = 12;  // 2 spaces min 12px
constexpr int kChordsPerPage = 6;

enum class FontChoice : uint8_t { Serif = 0, Sans = 1, Thin = 2, Simple = 3 };

struct Section {
  char name[24]{};
  char chords[96]{};  // raw chord line e.g. "Am - G - F - E7"
};

struct SongData {
  char id[48]{};       // derived from filename stem (e.g. "ligabue_leggero")
  char artist[48]{};
  char title[64]{};
  char key[12]{};
  int8_t capo = 0;
  Section sections[kMaxSections]{};
  int sectionCount = 0;
  char uniqueChords[kMaxChordsPerSong][16]{};
  int uniqueChordCount = 0;
  char lyricLines[kMaxLyricLines][128]{};
  int lyricLineCount = 0;
};

struct SongSummary {
  char id[48]{};
  char path[96]{};
  char artist[48]{};
  char title[64]{};
  int8_t capo = 0;
};

struct VoicingPref {
  char chord[16]{};
  uint8_t variant = 0;  // 0..3
};

struct SongPrefs {
  FontChoice font = FontChoice::Sans;
  int8_t size = 12;        // 9..18
  int8_t transpose = 0;    // -6..+6
  Instrument instrument = Instrument::Guitar;
  VoicingPref voicings[kMaxChordPrefsPerSong]{};
  int voicingCount = 0;

  int getVoicing(const char* chord) const {
    if (!chord) return 0;
    for (int i = 0; i < voicingCount; ++i) {
      if (std::strcmp(voicings[i].chord, chord) == 0) return voicings[i].variant;
    }
    return 0;
  }

  void cycleVoicing(const char* chord) {
    if (!chord || chord[0] == '\0') return;
    for (int i = 0; i < voicingCount; ++i) {
      if (std::strcmp(voicings[i].chord, chord) == 0) {
        voicings[i].variant = static_cast<uint8_t>((voicings[i].variant + 1) % kMaxVoicings);
        return;
      }
    }
    if (voicingCount < kMaxChordPrefsPerSong) {
      std::snprintf(voicings[voicingCount].chord, sizeof(voicings[voicingCount].chord), "%s", chord);
      voicings[voicingCount].variant = 1;
      ++voicingCount;
    }
  }
};

// Physical pixel/mm helper @ 235 PPI (1 px = 0.108 mm)
constexpr int sizeToApproxPx(int size) {
  return (size * 15 + 6) / 12;  // 12 -> 15px, 15 -> 19px, 18 -> 23px
}

inline void addUniqueChord(SongData& song, const char* raw) {
  if (!raw || raw[0] == '\0') return;
  const ParsedChord pc = parseChord(raw);
  if (!pc.valid) return;
  for (int i = 0; i < song.uniqueChordCount; ++i) {
    if (std::strcmp(song.uniqueChords[i], raw) == 0) return;
  }
  if (song.uniqueChordCount < kMaxChordsPerSong) {
    std::snprintf(song.uniqueChords[song.uniqueChordCount], sizeof(song.uniqueChords[song.uniqueChordCount]), "%s", raw);
    ++song.uniqueChordCount;
  }
}

// Extract chord tokens from a section chord line ("Am - G - F - E7" or "C G/B Am")
inline void extractChordsFromLine(SongData& song, const char* line) {
  if (!line) return;
  char tok[20]{};
  int ti = 0;
  for (const char* p = line;; ++p) {
    const char c = *p;
    const bool sep = (c == '\0' || c == ' ' || c == '\t' || c == '-' || c == '|' || c == ',');
    if (sep) {
      if (ti > 0) {
        tok[ti] = '\0';
        addUniqueChord(song, tok);
        ti = 0;
      }
      if (c == '\0') break;
    } else if (ti < static_cast<int>(sizeof(tok)) - 1) {
      tok[ti++] = c;
    }
  }
}

inline void transposeChordLine(const char* src, int semitones, char* out, size_t outSize) {
  if (!out || outSize == 0) return;
  if (!src) {
    out[0] = '\0';
    return;
  }
  if (semitones == 0) {
    std::snprintf(out, outSize, "%s", src);
    return;
  }
  size_t oi = 0;
  char tok[24]{};
  int ti = 0;
  auto emitStr = [&](const char* s) {
    while (*s && oi + 1 < outSize) out[oi++] = *s++;
  };
  for (const char* p = src;; ++p) {
    const char c = *p;
    const bool sep = (c == '\0' || c == ' ' || c == '\t' || c == '-' || c == '|' || c == ',');
    if (sep) {
      if (ti > 0) {
        tok[ti] = '\0';
        char tr[24]{};
        transposeChordSymbol(tok, semitones, tr, sizeof(tr));
        emitStr(tr);
        ti = 0;
      }
      if (c == '\0') break;
      if (oi + 1 < outSize) out[oi++] = c;
    } else if (ti < static_cast<int>(sizeof(tok)) - 1) {
      tok[ti++] = c;
    }
  }
  out[oi] = '\0';
}

struct WrappedLine {
  char text[128]{};
  bool isContinuation = false;  // true => indented by kHangingIndentPx (2 spaces)
  bool isBlank = false;
};

struct WrappedLyrics {
  WrappedLine lines[kMaxWrappedLines]{};
  int count = 0;
};

// Generic text-width callback so line wrapping can be host-unit-tested cleanly
// and use real GfxRenderer::getTextWidth on ESP32-S3.
using MeasureTextFn = int (*)(const char* text, void* ctx);

inline void wrapLyricsWithHangingIndent(const SongData& song, int maxWidthPx, int indentPx, MeasureTextFn measure,
                                        void* ctx, WrappedLyrics& out) {
  out.count = 0;
  const int safeIndent = (indentPx < kHangingIndentPx) ? kHangingIndentPx : indentPx;

  auto pushLine = [&](const char* txt, bool cont, bool blank) {
    if (out.count >= kMaxWrappedLines) return;
    auto& dst = out.lines[out.count++];
    std::snprintf(dst.text, sizeof(dst.text), "%s", txt);
    dst.isContinuation = cont;
    dst.isBlank = blank;
  };

  for (int li = 0; li < song.lyricLineCount; ++li) {
    const char* src = song.lyricLines[li];
    if (src[0] == '\0') {
      pushLine("", false, true);
      continue;
    }

    const size_t srcLen = std::strlen(src);
    size_t pos = 0;
    bool cont = false;
    while (pos < srcLen && out.count < kMaxWrappedLines) {
      // Skip leading spaces on continuation lines only
      if (cont) {
        while (pos < srcLen && src[pos] == ' ') ++pos;
        if (pos >= srcLen) break;
      }
      const int avail = cont ? (maxWidthPx - safeIndent) : maxWidthPx;
      char buf[128]{};
      size_t bestEnd = pos;
      size_t lastSpace = 0;
      bool hadSpace = false;

      size_t cur = pos;
      while (cur < srcLen && (cur - pos) < sizeof(buf) - 1) {
        buf[cur - pos] = src[cur];
        buf[cur - pos + 1] = '\0';
        if (src[cur] == ' ') {
          lastSpace = cur;
          hadSpace = true;
        }
        const int w = measure(buf, ctx);
        if (w > avail && cur > pos) {
          if (hadSpace && lastSpace > pos) {
            bestEnd = lastSpace;
          } else {
            bestEnd = cur;
          }
          break;
        }
        bestEnd = cur + 1;
        ++cur;
      }

      const size_t len = (bestEnd > pos && bestEnd - pos < sizeof(buf)) ? (bestEnd - pos) : 1;
      std::memcpy(buf, src + pos, len);
      buf[len] = '\0';
      // Trim trailing space on wrapped line
      size_t trimLen = len;
      while (trimLen > 0 && buf[trimLen - 1] == ' ') buf[--trimLen] = '\0';

      pushLine(buf, cont, false);
      pos = (bestEnd > pos) ? bestEnd : (pos + 1);
      cont = true;
    }
  }
}

inline int computeTextPages(int wrappedLineCount, int lineHeightPx, int areaHeightPx) {
  if (wrappedLineCount <= 0 || lineHeightPx <= 0 || areaHeightPx <= 0) return 1;
  const int perPage = std::max(1, areaHeightPx / lineHeightPx);
  return (wrappedLineCount + perPage - 1) / perPage;
}

}  // namespace chitarra
