// HFSM - Hierarchical Finite State Machine for Arduino
// Event.h — Lightweight event structure
//
// Events are simple value types carrying an event identifier and optional
// payload.  User code defines event type constants (e.g. enum or #define).
// The library imposes no constraints on the meaning of event types.

#ifndef HFSM_EVENT_H
#define HFSM_EVENT_H

#include <stdint.h>

namespace hfsm {

/// Lightweight event passed through the state machine.
/// Designed to fit in a register pair on 32-bit MCUs.
struct Event {
    uint16_t type;   ///< Application-defined event identifier.
    uint32_t data;   ///< Optional payload (sensor value, flags, etc.).

    Event() : type(0), data(0) {}
    Event(uint16_t t) : type(t), data(0) {}
    Event(uint16_t t, uint32_t d) : type(t), data(d) {}
};

} // namespace hfsm

#endif // HFSM_EVENT_H

