// HFSM - Hierarchical Finite State Machine for Arduino
// State.h — Base state class
//
// States form a hierarchy through parent pointers.  Each state may define:
//   - enter()        — called when the state becomes active
//   - exit()         — called when the state is left
//   - update()       — called every loop iteration while active
//   - handleEvent()  — manual event handling (return true if consumed)
//   - transitions()  — compile-time transition table (PROGMEM-safe)
//   - transitionCount() — number of entries in the table
//
// Event dispatch evaluates the transition table first.  If no transition
// fires, handleEvent() is called.  If the event is still unhandled it
// bubbles up to the parent state.

#ifndef HFSM_STATE_H
#define HFSM_STATE_H

#include <stdint.h>
#include "Event.h"
#include "Transition.h"

namespace hfsm {

/// Maximum hierarchy depth supported by the LCA algorithm.
/// Increase if your state tree is deeper than 8 levels.
static const uint8_t MAX_DEPTH = 8;

/// Base class for all states in the HFSM.
/// Derive from this and override the hooks you need.
class State {
public:
    /// Parent state in the hierarchy (nullptr for root states).
    State* parent;

    /// Human-readable name used for debug logging.  May be nullptr.
    const char* name;

    /// Construct a state with optional parent and name.
    State(State* parentState = nullptr, const char* stateName = nullptr)
        : parent(parentState)
        , name(stateName)
    {}

    virtual ~State() {}

    // ----- lifecycle hooks (override as needed) -----

    /// Called when this state is entered.
    virtual void enter() {}

    /// Called when this state is exited.
    virtual void exit() {}

    /// Called once per loop iteration while this state is active.
    virtual void update() {}

    /// Manual event handler.  Return true if the event was consumed.
    virtual bool handleEvent(const Event& /*e*/) { return false; }

    // ----- transition table (override to provide PROGMEM table) -----

    /// Return a pointer to the const transition table for this state.
    /// The default returns nullptr (no transitions).
    virtual const Transition* transitions() const { return nullptr; }

    /// Return the number of entries in the transition table.
    virtual uint8_t transitionCount() const { return 0; }
};

} // namespace hfsm

#endif // HFSM_STATE_H

