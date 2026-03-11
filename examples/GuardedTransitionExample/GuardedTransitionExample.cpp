// HFSM Example 2 — Guarded Transitions
//
// Three states: Locked, Unlocked, Alarm.
// A KEY event transitions Locked → Unlocked only if the key code is correct.
// A wrong key triggers Locked → Alarm.
// RESET always returns to Locked.

#include <Arduino.h>
#include <HFSM.h>

using namespace hfsm;

// ----- Event types -----
enum : uint16_t {
    EVT_KEY   = 1,
    EVT_RESET = 2
};

// ----- Secret code stored in event data -----
static const uint32_t CORRECT_CODE = 1234;

// ----- Guard functions -----
bool guardCorrectKey(const Event& e) { return e.data == CORRECT_CODE; }
bool guardWrongKey(const Event& e)   { return e.data != CORRECT_CODE; }

// ----- Forward declarations -----
class LockedState;
class UnlockedState;
class AlarmState;

// ----- States -----

class LockedState : public State {
public:
    LockedState() : State(nullptr, "Locked") {}
    void enter() override  { Serial.println(F("[Locked] enter")); }
    void exit()  override  { Serial.println(F("[Locked] exit")); }
    const Transition* transitions() const override;
    uint8_t transitionCount() const override;
};

class UnlockedState : public State {
public:
    UnlockedState() : State(nullptr, "Unlocked") {}
    void enter() override  { Serial.println(F("[Unlocked] enter — access granted")); }
    void exit()  override  { Serial.println(F("[Unlocked] exit")); }
    const Transition* transitions() const override;
    uint8_t transitionCount() const override;
};

class AlarmState : public State {
public:
    AlarmState() : State(nullptr, "Alarm") {}
    void enter() override  { Serial.println(F("[Alarm] enter — INTRUDER!")); }
    void exit()  override  { Serial.println(F("[Alarm] exit")); }
    const Transition* transitions() const override;
    uint8_t transitionCount() const override;
};

// ----- Static instances -----
LockedState   lockedState;
UnlockedState unlockedState;
AlarmState    alarmState;

// ----- Transition tables -----
// Order matters: first matching guard wins.
static const Transition lockedTransitions[] PROGMEM = {
    { EVT_KEY, guardCorrectKey, &unlockedState },
    { EVT_KEY, guardWrongKey,   &alarmState    }
};

static const Transition unlockedTransitions[] PROGMEM = {
    { EVT_RESET, nullptr, &lockedState }
};

static const Transition alarmTransitions[] PROGMEM = {
    { EVT_RESET, nullptr, &lockedState }
};

const Transition* LockedState::transitions() const   { return lockedTransitions; }
uint8_t LockedState::transitionCount() const         { return sizeof(lockedTransitions) / sizeof(Transition); }

const Transition* UnlockedState::transitions() const { return unlockedTransitions; }
uint8_t UnlockedState::transitionCount() const       { return sizeof(unlockedTransitions) / sizeof(Transition); }

const Transition* AlarmState::transitions() const    { return alarmTransitions; }
uint8_t AlarmState::transitionCount() const          { return sizeof(alarmTransitions) / sizeof(Transition); }

// ----- State machine -----
StateMachine fsm;

void setup()
{
    Serial.begin(115200);
    delay(500);
    Serial.println(F("\n--- Guarded Transition Example ---"));
    fsm.begin(&lockedState);
}

void loop()
{
    static unsigned long last = 0;
    static uint8_t step = 0;

    if (millis() - last >= 3000) {
        last = millis();
        switch (step++ % 3) {
            case 0:
                Serial.println(F("\n>> KEY wrong code (9999)"));
                fsm.dispatch(Event(EVT_KEY, 9999));
                break;
            case 1:
                Serial.println(F("\n>> RESET"));
                fsm.dispatch(Event(EVT_RESET));
                break;
            case 2:
                Serial.println(F("\n>> KEY correct code (1234)"));
                fsm.dispatch(Event(EVT_KEY, CORRECT_CODE));
                break;
        }
    }
    fsm.update();
}

