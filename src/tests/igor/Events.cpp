#include <iaux/test/iaTest.h>

#include <igor/events/iEventFilesystem.h>
#include <igor/events/iEventKeyboard.h>
#include <igor/events/iEventMouse.h>
#include <igor/events/iEventWindow.h>

#include <sstream>
using namespace igor;

IAUX_TEST(EventTests, BaseConsume)
{
    iEventWindowClose event(nullptr);
    IAUX_EXPECT_TRUE(event.getWindow() == nullptr);
    IAUX_EXPECT_FALSE(event.isConsumed());
    IAUX_EXPECT_TRUE(event.getEventType() == iEventType::iEventWindowClose);
    IAUX_EXPECT_EQUAL(event.getName(), "iEventWindowClose");
    IAUX_EXPECT_TRUE(event.isOfKind(iEventKind::Window));
    IAUX_EXPECT_FALSE(event.isOfKind(iEventKind::Input));
    IAUX_EXPECT_EQUAL(event.getInfo(), "iEventWindowClose");

    // window events are created with cantConsume, so they can't be consumed
    event.consume();
    IAUX_EXPECT_FALSE(event.isConsumed());

    iEventKeyDown consumable(nullptr, iKeyCode::A);
    IAUX_EXPECT_FALSE(consumable.isConsumed());
    consumable.consume();
    IAUX_EXPECT_TRUE(consumable.isConsumed());

    std::wstringstream stream;
    stream << event;
    IAUX_EXPECT_EQUAL(iaString(stream.str().c_str()), "iEventWindowClose");

    iEventWindowOpen open(nullptr);
    open.consume();
    IAUX_EXPECT_FALSE(open.isConsumed());
    IAUX_EXPECT_TRUE(open.getEventType() == iEventType::iEventWindowOpen);
}

IAUX_TEST(EventTests, Dispatch)
{
    iEventKeyDown event(nullptr, iKeyCode::A);
    bool called = false;
    bool wrongTypeCalled = false;

    // wrong type: not called
    IAUX_EXPECT_FALSE(event.dispatch<iEventKeyUp>([&](iEventKeyUp &e) { wrongTypeCalled = true; return true; }));
    IAUX_EXPECT_FALSE(wrongTypeCalled);
    IAUX_EXPECT_FALSE(event.isConsumed());

    // handler returns false: handled but not consumed
    IAUX_EXPECT_FALSE(event.dispatch<iEventKeyDown>([&](iEventKeyDown &e) { called = true; return false; }));
    IAUX_EXPECT_TRUE(called);
    IAUX_EXPECT_FALSE(event.isConsumed());

    // handler returns true: consumed
    IAUX_EXPECT_TRUE(event.dispatch<iEventKeyDown>([&](iEventKeyDown &e) { return e.getKey() == iKeyCode::A; }));
    IAUX_EXPECT_TRUE(event.isConsumed());

    // consumed events are not dispatched again
    called = false;
    IAUX_EXPECT_FALSE(event.dispatch<iEventKeyDown>([&](iEventKeyDown &e) { called = true; return true; }));
    IAUX_EXPECT_FALSE(called);

    // const dispatch never consumes
    const iEventKeyUp up(nullptr, iKeyCode::B);
    called = false;
    IAUX_EXPECT_FALSE(up.dispatch<iEventKeyUp>([&](const iEventKeyUp &e) { called = true; }));
    IAUX_EXPECT_TRUE(called);
    IAUX_EXPECT_FALSE(up.isConsumed());
}

IAUX_TEST(EventTests, Keyboard)
{
    iEventKeyDown down(nullptr, iKeyCode::Space);
    IAUX_EXPECT_TRUE(down.getKey() == iKeyCode::Space);
    IAUX_EXPECT_TRUE(down.isOfKind(iEventKind::Input));
    IAUX_EXPECT_TRUE(down.isOfKind(iEventKind::Keyboard));
    IAUX_EXPECT_FALSE(down.isOfKind(iEventKind::Mouse));
    IAUX_EXPECT_EQUAL(down.getInfo(), "iEventKeyDown[Space]");

    iEventKeyUp up(nullptr, iKeyCode::F1);
    IAUX_EXPECT_TRUE(up.getKey() == iKeyCode::F1);
    IAUX_EXPECT_TRUE(up.getEventType() == iEventType::iEventKeyUp);
    IAUX_EXPECT_TRUE(up.isOfKind(iEventKind::Keyboard));
    IAUX_EXPECT_EQUAL(up.getInfo(), "iEventKeyUp[F1]");

    iEventKeyASCII ascii(nullptr, 'x');
    IAUX_EXPECT_EQUAL(ascii.getChar(), 'x');
    IAUX_EXPECT_TRUE(ascii.getEventType() == iEventType::iEventKeyASCII);
    IAUX_EXPECT_TRUE(ascii.isOfKind(iEventKind::Keyboard));
    IAUX_EXPECT_EQUAL(ascii.getInfo(), "iEventKeyASCII[x]");

    // escape is shown as a space in the info text, but getChar returns it unchanged
    iEventKeyASCII escape(nullptr, 0x1B);
    IAUX_EXPECT_EQUAL(escape.getChar(), 0x1B);
    IAUX_EXPECT_EQUAL(escape.getInfo(), "iEventKeyASCII[ ]");
}

IAUX_TEST(EventTests, Mouse)
{
    const iaVector2f pos(10.0f, 20.0f);

    iEventMouseKeyDown down(nullptr, iKeyCode::MouseLeft, pos);
    IAUX_EXPECT_TRUE(down.getKey() == iKeyCode::MouseLeft);
    IAUX_EXPECT_EQUAL(down.getPosition()._x, 10.0f);
    IAUX_EXPECT_EQUAL(down.getPosition()._y, 20.0f);
    IAUX_EXPECT_TRUE(down.isOfKind(iEventKind::Mouse));
    IAUX_EXPECT_TRUE(down.isOfKind(iEventKind::Input));
    IAUX_EXPECT_FALSE(down.isOfKind(iEventKind::Keyboard));

    iEventMouseKeyUp up(nullptr, iKeyCode::MouseRight, pos);
    IAUX_EXPECT_TRUE(up.getKey() == iKeyCode::MouseRight);
    IAUX_EXPECT_EQUAL(up.getPosition()._y, 20.0f);
    IAUX_EXPECT_TRUE(up.getEventType() == iEventType::iEventMouseKeyUp);

    iEventMouseKeyDoubleClick dbl(nullptr, iKeyCode::MouseMiddle, pos);
    IAUX_EXPECT_TRUE(dbl.getKey() == iKeyCode::MouseMiddle);
    IAUX_EXPECT_EQUAL(dbl.getPosition()._x, 10.0f);
    IAUX_EXPECT_TRUE(dbl.getEventType() == iEventType::iEventMouseKeyDoubleClick);
    IAUX_EXPECT_TRUE(dbl.isOfKind(iEventKind::Mouse));

    iEventMouseWheel wheel(nullptr, -3);
    IAUX_EXPECT_EQUAL(wheel.getWheelDelta(), -3);
    IAUX_EXPECT_TRUE(wheel.getEventType() == iEventType::iEventMouseWheel);
    IAUX_EXPECT_TRUE(wheel.isOfKind(iEventKind::Mouse));

    iEventMouseMove move(nullptr, iaVector2f(1.0f, 2.0f), iaVector2f(3.0f, 4.0f));
    IAUX_EXPECT_EQUAL(move.getLastPosition()._x, 1.0f);
    IAUX_EXPECT_EQUAL(move.getLastPosition()._y, 2.0f);
    IAUX_EXPECT_EQUAL(move.getPosition()._x, 3.0f);
    IAUX_EXPECT_EQUAL(move.getPosition()._y, 4.0f);
    IAUX_EXPECT_TRUE(move.getEventType() == iEventType::iEventMouseMove);
}

IAUX_TEST(EventTests, WindowAndFilesystem)
{
    iEventWindowResize resize(nullptr, 800, 600);
    IAUX_EXPECT_EQUAL(resize.getWidth(), 800);
    IAUX_EXPECT_EQUAL(resize.getHeight(), 600);
    IAUX_EXPECT_TRUE(resize.isOfKind(iEventKind::Window));
    IAUX_EXPECT_TRUE(resize.getEventType() == iEventType::iEventWindowResize);

    iEventFileCreated created("some/file.txt");
    IAUX_EXPECT_EQUAL(created.getPath(), "some/file.txt");
    IAUX_EXPECT_TRUE(created.isOfKind(iEventKind::Filesystem));
    IAUX_EXPECT_TRUE(created.getEventType() == iEventType::iEventFileCreated);

    iEventFileDeleted deleted("some/file.txt");
    IAUX_EXPECT_EQUAL(deleted.getPath(), "some/file.txt");
    IAUX_EXPECT_TRUE(deleted.getEventType() == iEventType::iEventFileDeleted);

    iEventFolderDeleted folder("some/folder");
    IAUX_EXPECT_EQUAL(folder.getPath(), "some/folder");
    IAUX_EXPECT_TRUE(folder.getEventType() == iEventType::iEventFolderDeleted);

    iEventFileMovedFrom movedFrom("from.txt");
    IAUX_EXPECT_EQUAL(movedFrom.getPath(), "from.txt");
    IAUX_EXPECT_TRUE(movedFrom.getEventType() == iEventType::iEventFileMovedFrom);

    iEventFileMovedTo movedTo("to.txt");
    IAUX_EXPECT_EQUAL(movedTo.getPath(), "to.txt");
    IAUX_EXPECT_TRUE(movedTo.getEventType() == iEventType::iEventFileMovedTo);

    iEventFileChanged changed("changed.txt");
    IAUX_EXPECT_EQUAL(changed.getPath(), "changed.txt");
    IAUX_EXPECT_TRUE(changed.getEventType() == iEventType::iEventFileChanged);
    IAUX_EXPECT_TRUE(changed.isOfKind(iEventKind::Filesystem));
    IAUX_EXPECT_FALSE(changed.isOfKind(iEventKind::Window));
}
