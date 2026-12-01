//                                               -*- C++ -*-
/**
 *  @brief QAbstractTableModel to display gradient values
 *
 *  Copyright 2015-2026 EDF-Phimeca
 *
 *  This library is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU Lesser General Public License as published by
 *  the Free Software Foundation, either version 3 of the License, or
 *  (at your option) any later version.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU Lesser General Public License for more details.
 *
 *  You should have received a copy of the GNU Lesser General Public License
 *  along with this library.  If not, see <http://www.gnu.org/licenses/>.
 *
 */
#include "persalys/GradientTableModel.hxx"

#include "persalys/ModelEvaluation.hxx"
#include "persalys/StudyTreeViewModel.hxx"

#include <QApplication>

using namespace OT;

namespace PERSALYS
{

GradientTableModel::GradientTableModel(const PhysicalModel& physicalModel, QObject* parent)
  : QAbstractTableModel(parent)
  , physicalModel_(physicalModel)
  , gradient_(Matrix())
{
}


int GradientTableModel::columnCount(const QModelIndex& /*parent*/) const
{
  return physicalModel_.getSelectedOutputsNames().getSize();
}


int GradientTableModel::rowCount(const QModelIndex& /*parent*/) const
{
  return physicalModel_.getInputDimension();
}


Qt::ItemFlags GradientTableModel::flags(const QModelIndex & index) const
{
  return QAbstractTableModel::flags(index);
}


QVariant GradientTableModel::headerData(int section, Qt::Orientation orientation, int role) const
{
  if (role == Qt::DisplayRole && orientation == Qt::Horizontal)
  {
    if (section < 0 || static_cast<UnsignedInteger>(section) >= physicalModel_.getSelectedOutputsNames().getSize())
      return QVariant();
    return QString::fromUtf8(physicalModel_.getSelectedOutputsNames()[section].c_str());
  }
  else if (role == Qt::DisplayRole && orientation == Qt::Vertical)
  {
    if (section < 0 || static_cast<UnsignedInteger>(section) >= physicalModel_.getInputs().getSize())
      return QVariant();
    return QString::fromUtf8(physicalModel_.getInputs()[section].getName().c_str());
  }

  return QAbstractTableModel::headerData(section, orientation, role);
}


QVariant GradientTableModel::data(const QModelIndex& index, int role) const
{
  if (!index.isValid())
    return QVariant();
  if (index.row() < 0 || index.row() >= rowCount() || index.column() < 0 || index.column() >= columnCount())
    return QVariant();

  if (gradient_.getNbRows() != static_cast<UnsignedInteger>(rowCount()) ||
      gradient_.getNbColumns() != static_cast<UnsignedInteger>(columnCount()))
  {
    if (role == Qt::DisplayRole)
      return QString("?");
    else
      return QVariant();
  }

  if (role == Qt::DisplayRole)
  {
    return QString::number(gradient_(index.row(), index.column()), 'g', StudyTreeViewModel::DefaultSignificantDigits);
  }
  if (gradient_(index.row(), index.column()) == 0)
  {
    if (role == Qt::DecorationRole)
      return QIcon(":/images/task-attention.png");
    if (role == Qt::ToolTipRole)
      return QString(tr("Information: Gradient is null"));
  }
  return QVariant();
}


bool GradientTableModel::setData(const QModelIndex& index, const QVariant& value, int role)
{
  if (!index.isValid())
    return false;
  return QAbstractTableModel::setData(index, value, role);
}


void GradientTableModel::updateData()
{
  beginResetModel();
  gradient_ = Matrix();
  endResetModel();
}

void GradientTableModel::evaluateGradient()
{
  errorMessage_.clear();
  // if no inputs/outputs do nothing
  if (!physicalModel_.getSelectedOutputsNames().getSize() || !physicalModel_.getInputDimension())
  {
    gradient_ = Matrix();
    return;
  }

  QApplication::setOverrideCursor(Qt::WaitCursor);

  ModelEvaluation eval("anEval", physicalModel_);
  try
  {
    eval.run();
  }
  catch (const std::exception &)
  {
    // do nothing
  }

  if (!eval.getErrorMessage().empty())
  {
    errorMessage_ = QString(eval.getErrorMessage().c_str());
    evalTime_ = 0.;
    QApplication::restoreOverrideCursor();
    emit errorMessageChanged(errorMessage_);
    return;
  }

  try
  {
    Function func = physicalModel_.getFunction(physicalModel_.getSelectedOutputsNames());
    gradient_ = func.gradient(eval.getOriginalInputSample()[0]);
    evalTime_ = eval.getElapsedTime();
    emit dataChanged(this->index(0, 0), this->index(rowCount(), columnCount()));
  }
  catch (const std::exception & ex)
  {
    errorMessage_ = tr("Not possible to evaluate the gradient: %1").arg(ex.what());
    evalTime_ = 0.;
    QApplication::restoreOverrideCursor();
    emit errorMessageChanged(errorMessage_);
    gradient_ = Matrix();
    return;
  }
  QApplication::restoreOverrideCursor();
}

}
