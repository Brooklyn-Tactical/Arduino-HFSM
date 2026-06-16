// HFSM Example 4 — StateChangeListener
//
// Demonstrates the optional StateChangeListener callback.
//
// The listener is fired after every state change regardless of cause:
//   - begin()       : previous = nullptr, e = nullptr
//   - dispatch()    : previous = prior state, e = pointer to triggering event
//   - transition()  : previous = prior state, e = nullptr
//
// Hierarchy used:
//   (none — three flat states for clarity)
//
//   Standby --EVT_START--> Running --EVT_PAUSE--> Paused
//      ▲                                             │
//      └──────────────── EVT_STOP ───────────────────┘
//
// Expected Serial output:
//
//   [listener] none -> Standby  (no event)
//   >> EVT_START dispatched
//   [listener] Standby -> Running  (event type=1)
//   >> EVT_PAUSE dispatched
//   [listener] Running -> Paused  (event type=2)
//   >> EVT_STOP dispatched
//   [listener] Paused -> Standby  (event type=3)
//   >> direct transition() call
//   [listener] Standby -> Running  (no event)

#include <Arduino.h>
#include <HFSM.h>

using namespace hfsm;

// ----- Event types -----
enum : uint16_t {
    EVT_START = 1,
    EVT_PAUSE = 2,
    EVT_STOP  = 3
};

// ----- Forward declarations -----
class StandbyState;
class RunningState;
class PausedState;

// ----- States -----

class StandbyState : public State {
public:
    StandbyState() : State(nullptr, "Standby") {}
    void enter() override { Serial.println(F("  [Standby] enter")); }
    void exit()  override { Serial.println(F("  [Standby] exit")); }
    const Transition* transitions() const override;
    uint8_t transitionCount() const override;
};

class RunningState : public State {
public:
    RunningState() : State(nullptr, "Running") {}
    void enter() override { Serial.println(F("  [Running] enter")); }
    void exit()  override { Serial.println(F("  [Running] exit")); }
    const Transition* transitions() const override;
    uint8_t transitionCount() const override;
};

class PausedState : public State {
public:
    PausedState() : State(nullptr, "Paused") {}
    void enter() override { Serial.println(F("  [Paused] enter")); }
    void exit()  override { Serial.println(F("  [Paused] exit")); }
    const Transition* transitions() const override;
    uint8_t transitionCount() const override;
};

// ----- Static instances -----
StandbyState standbyState;
RunningState runningState;
PausedState  pausedState;

// ----- Transition tables (const — flash-friendly) -----
static const Transition standbyTransitions[] PROGMEM = {
    { EVT_START, nullptr, &runningState }
};

static const Transition runningTransitions[] PROGMEM = {
    { EVT_PAUSE, nullptr, &pausedState  },
    { EVT_STOP,  nullptr, &standbyState }
};

static const Transition pausedTransitions[] PROGMEM = {
    { EVT_STOP,  nullptr, &standbyState }
};

const Transition* StandbyState::transitions() const { return standbyTransitions; }
uint8_t StandbyState::transitionCount() const { return sizeof(standbyTransitions) / sizeof(Transition); }

const Transition* RunningState::transitions() const { return runningTransitions; }
uint8_t RunningState::transitionCount() const { return sizeof(runningTransitions) / sizeof(Transition); }

const Transition* PausedState::transitions() const { return pausedTransitions; }
uint8_t PausedState::transitionCount() const { return sizeof(pausedTransitions) / sizeof(Transition); }

// ----- StateChangeListener -----
//
// Called after every transition.
// previous  — the state just left  (nullptr on the first begin() call)
// next      — the state just entered
// e         — event that caused the change, or nullptr if not event-driven
void onStateChange(State* previous, State* next, const Event* e)
{
    Serial.print(F("[listener] "));
    Serial.print(previous ? previous->name : "none");
    Serial.print(F(" -> "));
    Serial.print(next     ? next->name     : "none");

    if (e) {
        Serial.print(F("  (event type="));
        Serial.print(e->type);
        Serial.print(F(")"));
    } else {
        Serial.print(F("  (no event)"));
    }
    Serial.println();
}

// ----- State machine — listener registered at construction -----
StateMachine fsm(onStateChange);

void setup()
{
    Serial.begin(115200);
    delay(500);
    Serial.println(F("\n--- StateChangeListener Example ---\n"));

    // begin() fires listener with (nullptr, &standbyState, nullptr)
    fsm.begin(&standbyState);
}

void loop()
{
    static unsigned long last = 0;
    static uint8_t step = 0;

    if (millis() - last >= 3000) {
        last = millis();
        switch (step++) {
            case 0:
                Serial.println(F("\n>> EVT_START dispatched"));
                fsm.dispatch(Event(EVT_START));          // listener receives &event
                break;
            case 1:
                Serial.println(F("\n>> EVT_PAUSE dispatched"));
                fsm.dispatch(Event(EVT_PAUSE));          // listener receives &event
                break;
            case 2:
                Serial.println(F("\n>> EVT_STOP dispatched"));
                fsm.dispatch(Event(EVT_STOP));           // listener receives &event
                break;
            case 3:
                Serial.println(F("\n>> direct transition() call"));
                fsm.transition(&runningState);           // listener receives nullptr for e
                break;
            default:
                break;
        }
    }

    fsm.update();
}
