#include "MainWindow.h"

#include <QAction>
#include <QApplication>
#include <QCloseEvent>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFontDatabase>
#include <QHeaderView>
#include <QLabel>
#include <QMenuBar>
#include <QMessageBox>
#include <QStatusBar>
#include <QTableView>
#include <QToolBar>
#include <QVBoxLayout>



MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    resize(820, 560);
    setMinimumSize(500, 300);

    auto *fileMenu = menuBar()->addMenu(tr("&File"));
    auto *openAction = fileMenu->addAction(tr("&Open..."), this, &MainWindow::openDialog);
    openAction->setShortcut(QKeySequence::Open);
    saveAction_ = fileMenu->addAction(tr("&Save"), this, &MainWindow::saveCurrent);
    saveAction_->setShortcut(QKeySequence::Save);
    saveAsAction_ = fileMenu->addAction(tr("Save &As..."), this, &MainWindow::saveAs);
    saveAsAction_->setShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+S")));
    fileMenu->addSeparator();
    fileMenu->addAction(tr("E&xit"), this, &QWidget::close);

    auto *toolbar = addToolBar(tr("File"));
    toolbar->setMovable(false);
    toolbar->addAction(openAction);
    toolbar->addSeparator();
    toolbar->addAction(saveAction_);
    toolbar->addAction(saveAsAction_);

    auto *central = new QWidget(this);
    auto *layout = new QVBoxLayout(central);
    setCentralWidget(central);
    emptyMessage_ = new QLabel(central);
    emptyMessage_->setAlignment(Qt::AlignCenter);
    layout->addWidget(emptyMessage_);

    tableView_ = new QTableView(central);
    layout->addWidget(tableView_);
    tableView_->setModel(&controller_.model());
    tableView_->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    tableView_->setAlternatingRowColors(true);
    tableView_->setShowGrid(false);
    tableView_->setSelectionMode(QAbstractItemView::SingleSelection);
    tableView_->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed
                                | QAbstractItemView::AnyKeyPressed);
    tableView_->verticalHeader()->hide();
    tableView_->verticalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    tableView_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    tableView_->horizontalHeader()->setMinimumSectionSize(tableView_->fontMetrics().horizontalAdvance(
        QStringLiteral(" 00000000 ")));

    fileStatus_ = new QLabel(this);
    statusBar()->addPermanentWidget(fileStatus_);
    connect(&controller_.model(), &ByteModel::modifiedChanged, this, &MainWindow::updateDocumentInfo);
    connect(&controller_.model(), &ByteModel::inputRejected, this, &MainWindow::showInputError);
    updateDocumentInfo();
}

void MainWindow::openAtStartup(const QString &path)
{
    if (path.isEmpty()) {
        openDialog();
    } else {
        openPath(path);
    }
}

void MainWindow::openDialog()
{
    if (!finishEditing()) {
        return;
    }
    const QString path = QFileDialog::getOpenFileName(this, tr("Open file"), controller_.filePath());
    if (!path.isEmpty()) {
        openPath(path);
    }
}

void MainWindow::openPath(const QString &path)
{
    if (!confirmChanges()) {
        return;
    }
    QString error;
    if (!controller_.openFile(path, error)) {
        showFileError(path, error);
        return;
    }
    updateDocumentInfo();
    if (controller_.model().rowCount() > 0) {
        tableView_->setCurrentIndex(controller_.model().index(0, ByteModel::Hex));
        tableView_->setFocus();
    }
}

bool MainWindow::finishEditing()
{
    // Return focus to the table so the editor commits before a shortcut runs.
    editRejected_ = false;
    if (tableView_->isAncestorOf(QApplication::focusWidget())) {
        tableView_->setFocus();
    }
    return !editRejected_;
}

bool MainWindow::saveCurrent()
{
    if (!finishEditing()) {
        return false;
    }
    QString error;
    if (!controller_.save(error)) {
        showFileError(controller_.filePath(), error);
        return false;
    }
    statusBar()->showMessage(tr("File saved."), 3000);
    return true;
}

bool MainWindow::saveAs()
{
    if (!finishEditing()) {
        return false;
    }
    const QString path = QFileDialog::getSaveFileName(this, tr("Save file as"), controller_.filePath());
    if (path.isEmpty()) {
        return false;
    }
    QString error;
    if (!controller_.saveAs(path, error)) {
        showFileError(path, error);
        return false;
    }
    updateDocumentInfo();
    statusBar()->showMessage(tr("File saved."), 3000);
    return true;
}

bool MainWindow::confirmChanges()
{
    if (!finishEditing()) {
        return false;
    }
    if (!controller_.model().isModified()) {
        return true;
    }
    const auto choice = QMessageBox::warning(
        this, tr("Unsaved changes"), tr("Save changes to the current file?"),
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel, QMessageBox::Save);
    if (choice == QMessageBox::Save) {
        return saveCurrent();
    }
    // Keep the edits until the next file opens successfully or the window closes.
    return choice == QMessageBox::Discard;
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (confirmChanges()) {
        event->accept();
    } else {
        event->ignore();
    }
}

void MainWindow::updateDocumentInfo()
{
    const bool loaded = !controller_.filePath().isEmpty();
    const bool modified = controller_.model().isModified();
    const int size = controller_.model().rowCount();
    const QString name = loaded ? QFileInfo(controller_.filePath()).fileName() : tr("No file");
    setWindowTitle(tr("%1[*] - ByteLens").arg(name));
    setWindowModified(modified);
    saveAction_->setEnabled(loaded);
    saveAsAction_->setEnabled(loaded);

    emptyMessage_->setText(loaded ? tr("This file is empty. There are no bytes to edit.")
                                  : tr("Open a file to inspect its bytes (Ctrl+O)."));
    emptyMessage_->setVisible(size == 0);
    tableView_->setVisible(size > 0);
    const QString count = size == 1 ? tr("1 byte") : tr("%1 bytes").arg(size);
    const QString state = modified ? tr("Modified") : tr("Saved");
    fileStatus_->setText(loaded ? count + QStringLiteral("  |  ") + state : QString());
    fileStatus_->setToolTip(QDir::toNativeSeparators(controller_.filePath()));
    statusBar()->showMessage(size ? tr("Double-click or press F2 to edit. Enter accepts, Esc cancels.")
                                  : QString());
}

void MainWindow::showInputError(int column)
{
    editRejected_ = true;
    QString message;
    switch (column) {
    case ByteModel::Hex: message = tr("HEX requires two digits (00 to FF)."); break;
    case ByteModel::Binary: message = tr("BIN requires eight digits, each 0 or 1."); break;
    default: message = tr("CHAR requires one printable ASCII character or an escape like \\x00.");
    }
    statusBar()->showMessage(tr("Edit rejected. %1").arg(message), 8000);
}

void MainWindow::showFileError(const QString &path, const QString &error)
{
    QMessageBox dialog(QMessageBox::Critical, tr("File error"), QString(), QMessageBox::Ok, this);
    dialog.setTextFormat(Qt::PlainText);
    dialog.setText(QDir::toNativeSeparators(path) + QStringLiteral("\n\n") + error);
    dialog.exec();
}
