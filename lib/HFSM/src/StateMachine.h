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
//
// All operations are iterative with a small fixed stack (MAX_DEPTH).

#ifndef HFSM_STATEMACHINE_H
#define HFSM_STATEMACHINE_H

#include "State.h"
#include "Event.h"
#include "Transition.h"

namespace hfsm {

class StateMachine {
public:
    StateMachine();

    /// Initialize the state machine with the given starting state.
    /// Calls enter() on the initial state (and its ancestors from root down).
    void begin(State* initialState);

    /// Dispatch an event to the current state.
    /// Evaluates transition tables first, then handleEvent(), bubbling
    /// up the hierarchy until the event is consumed or the root is reached.
    void dispatch(const Event& e);

    /// Perform a hierarchical transition to the target state.
    /// Exits up to the LCA, then enters down to the target.
    /// Does nothing if target is null.
    void transition(State* target);

    /// Call update() on the current active state.
    void update();

    /// Return the current active state (may be nullptr before begin()).
    State* current() const;

private:
    State* m_current;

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

