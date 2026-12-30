#include "ByteModel.h"
#include "ByteConverter.h"
#include "InputValidator.h"

#include <utility>


namespace {
// Keep this order aligned with the editable columns starting at Hex.
constexpr ByteFormat formats[] = {ByteFormat::Hex, ByteFormat::Binary, ByteFormat::Character};
}

ByteModel::ByteModel(QObject *parent) : QAbstractTableModel(parent)
{
}

int ByteModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(data_.size());
}

int ByteModel::columnCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : ColumnCount;
}

QVariant ByteModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole) {
        return QAbstractTableModel::headerData(section, orientation, role);
    }

    switch (section) {
    case Offset: return tr("Offset (HEX)");
    case Hex: return tr("HEX");
    case Binary: return tr("BIN");
    case Character: return tr("CHAR");
    default: return {};
    }
}

QVariant ByteModel::data(const QModelIndex &cell, int role) const
{
    if (!cell.isValid() || cell.model() != this || !hasIndex(cell.row(), cell.column())) {
        return {};
    }
    if (role == Qt::TextAlignmentRole) {
        return int(Qt::AlignCenter);
    }
    if (role != Qt::DisplayRole && role != Qt::EditRole) {
        return {};
    }
    if (cell.column() == Offset) {
        return ByteConverter::formatOffset(cell.row());
    }

    // Interpret bytes 0x80 to 0xFF as unsigned even when char is signed.
    const Byte byte = static_cast<Byte>(data_.at(cell.row()));
    return ByteConverter::formatByte(byte, formats[cell.column() - Hex]);
}

Qt::ItemFlags ByteModel::flags(const QModelIndex &cell) const
{
    if (!cell.isValid() || cell.model() != this || !hasIndex(cell.row(), cell.column())) {
        return Qt::NoItemFlags;
    }
    Qt::ItemFlags result = Qt::ItemIsEnabled | Qt::ItemIsSelectable;
    if (cell.column() != Offset) {
        result |= Qt::ItemIsEditable;
    }
    return result;
}

bool ByteModel::setData(const QModelIndex &cell, const QVariant &value, int role)
{
    if (role != Qt::EditRole || !flags(cell).testFlag(Qt::ItemIsEditable)) {
        return false;
    }

    const auto byte = InputValidator::parseByte(value.toString(), formats[cell.column() - Hex]);
    if (!byte) {
        emit inputRejected(cell.column());
        return false;
    }
    if (static_cast<Byte>(data_.at(cell.row())) == *byte) {
        return true;
    }

    data_[cell.row()] = static_cast<char>(*byte);
    setModified(true);
    emit dataChanged(index(cell.row(), Hex), index(cell.row(), Character),
                     {Qt::DisplayRole, Qt::EditRole});
    return true;
}

void ByteModel::replaceBytes(QByteArray bytes)
{
    beginResetModel();
    data_ = std::move(bytes);
    endResetModel();
    setModified(false);
}

void ByteModel::markSaved()
{
    setModified(false);
}

void ByteModel::setModified(bool modified)
{
    if (modified_ != modified) {
        modified_ = modified;
        emit modifiedChanged(modified);
    }
}
