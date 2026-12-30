#pragma once

#include <QAbstractTableModel>
#include <QByteArray>

class ByteModel final : public QAbstractTableModel
{
    Q_OBJECT

public:
    enum Column { Offset, Hex, Binary, Character, ColumnCount };

    explicit ByteModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    int columnCount(const QModelIndex &parent = {}) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    Qt::ItemFlags flags(const QModelIndex &index) const override;
    bool setData(const QModelIndex &index, const QVariant &value, int role = Qt::EditRole) override;

    const QByteArray &bytes() const { return data_; }
    bool isModified() const { return modified_; }
    void replaceBytes(QByteArray bytes);
    void markSaved();

signals:
    void modifiedChanged(bool modified);
    void inputRejected(int column);

private:
    void setModified(bool modified);

    QByteArray data_;
    bool modified_ = false;
};
