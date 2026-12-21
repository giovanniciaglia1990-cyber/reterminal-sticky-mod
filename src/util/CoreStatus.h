#pragma once

#include <atomic>

// Stato runtime condiviso tra Home, Centro di Controllo e moduli di sincronizzazione.
// Permette alla Home di mostrare i 3 stati rete previsti da core-system.md:
// "Offline", "Wi-Fi ✓", "Sync...".
namespace core_status {

inline std::atomic<bool>& syncingFlag() {
  static std::atomic<bool> flag{false};
  return flag;
}

inline bool isSyncing() { return syncingFlag().load(std::memory_order_relaxed); }

inline void setSyncing(const bool active) { syncingFlag().store(active, std::memory_order_relaxed); }

struct ScopedSync {
  ScopedSync() { setSyncing(true); }
  ~ScopedSync() { setSyncing(false); }
  ScopedSync(const ScopedSync&) = delete;
  ScopedSync& operator=(const ScopedSync&) = delete;
};

// Stato sync del libro corrente mostrato nella card "Riprendi Lettura" e nella status bar.
// 0 = sconosciuto/nessuno, 1 = sincronizzato (✓ Sync), 2 = in attesa (• In attesa).
inline std::atomic<int>& bookSyncStateFlag() {
  static std::atomic<int> state{0};
  return state;
}

inline int bookSyncState() { return bookSyncStateFlag().load(std::memory_order_relaxed); }

inline void setBookSyncState(const int state) { bookSyncStateFlag().store(state, std::memory_order_relaxed); }

// Stato di blocco del touch in Reading Mode (tap centrale su Sticky).
inline std::atomic<bool>& readerTouchLockedFlag() {
  static std::atomic<bool> locked{false};
  return locked;
}

inline bool readerTouchLocked() { return readerTouchLockedFlag().load(std::memory_order_relaxed); }

inline void setReaderTouchLocked(const bool locked) {
  readerTouchLockedFlag().store(locked, std::memory_order_relaxed);
}

// Snapshot leggero salvato da EpubReaderActivity::prepareForSleep() per Auto-Sync Wi-Fi allo spegnimento.
struct SleepSyncSnapshot {
  bool valid = false;
  char epubPath[256] = {};
  char xpath[128] = {};
  char chapterTitle[96] = {};
  float percentage = 0.0f;  // 0.0 .. 1.0
  uint16_t spineIndex = 0;
  uint16_t pageNumber = 0;
  uint16_t totalPages = 1;
};

inline SleepSyncSnapshot& sleepSyncSnapshot() {
  static SleepSyncSnapshot snap;
  return snap;
}

inline void clearSleepSyncSnapshot() { sleepSyncSnapshot().valid = false; }

// Richiesta di spegnimento manuale proveniente dal Centro di Controllo ("Spegni").
// Consumata da main.cpp::loop() così enterDeepSleep() viene chiamato fuori da Activity::loop().
inline std::atomic<bool>& manualSleepRequestFlag() {
  static std::atomic<bool> flag{false};
  return flag;
}

inline void requestManualSleep() { manualSleepRequestFlag().store(true, std::memory_order_relaxed); }

inline bool takeManualSleepRequest() { return manualSleepRequestFlag().exchange(false, std::memory_order_relaxed); }

}  // namespace core_status
