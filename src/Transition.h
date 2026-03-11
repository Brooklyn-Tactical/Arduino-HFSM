// HFSM - Hierarchical Finite State Machine for Arduino
// Transition.h — Guarded transition descriptor
//
// Transitions bind an event type to a target state with an optional guard.
// Transition tables should be declared as const arrays so they can be placed
// in flash (PROGMEM) on AVR/ESP8266 targets.
//
// Example:
//
//   static const hfsm::Transition idleTransitions[] PROGMEM = {
//       { EVT_ARM,  guardBatteryOk, &armedState },
//       { EVT_TEST, nullptr,        &testState  },
//   };
//
// A null guard pointer is treated as "always true" (unconditional transition).

#ifndef HFSM_TRANSITION_H
#define HFSM_TRANSITION_H

#include <stdint.h>
#include "Event.h"

namespace hfsm {

// Forward declaration — full definition in State.h.
class State;

/// Guard function signature.  Returns true if the transition should fire.
typedef bool (*GuardFunc)(const Event&);

/// Describes a single guarded transition.
/// Designed to be stored in const/PROGMEM arrays.
struct Transition {
    uint16_t  event;    ///< Event type that triggers this transition.
    GuardFunc guard;    ///< Guard predicate (nullptr = always true).
    State*    target;   ///< Destination state.
};

} // namespace hfsm

#endif // HFSM_TRANSITION_H

