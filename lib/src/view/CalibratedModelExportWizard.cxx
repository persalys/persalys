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

#include "persalys/CalibratedModelExportWizard.hxx"
#include "persalys/CalibrationAnalysis.hxx"
#include "persalys/ParametersWidget.hxx"
#include "persalys/QtTools.hxx"

#include <QWizardPage>
#include <QVBoxLayout>
#include <QDebug>

using namespace OT;

namespace PERSALYS
{

CalibratedModelExportWizard::CalibratedModelExportWizard(const StudyItem * item,
                                                         const PhysicalModel & physicalModel,
                                                         QWidget * parent)
  : Wizard(parent)
{
  buildInterface();

  const Study study(item->getStudy());
  for (UnsignedInteger i = 0; i < study.getAnalyses().getSize(); ++i)
  {
    const auto * calibration = dynamic_cast<const CalibrationAnalysis*>(study.getAnalyses()[i].getImplementation().get());
    if (calibration && calibration->getPhysicalModel() == physicalModel
        && calibration->hasValidResult())
    {
      auto * comboItem = new QStandardItem(QString::fromUtf8(calibration->getName().c_str()));
      comboItem->setData(QVariant::fromValue(study.getAnalyses()[i]));
      calibrationComboBoxModel_->appendRow(comboItem);
    }
  }
  connect(calibrationComboBox_, QOverload<int>::of(&QComboBox::currentIndexChanged),
          this, &CalibratedModelExportWizard::updateWidgets);
  updateWidgets();
}


void CalibratedModelExportWizard::buildInterface()
{
  setWindowTitle(tr("Export calibrated model"));

  auto * page = new QWizardPage(this);
  page->setTitle(tr("Export calibrated model as a physical model"));
  auto * pageLayout = new QVBoxLayout(page);

  calibrationComboBox_ = new QComboBox;
  calibrationComboBoxModel_ = new QStandardItemModel(calibrationComboBox_);
  calibrationComboBox_->setModel(calibrationComboBoxModel_);
  pageLayout->addWidget(calibrationComboBox_);

  parametersLayout_ = new QVBoxLayout;
  pageLayout->addLayout(parametersLayout_);

  pageLayout->addStretch();
  addPage(page);
}


Analysis CalibratedModelExportWizard::getAnalysis() const
{
  Q_ASSERT(calibrationComboBox_);
  Q_ASSERT(calibrationComboBoxModel_);

  const int itemRow = calibrationComboBox_->currentIndex();
  if (itemRow < 0)
    return Analysis();

  const QVariant variant = calibrationComboBoxModel_->item(itemRow)->data();
  if (variant.canConvert<Analysis>())
    return variant.value<Analysis>();
  return Analysis();
}


void CalibratedModelExportWizard::updateWidgets()
{
  if (!calibrationComboBox_->count())
    return;

  const auto * calibration = dynamic_cast<const CalibrationAnalysis*>(getAnalysis().getImplementation().get());
  if (!calibration)
  {
    qDebug() << "CalibratedModelExportWizard::updateWidgets: The analysis is not a CalibrationAnalysis";
    return;
  }

  const Parameters analysisParameters(calibration->getParameters());
  if (!analysisParameters.getSize())
    return;

  QLayoutItem * child;
  while ((child = parametersLayout_->takeAt(0)) != nullptr)
  {
    delete child->widget();
    delete child;
  }

  parametersLayout_->addWidget(new ParametersWidget(tr("Calibration export parameters"), analysisParameters));
}

} // namespace PERSALYS