#pragma once
#include <Arduino.h>
#include "config.h"

#define MELODY_COUNT 7

// 0. 슈퍼 마리오
const int mel_mario[] = { 659, 659, 0, 659, 0, 523, 659, 0, 784, 0, 392, 0 };
const int dur_mario[] = { 150, 150, 150, 150, 150, 150, 150, 150, 150, 450, 150, 450 };

// 1. 스타 워즈
const int mel_starwars[] = { 392, 392, 392, 311, 466, 392, 311, 466, 392 };
const int dur_starwars[] = { 400, 400, 400, 300, 100, 400, 300, 100, 600 };

// 2. 단순 비프음
const int mel_beep[] = { 2500, 0, 2500, 0 };
const int dur_beep[] = { 200, 200, 200, 800 };

// 3. 오징어게임 (무궁화꽃이 피었습니다)
const int mel_squid[] = { 392, 392, 330, 392, 392, 330, 392, 440, 392, 330, 392, 392, 330 };
const int dur_squid[] = { 400, 400, 400, 200, 200, 400, 400, 400, 400, 800, 200, 200, 800 };

// 4. 코핀 댄스 (Astronomia)
const int mel_coffin[] = { 392, 392, 784, 587, 523, 494, 392, 392, 784, 587, 523, 494, 392, 392, 784, 587, 523, 494 };
const int dur_coffin[] = { 200, 200, 200, 200, 200, 200, 200, 200, 200, 200, 200, 200, 200, 200, 200, 200, 200, 400 };

// 5. 해리포터 (Hedwig's Theme)
const int mel_harry[] = { 494, 659, 784, 740, 659, 988, 880, 740, 659, 784, 740, 622, 659 };
const int dur_harry[] = { 400, 600, 200, 400, 800, 400, 1000, 800, 600, 200, 400, 800, 1000 };

// 6. 팩맨 인트로
const int mel_pacman[] = { 494, 988, 740, 622, 988, 740, 622, 523, 1047, 784, 659, 1047, 784, 659 };
const int dur_pacman[] = { 150, 150, 150, 150, 150, 150, 300, 150, 150, 150, 150, 150, 150, 300 };

struct MelodyInfo {
  const char* name;
  const int* notes;
  const int* durations;
  int length;
};

const MelodyInfo MELODIES[MELODY_COUNT] = {
  { "Mario",     mel_mario,    dur_mario,    12 },
  { "StarWars",  mel_starwars, dur_starwars, 9  },
  { "Beep",      mel_beep,     dur_beep,     4  },
  { "SquidGame", mel_squid,    dur_squid,    13 },
  { "Coffin",    mel_coffin,   dur_coffin,   18 },
  { "HarryPtr",  mel_harry,    dur_harry,    13 },
  { "PacMan",    mel_pacman,   dur_pacman,   14 }
};

static bool melodyPlaying = false;
static int melodyIdx = 0;
static int melodyNotePos = 0;
static unsigned long melodyPrevMs = 0;

inline void startMelody(int idx) {
  melodyIdx = constrain(idx, 0, MELODY_COUNT - 1);
  melodyNotePos = 0;
  melodyPlaying = true;
  melodyPrevMs = millis();

  int freq = MELODIES[melodyIdx].notes[0];
  if (freq > 0) tone(PIN_BUZZER, freq);
  else noTone(PIN_BUZZER);
}

inline void stopMelody() {
  melodyPlaying = false;
  noTone(PIN_BUZZER);
}

inline void updateMelodyPlayer() {
  if (!melodyPlaying) return;

  const MelodyInfo &m = MELODIES[melodyIdx];
  if (millis() - melodyPrevMs >= (unsigned long)m.durations[melodyNotePos]) {
    melodyPrevMs = millis();
    melodyNotePos = (melodyNotePos + 1) % m.length;

    int freq = m.notes[melodyNotePos];
    if (freq > 0) tone(PIN_BUZZER, freq);
    else noTone(PIN_BUZZER);
  }
}