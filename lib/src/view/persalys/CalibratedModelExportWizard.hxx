//                                               -*- C++ -*-
/**
 *  @brief QWizard to export a calibrated model as a physical model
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
#ifndef PERSALYS_CALIBRATEDMODELEXPORTWIZARD_HXX
#define PERSALYS_CALIBRATEDMODELEXPORTWIZARD_HXX

#include "persalys/Wizard.hxx"
#include "persalys/Analysis.hxx"
#include "persalys/StudyItem.hxx"

#include <QComboBox>
#include <QStandardItemModel>
#include <QVBoxLayout>

namespace PERSALYS
{
class PERSALYS_VIEW_API CalibratedModelExportWizard : public Wizard
{
  Q_OBJECT

  friend class TestCalibratedModelExportWizard;

public:
  CalibratedModelExportWizard(const StudyItem * item,
                              const PhysicalModel & physicalModel,
                              QWidget * parent = nullptr);

  Analysis getAnalysis() const;

protected:
  void buildInterface();

protected slots:
  void updateWidgets();

private:
  QComboBox          * calibrationComboBox_      = nullptr;
  QStandardItemModel * calibrationComboBoxModel_ = nullptr;
  QVBoxLayout        * parametersLayout_         = nullptr;
};
}
#endif