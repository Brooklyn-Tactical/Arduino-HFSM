// HFSM Example 3 — Hierarchical States with LCA Transitions
//
// Hierarchy:
//   Root
//    ├─ Gameplay  (parent = Root)
//    │   ├─ Idle       (parent = Gameplay)
//    │   └─ Countdown  (parent = Gameplay)
//    └─ Admin     (parent = Root)
//
// Transitions demonstrated:
//   Idle → Countdown   (same parent — only Idle exits, Countdown enters)
//   Countdown → Admin  (cross-branch — exit Countdown, exit Gameplay, enter Admin)
//   Admin → Idle       (cross-branch — exit Admin, enter Gameplay, enter Idle)
//
// Watch Serial output to verify correct exit/entry ordering.

#include <Arduino.h>
#include <HFSM.h>

using namespace hfsm;

// ----- Event types -----
enum : uint16_t {
    EVT_START     = 1,
    EVT_TIMEOUT   = 2,
    EVT_ADMIN     = 3,
    EVT_EXIT_ADMIN = 4
};

// ----- Forward declarations -----
class RootState;
class GameplayState;
class IdleState;
class CountdownState;
class AdminState;

// ----- State classes -----

class RootState : public State {
public:
    RootState() : State(nullptr, "Root") {}
    void enter() override { Serial.println(F("  >> enter Root")); }
    void exit()  override { Serial.println(F("  << exit  Root")); }
};

class GameplayState : public State {
public:
    GameplayState(State* p) : State(p, "Gameplay") {}
    void enter() override { Serial.println(F("  >> enter Gameplay")); }
    void exit()  override { Serial.println(F("  << exit  Gameplay")); }

    // Gameplay handles EVT_ADMIN — demonstrates event bubbling.
    // If Idle or Countdown don't handle it, it bubbles here.
    const Transition* transitions() const override;
    uint8_t transitionCount() const override;
};

class IdleState : public State {
public:
    IdleState(State* p) : State(p, "Idle") {}
    void enter() override { Serial.println(F("  >> enter Idle")); }
    void exit()  override { Serial.println(F("  << exit  Idle")); }
    const Transition* transitions() const override;
    uint8_t transitionCount() const override;
};

class CountdownState : public State {
public:
    CountdownState(State* p) : State(p, "Countdown") {}
    void enter() override { Serial.println(F("  >> enter Countdown")); }
    void exit()  override { Serial.println(F("  << exit  Countdown")); }
    const Transition* transitions() const override;
    uint8_t transitionCount() const override;
};

class AdminState : public State {
public:
    AdminState(State* p) : State(p, "Admin") {}
    void enter() override { Serial.println(F("  >> enter Admin")); }
    void exit()  override { Serial.println(F("  << exit  Admin")); }
    const Transition* transitions() const override;
    uint8_t transitionCount() const override;
};

// ----- Static instances (hierarchy wired via constructor) -----
RootState      rootState;
GameplayState  gameplayState(&rootState);
IdleState      idleState(&gameplayState);
CountdownState countdownState(&gameplayState);
AdminState     adminState(&rootState);

// ----- Transition tables -----
static const Transition idleTransitions[] PROGMEM = {
    { EVT_START, nullptr, &countdownState }
};

static const Transition countdownTransitions[] PROGMEM = {
    { EVT_TIMEOUT, nullptr, &idleState }
};

// Gameplay catches EVT_ADMIN — bubbled up from children.
static const Transition gameplayTransitions[] PROGMEM = {
    { EVT_ADMIN, nullptr, &adminState }
};

static const Transition adminTransitions[] PROGMEM = {
    { EVT_EXIT_ADMIN, nullptr, &idleState }
};

// ----- Wire tables to states -----
const Transition* IdleState::transitions() const      { return idleTransitions; }
uint8_t IdleState::transitionCount() const            { return sizeof(idleTransitions) / sizeof(Transition); }

const Transition* CountdownState::transitions() const { return countdownTransitions; }
uint8_t CountdownState::transitionCount() const       { return sizeof(countdownTransitions) / sizeof(Transition); }

const Transition* GameplayState::transitions() const  { return gameplayTransitions; }
uint8_t GameplayState::transitionCount() const        { return sizeof(gameplayTransitions) / sizeof(Transition); }

const Transition* AdminState::transitions() const     { return adminTransitions; }
uint8_t AdminState::transitionCount() const           { return sizeof(adminTransitions) / sizeof(Transition); }

// ----- State machine -----
StateMachine fsm;

void setup()
{
    Serial.begin(115200);
    delay(500);
    Serial.println(F("\n--- Hierarchy Example ---"));
    Serial.println(F("\nbegin(Idle):"));
    fsm.begin(&idleState);
}

void loop()
{
    static unsigned long last = 0;
    static uint8_t step = 0;

    if (millis() - last >= 3000) {
        last = millis();
        switch (step++) {
            case 0:
                Serial.println(F("\n[1] Idle -> Countdown  (same parent)"));
                fsm.dispatch(Event(EVT_START));
                break;
            case 1:
                Serial.println(F("\n[2] Countdown -> Admin  (cross-branch)"));
                fsm.dispatch(Event(EVT_ADMIN));
                break;
            case 2:
                Serial.println(F("\n[3] Admin -> Idle  (cross-branch)"));
                fsm.dispatch(Event(EVT_EXIT_ADMIN));
                break;
            default:
                break;  // done
        }
    }
    fsm.update();
}

