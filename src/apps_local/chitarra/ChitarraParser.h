#pragma once
// Freestanding ChordPro-style .cho parser for IL CANTATORE.
// Zero Arduino / ESP / HalStorage dependencies for host unit testing.

#include <cstdlib>
#include <cstring>

#include "ChitarraCore.h"

namespace chitarra {

inline void trimWhitespace(char* s) {
  if (!s) return;
  size_t len = std::strlen(s);
  while (len > 0 && (s[len - 1] == ' ' || s[len - 1] == '\t' || s[len - 1] == '\r' || s[len - 1] == '\n')) {
    s[--len] = '\0';
  }
  size_t start = 0;
  while (s[start] == ' ' || s[start] == '\t') ++start;
  if (start > 0) std::memmove(s, s + start, len - start + 1);
}

inline bool matchDirective(const char* line, const char* key, char* valOut, size_t valSize) {
  if (!line || line[0] != '{') return false;
  const size_t kLen = std::strlen(key);
  if (std::strncmp(line + 1, key, kLen) != 0) return false;
  const char sep = line[1 + kLen];
  if (sep != ':' && sep != '}') return false;
  const char* close = std::strchr(line + 1 + kLen, '}');
  if (!close) return false;
  if (valOut && valSize > 0) {
    if (sep == '}') {
      valOut[0] = '\0';
    } else {
      const char* start = line + 1 + kLen + 1;
      size_t n = static_cast<size_t>(close - start);
      if (n >= valSize) n = valSize - 1;
      std::memcpy(valOut, start, n);
      valOut[n] = '\0';
      trimWhitespace(valOut);
    }
  }
  return true;
}

inline void parseChoText(const char* text, const char* idStem, SongData& out) {
  std::memset(&out, 0, sizeof(out));
  if (idStem) std::snprintf(out.id, sizeof(out.id), "%s", idStem);
  if (!text) return;

  bool inLyrics = false;
  int currentSectionIdx = -1;
  bool currentSectionDuplicate = false;

  const char* p = text;
  char line[192]{};
  while (*p != '\0') {
    size_t li = 0;
    while (*p != '\0' && *p != '\n' && li < sizeof(line) - 1) {
      if (*p != '\r') line[li++] = *p;
      ++p;
    }
    while (*p != '\0' && *p != '\n') ++p;
    if (*p == '\n') ++p;
    line[li] = '\0';

    char trimmed[192]{};
    std::snprintf(trimmed, sizeof(trimmed), "%s", line);
    trimWhitespace(trimmed);

    if (!inLyrics) {
      char val[128]{};
      if (matchDirective(trimmed, "artist", val, sizeof(val))) {
        std::snprintf(out.artist, sizeof(out.artist), "%s", val);
        continue;
      }
      if (matchDirective(trimmed, "title", val, sizeof(val))) {
        std::snprintf(out.title, sizeof(out.title), "%s", val);
        continue;
      }
      if (matchDirective(trimmed, "key", val, sizeof(val))) {
        std::snprintf(out.key, sizeof(out.key), "%s", val);
        continue;
      }
      if (matchDirective(trimmed, "capo", val, sizeof(val))) {
        out.capo = static_cast<int8_t>(std::atoi(val));
        continue;
      }
      if (matchDirective(trimmed, "lyrics", nullptr, 0)) {
        inLyrics = true;
        currentSectionIdx = -1;
        continue;
      }
      if (matchDirective(trimmed, "section", val, sizeof(val))) {
        // Deduplicate identical section names (spec §1: only unique sections)
        currentSectionDuplicate = false;
        for (int i = 0; i < out.sectionCount; ++i) {
          if (std::strcmp(out.sections[i].name, val) == 0) {
            currentSectionDuplicate = true;
            break;
          }
        }
        if (!currentSectionDuplicate && out.sectionCount < kMaxSections) {
          currentSectionIdx = out.sectionCount++;
          std::snprintf(out.sections[currentSectionIdx].name, sizeof(out.sections[currentSectionIdx].name), "%s",
                        val);
          out.sections[currentSectionIdx].chords[0] = '\0';
        } else {
          currentSectionIdx = -1;
        }
        continue;
      }
      // Chord line inside a section
      if (trimmed[0] != '\0' && currentSectionIdx >= 0 && !currentSectionDuplicate) {
        auto& sec = out.sections[currentSectionIdx];
        if (sec.chords[0] == '\0') {
          std::snprintf(sec.chords, sizeof(sec.chords), "%s", trimmed);
        } else {
          const size_t curLen = std::strlen(sec.chords);
          if (curLen + 4 < sizeof(sec.chords)) {
            std::snprintf(sec.chords + curLen, sizeof(sec.chords) - curLen, " | %s", trimmed);
          }
        }
        extractChordsFromLine(out, trimmed);
      }
    } else {
      // Lyrics mode: preserve blank lines between verses
      if (out.lyricLineCount < kMaxLyricLines) {
        std::snprintf(out.lyricLines[out.lyricLineCount], sizeof(out.lyricLines[out.lyricLineCount]), "%s", trimmed);
        ++out.lyricLineCount;
      }
    }
  }

  // Collapse trailing empty lines in lyrics
  while (out.lyricLineCount > 0 && out.lyricLines[out.lyricLineCount - 1][0] == '\0') {
    --out.lyricLineCount;
  }

  if (out.title[0] == '\0' && out.id[0] != '\0') {
    std::snprintf(out.title, sizeof(out.title), "%s", out.id);
  }
  if (out.artist[0] == '\0') {
    std::snprintf(out.artist, sizeof(out.artist), "Artista");
  }
}

}  // namespace chitarra
