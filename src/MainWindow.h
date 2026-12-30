#pragma once

#include "EditorController.h"

#include <QMainWindow>

class QAction;
class QLabel;
class QTableView;



class MainWindow final : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    void openAtStartup(const QString &path);

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    void openDialog();
    void openPath(const QString &path);
    bool saveCurrent();
    bool saveAs();
    bool confirmChanges();
    bool finishEditing();
    void updateDocumentInfo();
    void showInputError(int column);
    void showFileError(const QString &path, const QString &error);

    EditorController controller_;
    QTableView *tableView_;
    QLabel *emptyMessage_;
    QLabel *fileStatus_;
    QAction *saveAction_;
    QAction *saveAsAction_;
    bool editRejected_ = false;
};
