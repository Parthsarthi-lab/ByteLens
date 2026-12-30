#include "ByteConverter.h"
#include "EditorController.h"
#include "FileHandler.h"
#include "InputValidator.h"

#include <QFile>
#include <QFileInfo>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>


class EditorTests : public QObject
{
    Q_OBJECT

private slots:
    void knownValues();
    void allBytesRoundTrip();
    void invalidInput();
    void modelEdits();
    void binaryFiles();
    void failedOperations();
    void emptyFile();
};

void EditorTests::knownValues()
{
    QCOMPARE(ByteConverter::formatOffset(0), QStringLiteral("00000000"));
    QCOMPARE(ByteConverter::formatOffset(0xABC), QStringLiteral("00000ABC"));
    QCOMPARE(ByteConverter::formatByte(0, ByteFormat::Hex), QStringLiteral("00"));
    QCOMPARE(ByteConverter::formatByte(255, ByteFormat::Hex), QStringLiteral("FF"));
    QCOMPARE(ByteConverter::formatByte(5, ByteFormat::Binary), QStringLiteral("00000101"));
    QCOMPARE(ByteConverter::formatByte(0x20, ByteFormat::Character), QStringLiteral(" "));
    QCOMPARE(ByteConverter::formatByte(0x7E, ByteFormat::Character), QStringLiteral("~"));
    QCOMPARE(ByteConverter::formatByte(0x7F, ByteFormat::Character), QStringLiteral("\\x7F"));
    QCOMPARE(ByteConverter::formatByte(0xFF, ByteFormat::Character), QStringLiteral("\\xFF"));
    QVERIFY(InputValidator::parseByte(u"af", ByteFormat::Hex) == 0xAF);
    QVERIFY(InputValidator::parseByte(u"\\x4a", ByteFormat::Character) == 'J');
}

void EditorTests::allBytesRoundTrip()
{
    for (int i = 0; i < 256; ++i) {
        const Byte byte = static_cast<Byte>(i);
        for (ByteFormat format : {ByteFormat::Hex, ByteFormat::Binary, ByteFormat::Character}) {
            const QString text = ByteConverter::formatByte(byte, format);
            const auto parsed = InputValidator::parseByte(text, format);
            QVERIFY2(parsed.has_value(), qPrintable(text));
            QCOMPARE(*parsed, byte);
        }
    }
}

void EditorTests::invalidInput()
{
    for (auto text : {u"", u"F", u"100", u"0xFF", u"GG", u" F", u"+1", u"-1", u"1 "}) {
        QVERIFY(!InputValidator::parseByte(text, ByteFormat::Hex));
    }
    for (auto text : {u"", u"1", u"0000000", u"000000000", u"10000002", u" 0000000"}) {
        QVERIFY(!InputValidator::parseByte(text, ByteFormat::Binary));
    }
    for (auto text : {u"", u"AB", u"\\x", u"\\x1", u"\\xGG", u"\\x100", u"\n", u"\u00E9"}) {
        QVERIFY(!InputValidator::parseByte(text, ByteFormat::Character));
    }
}

void EditorTests::modelEdits()
{
    ByteModel model;
    QSignalSpy changed(&model, &ByteModel::dataChanged);
    QSignalSpy modified(&model, &ByteModel::modifiedChanged);
    QSignalSpy rejected(&model, &ByteModel::inputRejected);
    model.replaceBytes(QByteArray::fromHex("0041ff"));

    QCOMPARE(model.rowCount(), 3);
    QCOMPARE(model.columnCount(), 4);
    const auto offset = model.index(1, ByteModel::Offset);
    const auto hex = model.index(1, ByteModel::Hex);
    const auto bin = model.index(1, ByteModel::Binary);
    const auto chr = model.index(1, ByteModel::Character);
    QCOMPARE(offset.data().toString(), QStringLiteral("00000001"));
    QVERIFY(!model.flags(offset).testFlag(Qt::ItemIsEditable));
    QVERIFY(!model.setData(offset, "42"));
    QVERIFY(!model.setData({}, "42"));
    QVERIFY(!model.setData(hex, "42", Qt::DisplayRole));
    QVERIFY(!model.setData(hex, "G0"));
    QVERIFY(model.setData(hex, "41"));
    QVERIFY(!model.isModified());
    QCOMPARE(changed.count(), 0);

    QVERIFY(model.setData(hex, "ff"));
    QCOMPARE(bin.data().toString(), QStringLiteral("11111111"));
    QCOMPARE(chr.data().toString(), QStringLiteral("\\xFF"));
    QCOMPARE(changed.count(), 1);
    QCOMPARE(changed.first().at(0).toModelIndex(), hex);
    QCOMPARE(changed.first().at(1).toModelIndex(), chr);
    QVERIFY(model.isModified());

    QVERIFY(model.setData(bin, "01000010"));
    QCOMPARE(hex.data().toString(), QStringLiteral("42"));
    QCOMPARE(chr.data().toString(), QStringLiteral("B"));
    QVERIFY(model.setData(chr, "Z"));
    QCOMPARE(hex.data().toString(), QStringLiteral("5A"));
    QCOMPARE(bin.data().toString(), QStringLiteral("01011010"));
    QVERIFY(model.setData(chr, "\\x00"));
    QCOMPARE(hex.data().toString(), QStringLiteral("00"));
    QCOMPARE(bin.data().toString(), QStringLiteral("00000000"));
    QVERIFY(!model.setData(bin, "11111112"));
    QVERIFY(!model.setData(chr, "AB"));
    QCOMPARE(rejected.count(), 3);
    QCOMPARE(changed.count(), 4);
    QCOMPARE(modified.count(), 1);
    QVERIFY(model.isModified());
    QCOMPARE(model.bytes(), QByteArray::fromHex("0000ff"));
    model.markSaved();
    QVERIFY(!model.isModified());
    QCOMPARE(modified.count(), 2);
}

void EditorTests::binaryFiles()
{
    QTemporaryDir directory("binary-XXXXXX");
    QVERIFY(directory.isValid());
    const QString original = directory.filePath("all bytes.bin");
    const QString copy = directory.filePath("copy.bin");
    QByteArray input;
    for (int i = 0; i < 256; ++i) {
        input.append(static_cast<char>(i));
    }
    input.append("\r\n");
    QFile fixture(original);
    QVERIFY(fixture.open(QIODevice::WriteOnly));
    QCOMPARE(fixture.write(input), input.size());
    fixture.close();

    EditorController editor;
    QString error;
    QVERIFY2(editor.openFile(original, error), qPrintable(error));
    QCOMPARE(editor.model().bytes(), input);
    QVERIFY(editor.model().setData(editor.model().index(1, ByteModel::Hex), "FF"));
    QVERIFY2(editor.saveAs(copy, error), qPrintable(error));
    QCOMPARE(editor.filePath(), QFileInfo(copy).absoluteFilePath());
    QVERIFY(!editor.model().isModified());
    QVERIFY(editor.model().setData(editor.model().index(255, ByteModel::Character), "A"));
    QVERIFY2(editor.save(error), qPrintable(error));
    QVERIFY(!editor.model().isModified());

    EditorController reopened;
    QVERIFY2(reopened.openFile(original, error), qPrintable(error));
    QCOMPARE(reopened.model().bytes(), input);
    input[1] = static_cast<char>(0xFF);
    input[255] = 'A';
    QVERIFY2(reopened.openFile(copy, error), qPrintable(error));
    QCOMPARE(reopened.model().bytes(), input);
    QFile saved(copy);
    QVERIFY(saved.open(QIODevice::ReadOnly));
    QCOMPARE(saved.readAll(), input);
}

void EditorTests::failedOperations()
{
    QTemporaryDir directory("failure-XXXXXX");
    QVERIFY(directory.isValid());
    const QString path = directory.filePath("original.bin");
    const QString missing = directory.filePath("missing/file.bin");
    EditorController editor;
    QString error;
    QVERIFY(!editor.save(error));
    QVERIFY(!error.isEmpty());
    QVERIFY(FileHandler::write(path, "A", error));
    QVERIFY(editor.openFile(path, error));
    QVERIFY(editor.model().setData(editor.model().index(0, ByteModel::Character), "B"));
    QVERIFY(!editor.openFile(missing, error));
    QVERIFY(!error.isEmpty());
    QVERIFY(!editor.openFile(directory.path(), error));
    QVERIFY(!editor.saveAs(missing, error));
    QVERIFY(!error.isEmpty());
    QVERIFY(!editor.saveAs({}, error));
    QCOMPARE(editor.filePath(), QFileInfo(path).absoluteFilePath());
    QVERIFY(editor.model().isModified());
    QCOMPARE(editor.model().bytes(), QByteArray("B"));
    QByteArray data;
    QVERIFY(FileHandler::read(path, data, error));
    QCOMPARE(data, QByteArray("A"));
    QVERIFY(!FileHandler::read(missing, data, error));
    QCOMPARE(data, QByteArray("A"));
}

void EditorTests::emptyFile()
{
    QTemporaryDir directory("empty-XXXXXX");
    QVERIFY(directory.isValid());
    const QString path = directory.filePath("empty");
    QString error;
    QVERIFY(FileHandler::write(path, {}, error));
    EditorController editor;
    QVERIFY(editor.openFile(path, error));
    QCOMPARE(editor.model().rowCount(), 0);
    QVERIFY(!editor.model().isModified());
    QVERIFY(editor.save(error));
    QVERIFY(QFileInfo::exists(path));
    QCOMPARE(QFileInfo(path).size(), 0);
}

QTEST_GUILESS_MAIN(EditorTests)
#include "EditorTests.moc"
