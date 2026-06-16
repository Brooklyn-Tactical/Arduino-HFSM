// HFSM - Hierarchical Finite State Machine for Arduino
// StateMachine.cpp — Core engine implementation

#include "StateMachine.h"

#ifdef ARDUINO
#include <pgmspace.h>   // pgm_read_word / pgm_read_ptr for PROGMEM access
#else
// Non-Arduino builds: PROGMEM reads are plain memory reads.
#define pgm_read_word(addr) (*(addr))
#define pgm_read_ptr(addr)  (*(addr))
#endif

namespace hfsm {

// -----------------------------------------------------------------------
// Construction
// -----------------------------------------------------------------------

StateMachine::StateMachine(StateChangeListener listener)
    : m_current(nullptr)
    , m_listener(listener)
{}

// -----------------------------------------------------------------------
// begin — enter the initial state (ancestors first, root → leaf)
// -----------------------------------------------------------------------

void StateMachine::begin(State* initialState)
{
    if (!initialState) return;

    State* previous = m_current;  // nullptr on first call
    m_current = initialState;

    // Build path from root down to initialState so we can enter in order.
    State* path[MAX_DEPTH];
    uint8_t count = 0;
    for (State* s = initialState; s && count < MAX_DEPTH; s = s->parent) {
        path[count++] = s;
    }
    // path[0] = leaf, path[count-1] = root.  Enter root first.
    for (int8_t i = static_cast<int8_t>(count) - 1; i >= 0; --i) {
        path[i]->enter();
    }

    // Notify listener — no event triggered this (nullptr).
    if (m_listener) {
        m_listener(previous, m_current, nullptr);
    }
}

// -----------------------------------------------------------------------
// dispatch — event bubbling with transition-table evaluation
// -----------------------------------------------------------------------

void StateMachine::dispatch(const Event& e)
{
    State* s = m_current;

    while (s) {
        // 1. Evaluate the state's transition table (PROGMEM-safe).
        const Transition* table = s->transitions();
        const uint8_t     count = s->transitionCount();

        for (uint8_t i = 0; i < count; ++i) {
            // Read fields individually for PROGMEM compatibility.
            uint16_t  tEvent  = pgm_read_word(&table[i].event);
            GuardFunc tGuard  = reinterpret_cast<GuardFunc>(
                                    pgm_read_ptr(&table[i].guard));
            State*    tTarget = reinterpret_cast<State*>(
                                    pgm_read_ptr(&table[i].target));

            if (tEvent == e.type) {
                if (!tGuard || tGuard(e)) {
                    transitionWithEvent(tTarget, &e);  // pass triggering event
                    return;  // event consumed by transition
                }
            }
        }

        // 2. Let the state handle the event manually.
        if (s->handleEvent(e)) {
            return;  // event consumed
        }

        // 3. Bubble up to parent.
        s = s->parent;
    }
    // Event unhandled — silently ignored.
}

// -----------------------------------------------------------------------
// transition — public API: LCA-based transition with no associated event
// -----------------------------------------------------------------------

void StateMachine::transition(State* target)
{
    transitionWithEvent(target, nullptr);
}

// -----------------------------------------------------------------------
// transitionWithEvent — shared implementation for all transition paths
// -----------------------------------------------------------------------

void StateMachine::transitionWithEvent(State* target, const Event* e)
{
    if (!target) return;
    if (!m_current) {
        // No current state — delegate to begin() which handles entry and
        // fires the listener itself (with nullptr event).
        begin(target);
        return;
    }
    if (m_current == target) return;  // already there

    State* previous = m_current;
    State* lca      = findLCA(m_current, target);

    exitUpTo(m_current, lca);
    m_current = target;
    enterDownTo(lca, target);

    // Notify listener after entry is complete.
    if (m_listener) {
        m_listener(previous, m_current, e);
    }
}

// -----------------------------------------------------------------------
// update — periodic tick for the active state
// -----------------------------------------------------------------------

void StateMachine::update()
{
    if (m_current) {
        m_current->update();
    }
}

// -----------------------------------------------------------------------
// current
// -----------------------------------------------------------------------

State* StateMachine::current() const
{
    return m_current;
}

// -----------------------------------------------------------------------
// findLCA — lowest common ancestor (iterative, O(depth))
// -----------------------------------------------------------------------

State* StateMachine::findLCA(State* a, State* b)
{
    if (!a || !b) return nullptr;

    // Equalise depths.
    uint8_t da = depth(a);
    uint8_t db = depth(b);

    while (da > db) { a = a->parent; --da; }
    while (db > da) { b = b->parent; --db; }

    // Walk up together until they meet.
    while (a != b) {
        a = a->parent;
        b = b->parent;
    }
    return a;  // may be nullptr if no common ancestor
}

// -----------------------------------------------------------------------
// depth
// -----------------------------------------------------------------------

uint8_t StateMachine::depth(State* s)
{
    uint8_t d = 0;
    while (s->parent) { s = s->parent; ++d; }
    return d;
}

// -----------------------------------------------------------------------
// exitUpTo — exit from |from| up to (not including) |ancestor|
// -----------------------------------------------------------------------

void StateMachine::exitUpTo(State* from, State* ancestor)
{
    for (State* s = from; s && s != ancestor; s = s->parent) {
        s->exit();
    }
}

// -----------------------------------------------------------------------
// enterDownTo — enter from just below |ancestor| down to |target|
// -----------------------------------------------------------------------

void StateMachine::enterDownTo(State* ancestor, State* target)
{
    // Collect the path from target up to (not including) ancestor.
    State* path[MAX_DEPTH];
    uint8_t count = 0;
    for (State* s = target; s && s != ancestor && count < MAX_DEPTH; s = s->parent) {
        path[count++] = s;
    }
    // Enter in reverse order (parent → child).
    for (int8_t i = static_cast<int8_t>(count) - 1; i >= 0; --i) {
        path[i]->enter();
    }
}

} // namespace hfsm

