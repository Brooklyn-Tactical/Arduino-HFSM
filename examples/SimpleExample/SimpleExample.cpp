// HFSM Example 1 — Simple two-state FSM
//
// Demonstrates basic state transitions without guards.
// Two states (On / Off) toggle on a BUTTON_PRESS event.
// Run and observe Serial output to see enter/exit calls.

#include <Arduino.h>
#include <HFSM.h>

using namespace hfsm;

// ----- Event types -----
enum : uint16_t {
    EVT_BUTTON_PRESS = 1
};

// ----- Forward declarations -----
class OnState;
class OffState;

// ----- State instances (static allocation) -----
// Defined after classes so we can reference them.

// ----- States -----

class OffState : public State {
public:
    OffState() : State(nullptr, "Off") {}

    void enter() override {
        Serial.println(F("[Off] enter"));
    }
    void exit() override {
        Serial.println(F("[Off] exit"));
    }

    // Transition table provided below.
    const Transition* transitions() const override;
    uint8_t transitionCount() const override;
};

class OnState : public State {
public:
    OnState() : State(nullptr, "On") {}

    void enter() override {
        Serial.println(F("[On] enter"));
    }
    void exit() override {
        Serial.println(F("[On] exit"));
    }

    const Transition* transitions() const override;
    uint8_t transitionCount() const override;
};

// ----- Static instances -----
OffState offState;
OnState  onState;

// ----- Transition tables (const — flash-friendly) -----
static const Transition offTransitions[] PROGMEM = {
    { EVT_BUTTON_PRESS, nullptr, &onState }
};

static const Transition onTransitions[] PROGMEM = {
    { EVT_BUTTON_PRESS, nullptr, &offState }
};

const Transition* OffState::transitions() const { return offTransitions; }
uint8_t OffState::transitionCount() const { return sizeof(offTransitions) / sizeof(Transition); }

const Transition* OnState::transitions() const { return onTransitions; }
uint8_t OnState::transitionCount() const { return sizeof(onTransitions) / sizeof(Transition); }

// ----- State machine -----
StateMachine fsm;

void setup()
{
    Serial.begin(115200);
    delay(500);
    Serial.println(F("\n--- Simple HFSM Example ---"));

    fsm.begin(&offState);
}

void loop()
{
    // Simulate a button press every 2 seconds.
    static unsigned long lastPress = 0;
    if (millis() - lastPress >= 2000) {
        lastPress = millis();
        Serial.println(F("\n>> BUTTON_PRESS"));
        fsm.dispatch(Event(EVT_BUTTON_PRESS));
    }

    fsm.update();
}

