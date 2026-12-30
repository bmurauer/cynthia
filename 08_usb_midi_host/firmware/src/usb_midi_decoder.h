#pragma once

#include <stddef.h>
#include <stdint.h>

// Turns 4-byte USB MIDI event packets into plain MIDI messages.
//
// A device can have several virtual cables (the BeatStep Pro does), and all of
// them end up on one TRS jack. Messages are therefore only handed out whole,
// so that two cables can never interleave their bytes. SysEx arrives in 3-byte
// pieces and is collected per cable until its end byte.
//
// The packet's "code index number" is ignored in favour of the MIDI status
// byte, because some devices fill it in incorrectly.
//
// No Arduino dependencies, so this can be tested on a PC.
class UsbMidiDecoder {
public:
  static constexpr size_t kCables = 16;
  static constexpr size_t kMaxSysEx = 256; // including F0 and F7

  // SysEx messages lost because they were too long or never finished.
  uint32_t droppedSysEx = 0;

  // Forget half-received SysEx, e.g. when the device is unplugged.
  void reset() {
    for (SysEx &s : sysex_) s = SysEx{};
  }

  // Calls emit(const uint8_t *message, size_t length) for each complete
  // message, which is at most one per packet.
  template <typename Emit>
  void decode(const uint8_t packet[4], Emit emit) {
    // Some devices pad their transfers with all-zero packets.
    if ((packet[0] | packet[1] | packet[2] | packet[3]) == 0) return;

    SysEx &sysex = sysex_[packet[0] >> 4];
    const uint8_t status = packet[1];

    if (status >= 0xF8) { // realtime, allowed in the middle of a SysEx
      emit(&packet[1], size_t{1});
      return;
    }

    if (status < 0x80 || status == 0xF0 || status == 0xF7) {
      collectSysEx(sysex, &packet[1], emit);
      return;
    }

    // Any other status byte ends an unfinished SysEx.
    abortSysEx(sysex);
    const size_t length = messageLength(status);
    if (length > 0) emit(&packet[1], length);
  }

private:
  struct SysEx {
    uint8_t data[kMaxSysEx];
    size_t length = 0;
    bool active = false;
    bool tooLong = false;
  };

  SysEx sysex_[kCables];

  static size_t messageLength(uint8_t status) {
    switch (status & 0xF0) {
      case 0xC0: // program change
      case 0xD0: // channel pressure
        return 2;
      case 0xF0:
        switch (status) {
          case 0xF1: return 2; // MTC quarter frame
          case 0xF2: return 3; // song position
          case 0xF3: return 2; // song select
          case 0xF6: return 1; // tune request
          default: return 0;   // F4, F5: undefined
        }
      default:
        return 3;
    }
  }

  void abortSysEx(SysEx &sysex) {
    if (sysex.active) droppedSysEx++;
    sysex.active = false;
  }

  template <typename Emit>
  void collectSysEx(SysEx &sysex, const uint8_t *bytes, Emit emit) {
    for (size_t i = 0; i < 3; i++) {
      const uint8_t b = bytes[i];

      if (b == 0xF0) {
        abortSysEx(sysex);
        sysex.active = true;
        sysex.tooLong = false;
        sysex.length = 0;
      } else if (!sysex.active) {
        return; // stray data or end byte without a start
      } else if (b >= 0x80 && b != 0xF7) {
        abortSysEx(sysex);
        return;
      }

      if (sysex.length < kMaxSysEx) {
        sysex.data[sysex.length++] = b;
      } else {
        sysex.tooLong = true;
      }

      if (b == 0xF7) {
        sysex.active = false;
        if (sysex.tooLong) {
          droppedSysEx++;
        } else {
          emit(sysex.data, sysex.length);
        }
        return; // the rest of the packet is padding
      }
    }
  }
};
