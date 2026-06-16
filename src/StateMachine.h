// HFSM - Hierarchical Finite State Machine for Arduino
// StateMachine.h — State machine orchestrator
//
// The StateMachine tracks the current active state and provides:
//   - begin()      — set the initial state
//   - dispatch()   — deliver an event (with bubbling and transition tables)
//   - transition() — perform a hierarchical transition (LCA-based)
//   - update()     — call the current state's periodic update hook
//   - current()    — query the active state
//
// Transition algorithm:
//   1. Find the Lowest Common Ancestor (LCA) of current and target.
//   2. Exit states from current up to (but not including) the LCA.
//   3. Enter states from the LCA down to the target.
//   4. If a StateChangeListener was provided, call it with
//      (previousState, newState, event*).
//
// All operations are iterative with a small fixed stack (MAX_DEPTH).

#ifndef HFSM_STATEMACHINE_H
#define HFSM_STATEMACHINE_H

#include "State.h"
#include "Event.h"
#include "Transition.h"

namespace hfsm {

/// Callback invoked after every state change.
///
/// Parameters:
///   previous — the state that was active before the transition
///              (nullptr when called from begin() with no prior state)
///   next     — the state that is now active
///   e        — pointer to the event that triggered the transition,
///              or nullptr if the transition was not event-driven
///              (i.e. begin() or a direct transition() call)
typedef void (*StateChangeListener)(State* previous, State* next, const Event* e);

class StateMachine {
public:
    /// Construct a StateMachine with an optional state-change listener.
    /// The listener may be nullptr (default) to disable notifications.
    explicit StateMachine(StateChangeListener listener = nullptr);

    /// Initialize the state machine with the given starting state.
    /// Calls enter() on all ancestors from root down to initialState,
    /// then fires the StateChangeListener with (nullptr, initialState, nullptr).
    void begin(State* initialState);

    /// Dispatch an event to the current state.
    /// Evaluates transition tables first, then handleEvent(), bubbling
    /// up the hierarchy until the event is consumed or the root is reached.
    /// Any resulting transition fires the StateChangeListener with the event.
    void dispatch(const Event& e);

    /// Perform a hierarchical transition to the target state.
    /// Exits up to the LCA, then enters down to the target.
    /// Fires the StateChangeListener with (previous, target, nullptr).
    /// Does nothing if target is null or already current.
    void transition(State* target);

    /// Call update() on the current active state.
    void update();

    /// Return the current active state (may be nullptr before begin()).
    State* current() const;

private:
    State*               m_current;
    StateChangeListener  m_listener;

    /// Internal transition implementation shared by begin(), dispatch(),
    /// and transition().  Carries the triggering event (or nullptr).
    void transitionWithEvent(State* target, const Event* e);

    /// Find the lowest common ancestor of two states.
    /// Returns nullptr if they share no common ancestor.
    static State* findLCA(State* a, State* b);

    /// Compute the depth of a state in the hierarchy (root = 0).
    static uint8_t depth(State* s);

    /// Exit states from |from| up to (but not including) |ancestor|.
    static void exitUpTo(State* from, State* ancestor);

    /// Enter states from just below |ancestor| down to |target|.
    /// Uses a small fixed array to reverse the entry order.
    static void enterDownTo(State* ancestor, State* target);
};

} // namespace hfsm

#endif // HFSM_STATEMACHINE_H

