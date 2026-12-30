#include "MainWindow.h"
#include "FileHandler.h"

#include <QAbstractButton>
#include <QAbstractItemModelTester>
#include <QApplication>
#include <QFileDialog>
#include <QLineEdit>
#include <QMessageBox>
#include <QStatusBar>
#include <QTableView>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>



namespace {
// Schedule the click inside the modal dialog's event loop.
void answerPrompt(QMessageBox::StandardButton answer)
{
    QTimer::singleShot(0, qApp, [answer] {
        auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
        QVERIFY(box);
        QVERIFY(box->button(answer));
        box->button(answer)->click();
    });
}
}

class WindowTests : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void startupCancellation();
    void tableModelContract();
    void saveAsCancellation();
    void keyboardEditing();
    void unsavedChanges();
    void failedSaveBlocksClose();
};

void WindowTests::initTestCase()
{
    QApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
}

void WindowTests::startupCancellation()
{
    MainWindow window;
    window.show();
    QTimer::singleShot(0, &window, [] {
        auto *dialog = qobject_cast<QFileDialog *>(QApplication::activeModalWidget());
        QVERIFY(dialog);
        dialog->reject();
    });
    window.openAtStartup({});
    QVERIFY(window.isVisible());
    QCOMPARE(window.findChild<QTableView *>()->model()->rowCount(), 0);
    QVERIFY(!window.isWindowModified());
    QVERIFY(window.close());
}

void WindowTests::tableModelContract()
{
    // Qt's model tester also checks GUI roles, including pixmaps.
    ByteModel model;
    QAbstractItemModelTester tester(&model, QAbstractItemModelTester::FailureReportingMode::QtTest);
    model.replaceBytes(QByteArray::fromHex("0041ff"));
    QVERIFY(model.setData(model.index(1, ByteModel::Binary), "11110000"));
    model.replaceBytes({});
}

void WindowTests::saveAsCancellation()
{
    QTemporaryDir directory("save-as-XXXXXX");
    QVERIFY(directory.isValid());
    const QString path = directory.filePath("source.bin");
    QString error;
    QVERIFY(FileHandler::write(path, "A", error));
    MainWindow window;
    window.show();
    window.openAtStartup(path);
    auto *table = window.findChild<QTableView *>();
    QTRY_VERIFY(table->hasFocus());
    QVERIFY(table->model()->setData(table->currentIndex(), "42"));
    bool cancelled = false;
    QTimer::singleShot(0, &window, [&cancelled] {
        auto *dialog = qobject_cast<QFileDialog *>(QApplication::activeModalWidget());
        QVERIFY(dialog);
        QCOMPARE(dialog->acceptMode(), QFileDialog::AcceptSave);
        cancelled = true;
        dialog->reject();
    });
    QTest::keyClick(table, Qt::Key_S, Qt::ControlModifier | Qt::ShiftModifier);
    QVERIFY(cancelled);
    QVERIFY(window.isWindowModified());
    QCOMPARE(table->currentIndex().data().toString(), QStringLiteral("42"));
    QByteArray saved;
    QVERIFY(FileHandler::read(path, saved, error));
    QCOMPARE(saved, QByteArray("A"));
    answerPrompt(QMessageBox::Discard);
    QVERIFY(window.close());
}

void WindowTests::keyboardEditing()
{
    QTemporaryDir directory("keyboard-XXXXXX");
    QVERIFY(directory.isValid());
    const QString path = directory.filePath("sample.bin");
    QString error;
    QVERIFY(FileHandler::write(path, "A", error));

    MainWindow window;
    window.show();
    window.openAtStartup(path);
    auto *table = window.findChild<QTableView *>();
    QVERIFY(table);
    QTRY_VERIFY(table->hasFocus());
    const auto hex = table->model()->index(0, ByteModel::Hex);
    QCOMPARE(table->currentIndex(), hex);
    QTest::keyClick(table, Qt::Key_F2);
    auto *edit = qobject_cast<QLineEdit *>(QApplication::focusWidget());
    QVERIFY(edit);
    QTest::keyClicks(edit, "GG");
    QTest::keyClick(edit, Qt::Key_Return);
    QTRY_VERIFY(window.statusBar()->currentMessage().contains("rejected"));
    QCOMPARE(hex.data().toString(), QStringLiteral("41"));
    QVERIFY(!window.isWindowModified());

    QTest::keyClick(table, Qt::Key_F2);
    edit = qobject_cast<QLineEdit *>(QApplication::focusWidget());
    QVERIFY(edit);
    QTest::keyClicks(edit, "100");
    QTest::keyClick(edit, Qt::Key_S, Qt::ControlModifier);
    QVERIFY(window.statusBar()->currentMessage().contains("rejected"));
    QCOMPARE(hex.data().toString(), QStringLiteral("41"));

    QTest::keyClick(table, Qt::Key_F2);
    edit = qobject_cast<QLineEdit *>(QApplication::focusWidget());
    QVERIFY(edit);
    QTest::keyClicks(edit, "42");
    QTest::keyClick(edit, Qt::Key_S, Qt::ControlModifier);
    QByteArray saved;
    QVERIFY(FileHandler::read(path, saved, error));
    QCOMPARE(saved, QByteArray("B"));
    QCOMPARE(table->model()->index(0, ByteModel::Character).data().toString(), QStringLiteral("B"));
    QVERIFY(!window.isWindowModified());
    QVERIFY(window.close());
}

void WindowTests::unsavedChanges()
{
    QTemporaryDir directory("prompts-XXXXXX");
    QVERIFY(directory.isValid());
    const QString first = directory.filePath("first.bin");
    const QString second = directory.filePath("second.bin");
    QString error;
    QVERIFY(FileHandler::write(first, "1", error));
    QVERIFY(FileHandler::write(second, "2", error));

    MainWindow window;
    window.show();
    window.openAtStartup(first);
    auto *model = window.findChild<QTableView *>()->model();
    QVERIFY(model->setData(model->index(0, ByteModel::Character), "X"));
    QVERIFY(window.isWindowModified());
    answerPrompt(QMessageBox::Cancel);
    window.openAtStartup(second);
    QCOMPARE(model->index(0, ByteModel::Character).data().toString(), QStringLiteral("X"));
    QVERIFY(window.isWindowModified());
    answerPrompt(QMessageBox::Save);
    window.openAtStartup(second);
    QVERIFY(!window.isWindowModified());
    QCOMPARE(model->index(0, ByteModel::Character).data().toString(), QStringLiteral("2"));
    QByteArray saved;
    QVERIFY(FileHandler::read(first, saved, error));
    QCOMPARE(saved, QByteArray("X"));

    QVERIFY(model->setData(model->index(0, ByteModel::Character), "Y"));
    answerPrompt(QMessageBox::Cancel);
    QVERIFY(!window.close());
    QVERIFY(window.isWindowModified());
    answerPrompt(QMessageBox::Discard);
    QVERIFY(window.close());
    QVERIFY(FileHandler::read(second, saved, error));
    QCOMPARE(saved, QByteArray("2"));
}

void WindowTests::failedSaveBlocksClose()
{
    QTemporaryDir directory("blocked-XXXXXX");
    QVERIFY(directory.isValid());
    const QString path = directory.filePath("temporary.bin");
    QString error;
    QVERIFY(FileHandler::write(path, "A", error));
    MainWindow window;
    window.show();
    window.openAtStartup(path);
    auto *model = window.findChild<QTableView *>()->model();
    QVERIFY(model->setData(model->index(0, ByteModel::Hex), "00"));
    QVERIFY(directory.remove());
    QTimer::singleShot(0, &window, [] {
        auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
        QVERIFY(box);
        answerPrompt(QMessageBox::Ok);
        box->button(QMessageBox::Save)->click();
    });
    QVERIFY(!window.close());
    QVERIFY(window.isWindowModified());
    QCOMPARE(model->index(0, ByteModel::Hex).data().toString(), QStringLiteral("00"));
    answerPrompt(QMessageBox::Discard);
    QVERIFY(window.close());
}

QTEST_MAIN(WindowTests)
#include "WindowTests.moc"
