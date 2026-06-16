# HFSM — Hierarchical Finite State Machine for Arduino

A lightweight, deterministic hierarchical finite state machine library designed for embedded microcontrollers. Zero dynamic allocation, PROGMEM-friendly transition tables, and correct LCA-based hierarchical transitions.

## Features

- **Hierarchical states** — states form a tree via parent pointers; events bubble from child to parent
- **Guarded transitions** — transitions fire only when an event matches *and* a guard predicate returns true
- **PROGMEM transition tables** — `const` transition arrays stored in flash, read field-by-field via `pgm_read_word`/`pgm_read_ptr`
- **LCA-based transitions** — exits from current state up to the lowest common ancestor, then enters down to the target (deterministic ordering)
- **Entry / exit actions** — virtual `enter()` and `exit()` hooks called during transitions
- **Periodic update hook** — virtual `update()` called each `loop()` iteration for the active state
- **State change listener** — optional callback fired on every transition with the previous state, new state, and triggering event
- **No heap allocation** — all states and transitions are statically allocated
- **No STL dependencies** — plain C++ with `stdint.h` only
- **Arduino `loop()` compatible** — cooperative, non-blocking design

## Installation

Copy the `lib/HFSM/` folder into your Arduino `libraries/` directory, or use it directly as a PlatformIO library under `lib/`.

Include the library with a single header:

```cpp
#include <HFSM.h>
```

All types live in the `hfsm` namespace.

## Classes

### `Event`

Lightweight value type carrying an event identifier and optional payload.

```cpp
struct Event {
    uint16_t type;   // Application-defined event identifier
    uint32_t data;   // Optional payload (sensor value, flags, etc.)

    Event();
    Event(uint16_t type);
    Event(uint16_t type, uint32_t data);
};
```

### `State`

Base class for all states. Derive from this and override the hooks you need.

```cpp
class State {
public:
    State* parent;       // Parent in the hierarchy (nullptr for root)
    const char* name;    // Debug label (optional)

    State(State* parent = nullptr, const char* name = nullptr);

    virtual void enter();                          // Called on state entry
    virtual void exit();                           // Called on state exit
    virtual void update();                         // Called each loop() tick
    virtual bool handleEvent(const Event& e);      // Manual handler (return true if consumed)

    virtual const Transition* transitions() const; // PROGMEM transition table
    virtual uint8_t transitionCount() const;       // Number of table entries
};
```

### `Transition`

Describes a guarded transition from one state to another.

```cpp
typedef bool (*GuardFunc)(const Event&);

struct Transition {
    uint16_t  event;   // Event type that triggers this transition
    GuardFunc guard;   // Guard predicate (nullptr = always true)
    State*    target;  // Destination state
};
```

Transition tables should be declared as `const` arrays with `PROGMEM`:

```cpp
static const Transition myTransitions[] PROGMEM = {
    { EVT_START, nullptr,       &runningState },
    { EVT_ARM,   guardBattOk,   &armedState   },
};
```

### `StateChangeListener`

Optional callback invoked after every state change.

```cpp
typedef void (*StateChangeListener)(State* previous, State* next, const Event* e);
```

| Parameter | Description |
|---|---|
| `previous` | State that was active before the transition (`nullptr` on the first `begin()` call) |
| `next` | State that is now active |
| `e` | Pointer to the event that triggered the transition, or `nullptr` if the transition was not event-driven (`begin()` or a direct `transition()` call) |

### `StateMachine`

The orchestrator that tracks the current state and dispatches events.

```cpp
class StateMachine {
public:
    // listener is optional — omit or pass nullptr to disable notifications
    explicit StateMachine(StateChangeListener listener = nullptr);

    void   begin(State* initialState);    // Set initial state, enter from root down
    void   dispatch(const Event& e);      // Dispatch event with bubbling
    void   transition(State* target);     // Perform LCA-based transition
    void   update();                      // Call current state's update()
    State* current() const;               // Query active state
};
```

## How It Works

### Event Dispatch

When `dispatch()` is called, the engine walks up the hierarchy starting from the current leaf state:

1. **Evaluate the transition table** — iterate the state's `const Transition[]` array (PROGMEM-safe). If an entry's event type matches *and* the guard passes (or is `nullptr`), fire the transition and stop.
2. **Call `handleEvent()`** — if no transition matched, call the state's manual handler. If it returns `true`, the event is consumed.
3. **Bubble up** — if still unhandled, repeat from step 1 with the parent state.
4. If the root is reached without handling, the event is silently ignored.

### Hierarchical Transitions (LCA)

When transitioning between states, the engine computes the **Lowest Common Ancestor** of the current and target states:

1. **Exit** from the current state upward to (but not including) the LCA — child exits before parent.
2. **Enter** from just below the LCA down to the target — parent enters before child.

Example with this hierarchy:

```
Root
 ├─ Gameplay
 │   ├─ Idle
 │   └─ Countdown
 └─ Admin
```

**Countdown → Admin:**  `exit Countdown → exit Gameplay → enter Admin`

**Admin → Idle:**  `exit Admin → enter Gameplay → enter Idle`

**Idle → Countdown** (same parent):  `exit Idle → enter Countdown`

### `begin()` Entry Order

`begin()` enters the full ancestor chain from root down to the initial state:

```
begin(&idleState)  →  enter Root → enter Gameplay → enter Idle
```

## Usage

### 1. Define Events

```cpp
enum : uint16_t {
    EVT_BUTTON  = 1,
    EVT_TIMEOUT = 2,
};
```

### 2. Define States

```cpp
class IdleState : public hfsm::State {
public:
    IdleState(State* parent) : State(parent, "Idle") {}
    void enter() override { Serial.println(F("Entering Idle")); }
    void exit() override  { Serial.println(F("Leaving Idle")); }
    const hfsm::Transition* transitions() const override;
    uint8_t transitionCount() const override;
};
```

### 3. Allocate States and Wire Hierarchy

```cpp
RootState     rootState;
GameplayState gameplayState(&rootState);
IdleState     idleState(&gameplayState);
ActiveState   activeState(&gameplayState);
```

### 4. Define Transition Tables

```cpp
static const hfsm::Transition idleTransitions[] PROGMEM = {
    { EVT_BUTTON, nullptr, &activeState }
};

const hfsm::Transition* IdleState::transitions() const {
    return idleTransitions;
}
uint8_t IdleState::transitionCount() const {
    return sizeof(idleTransitions) / sizeof(hfsm::Transition);
}
```

### 5. Define Guard Functions

Guards are plain function pointers. A `nullptr` guard means "always true".

```cpp
bool guardBatteryOk(const hfsm::Event& e) {
    return analogRead(A0) > 512;
}

static const hfsm::Transition armedTransitions[] PROGMEM = {
    { EVT_ARM, guardBatteryOk, &armedState },
    { EVT_ARM, nullptr,        &errorState },  // fallback if battery low
};
```

Order matters — the first matching entry wins.

### 6. Optionally Define a State Change Listener

The listener is a plain function called after every transition. The `e` parameter is `nullptr` when the change was not triggered by an event.

```cpp
void onStateChange(hfsm::State* prev, hfsm::State* next, const hfsm::Event* e) {
    Serial.print(prev ? prev->name : "none");
    Serial.print(F(" -> "));
    Serial.print(next ? next->name : "none");
    if (e) {
        Serial.print(F("  [event type="));
        Serial.print(e->type);
        Serial.print(F("]"));
    }
    Serial.println();
}
```

### 7. Run the State Machine

Pass the listener to the constructor (or omit it entirely — the argument defaults to `nullptr`).

```cpp
hfsm::StateMachine fsm(onStateChange);   // with listener
// hfsm::StateMachine fsm;              // without listener — also valid

void setup() {
    Serial.begin(115200);
    fsm.begin(&idleState);               // fires listener: nullptr -> Idle, e=nullptr
}

void loop() {
    // Poll your event sources
    if (buttonPressed()) {
        fsm.dispatch(hfsm::Event(EVT_BUTTON));  // fires listener with &event on transition
    }

    // Periodic state processing
    fsm.update();
}
```

## Configuration

| Constant | Default | Description |
|---|---|---|
| `hfsm::MAX_DEPTH` | `8` | Maximum hierarchy depth for LCA computation. Increase if your state tree is deeper than 8 levels. |

## Memory Footprint

On a 32-bit MCU (ESP8266):

| Item | Size |
|---|---|
| `Event` | 8 bytes |
| `Transition` | 8 bytes (in flash with PROGMEM) |
| `State` (base) | ~16 bytes (vtable ptr + parent ptr + name ptr) |
| `StateMachine` (no listener) | 4 bytes (one state pointer) |
| `StateMachine` (with listener) | 8 bytes (state pointer + function pointer) |

The library adds approximately 72–132 bytes of RAM and 2–3 KB of flash over the bare Arduino framework.

## Examples

Three complete examples are included under `examples/`:

| Example | Description |
|---|---|
| `SimpleExample` | Two states (On/Off) toggling on a button event |
| `GuardedTransitionExample` | Locked/Unlocked/Alarm with guard predicates checking a key code |
| `HierarchyExample` | Five-state hierarchy demonstrating LCA transitions and event bubbling |

Build any example with PlatformIO:

```bash
pio run -e example_simple
pio run -e example_guarded
pio run -e example_hierarchy
```

## License

MIT

