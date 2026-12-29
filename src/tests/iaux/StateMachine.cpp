#include <iaux/iaux.h>
#include <iaux/test/iaTest.h>

#include <iaux/statemachine/iaState.h>
#include <iaux/statemachine/iaStateMachine.h>
using namespace iaux;

IAUX_TEST(StateMachineTests, StateBasics)
{
    iaState s1(L"Idle");
    iaState s2(L"Running");

    IAUX_EXPECT_EQUAL(s1.getName(), L"Idle");
    IAUX_EXPECT_EQUAL(s2.getName(), L"Running");
    IAUX_EXPECT_NOT_EQUAL(s1.getID(), IGOR_INVALID_ID);
    IAUX_EXPECT_NOT_EQUAL(s2.getID(), IGOR_INVALID_ID);
    IAUX_EXPECT_NOT_EQUAL(s1.getID(), s2.getID());
}

IAUX_TEST(StateMachineTests, ValidityAndInitialState)
{
    iaStateMachine sm;
    IAUX_EXPECT_FALSE(sm.isValid());

    iaStateID idle = sm.addState(L"Idle");
    IAUX_EXPECT_FALSE(sm.isValid());

    sm.setInitialState(idle);
    IAUX_EXPECT_TRUE(sm.isValid());
    IAUX_EXPECT_EQUAL(sm.getInitialState(), idle);

    sm.start();
    IAUX_EXPECT_EQUAL(sm.getCurrentState(), idle);
}

IAUX_TEST(StateMachineTests, TransitionsAndGates)
{
    iaStateMachine sm;
    iaStateID idle = sm.addState(L"Idle");
    iaStateID walk = sm.addState(L"Walk");
    iaStateID run = sm.addState(L"Run");
    sm.setInitialState(idle);

    iaTransitionID tIdleToWalk = sm.addTransition(idle, walk);
    iaTransitionID tWalkToRun = sm.addTransition(walk, run);

    auto idleOut = sm.getOutgoingTransitions(idle);
    IAUX_EXPECT_EQUAL(idleOut.size(), static_cast<size_t>(1));
    IAUX_EXPECT_EQUAL(idleOut[0], tIdleToWalk);

    auto walkOut = sm.getOutgoingTransitions(walk);
    IAUX_EXPECT_EQUAL(walkOut.size(), static_cast<size_t>(1));
    IAUX_EXPECT_EQUAL(walkOut[0], tWalkToRun);

    auto runOut = sm.getOutgoingTransitions(run);
    IAUX_EXPECT_EQUAL(runOut.size(), static_cast<size_t>(0));

    sm.activateGate(tIdleToWalk, 0);
    sm.activateGate(tIdleToWalk, 1);
    sm.deactivateGate(tIdleToWalk, 1);
    sm.closeGate(tIdleToWalk, 0);
    sm.resetGates(tIdleToWalk);

    sm.start();
    IAUX_EXPECT_EQUAL(sm.getCurrentState(), idle);

    // Closed active gate stays in Idle
    IAUX_EXPECT_TRUE(sm.update() == iaStateMachine::iaEvent::NoChange);
    IAUX_EXPECT_EQUAL(sm.getCurrentState(), idle);

    // Opening a deactivated gate does not trigger transition
    sm.openGate(tIdleToWalk, 1);
    IAUX_EXPECT_TRUE(sm.update() == iaStateMachine::iaEvent::NoChange);
    IAUX_EXPECT_EQUAL(sm.getCurrentState(), idle);

    // Opening active gate on state machine immediately transitions Idle -> Walk
    sm.openGate(tIdleToWalk, 0);
    IAUX_EXPECT_EQUAL(sm.getCurrentState(), walk);

    // Self-transition Walk -> Walk stays in Walk and resets gates
    iaTransitionID tWalkSelf = sm.addTransition(walk, walk);
    sm.activateGate(tWalkSelf, 0);
    sm.openGate(tWalkSelf, 0);
    IAUX_EXPECT_EQUAL(sm.getCurrentState(), walk);
    IAUX_EXPECT_TRUE(sm.update() == iaStateMachine::iaEvent::NoChange);

    // Transition Walk -> Run
    sm.activateGate(tWalkToRun, 0);
    sm.openGate(tWalkToRun, 0);
    IAUX_EXPECT_EQUAL(sm.getCurrentState(), run);
}
