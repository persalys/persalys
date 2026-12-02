//                                               -*- C++ -*-
/**
 *  @brief QMdiSubWindow to define the diagram of the physical model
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
#include "persalys/PhysicalModelDiagramWindow.hxx"

#include <openturns/PlatformInfo.hxx>

#include <QMessageBox>

namespace PERSALYS
{

PhysicalModelDiagramWindow::PhysicalModelDiagramWindow(PhysicalModelDiagramItem * physicalModelDiagramItem, QWidget * parent)
  : DiagramWindow(physicalModelDiagramItem, parent)
{
  titleLabel_->setDocLink("user_manual/graphical_interface/physical_model/user_manual_physical_model.html#vectmodeldiagram");

  int row = 0;

  DiagramPushButton * modelDefinitionButton = new DiagramPushButton;
  modelDefinitionButton->setText(tr("Model\ndefinition"));
  modelDefinitionButton->setWhatsThis(tr("Define the input and output variables"));
  connect(modelDefinitionButton, &DiagramPushButton::clicked, physicalModelDiagramItem, &PhysicalModelDiagramItem::appendPhysicalModelItem);

  appendButton(modelDefinitionButton, row);

  DiagramPushButton * modelEvaluationButton = new DiagramPushButton;
  modelEvaluationButton->setText(tr("Model\nevaluation"));
  modelEvaluationButton->setWhatsThis(tr("Evaluate the model at a given point"));
  connect(modelEvaluationButton, &DiagramPushButton::clicked, physicalModelDiagramItem->newModelEvaluation_, &QAction::triggered);
  connect(physicalModelDiagramItem, &PhysicalModelDiagramItem::physicalModelValidityChanged, modelEvaluationButton, &DiagramPushButton::setEnabled);

  appendButton(modelEvaluationButton, row, modelDefinitionButton);

#ifdef PERSALYS_HAVE_OTMORRIS
  DiagramPushButton * screeningButton = new DiagramPushButton;
  screeningButton->setText(tr("Morris"));
  screeningButton->setWhatsThis(tr("One screening method : Morris"));
  connect(screeningButton, &DiagramPushButton::clicked, physicalModelDiagramItem->newScreening_, &QAction::triggered);
  connect(physicalModelDiagramItem, &PhysicalModelDiagramItem::twoInputsValidityChanged, screeningButton, &DiagramPushButton::setEnabled);

  appendButton(screeningButton, ++row, modelDefinitionButton);
#endif

  DiagramPushButton * optimizationCreationButton = new DiagramPushButton;
  optimizationCreationButton->setText(tr("Optimization"));
  optimizationCreationButton->setWhatsThis(tr("Optimization of the model function"));
  connect(optimizationCreationButton, &DiagramPushButton::clicked, physicalModelDiagramItem->newOptimization_, &QAction::triggered);
  connect(physicalModelDiagramItem, &PhysicalModelDiagramItem::physicalModelValidityChanged, optimizationCreationButton, &DiagramPushButton::setEnabled);

  appendButton(optimizationCreationButton, ++row, modelDefinitionButton);

  if (OT::PlatformInfo::HasFeature("pagmo"))
  {
    DiagramPushButton * moOptimizationCreationButton = new DiagramPushButton;
    moOptimizationCreationButton->setText(tr("Multi-objective\noptimization"));
    moOptimizationCreationButton->setWhatsThis(tr("Multi-objective optimization of the model function"));
    connect(moOptimizationCreationButton, &DiagramPushButton::clicked, physicalModelDiagramItem->newMoOptimization_, &QAction::triggered);
    connect(physicalModelDiagramItem, &PhysicalModelDiagramItem::outputNumberValidityChanged, moOptimizationCreationButton, &DiagramPushButton::setEnabled);

    appendButton(moOptimizationCreationButton, ++row, modelDefinitionButton);
  }

  DiagramPushButton * observationButton = new DiagramPushButton;
  observationButton->setText(tr("Observations"));
  observationButton->setWhatsThis(tr("Define observations of variables"));
  connect(observationButton, &DiagramPushButton::clicked, physicalModelDiagramItem->newObservations_, &QAction::triggered);
  connect(physicalModelDiagramItem, &PhysicalModelDiagramItem::twoInputsValidityChanged, observationButton, &DiagramPushButton::setEnabled);

  appendButton(observationButton, ++row, modelDefinitionButton);

  DiagramPushButton * calibrationButton = new DiagramPushButton;
  calibrationButton->setText(tr("Calibration"));
  calibrationButton->setWhatsThis(tr("Calibrate the model"));
  connect(calibrationButton, &DiagramPushButton::clicked, physicalModelDiagramItem, &PhysicalModelDiagramItem::requestCalibrationCreation);
  connect(physicalModelDiagramItem, &PhysicalModelDiagramItem::observationsNumberValidityChanged, calibrationButton, &DiagramPushButton::setEnabled);
  // emitted by ItemFactory in ItemFactory::newAnalysis
  connect(physicalModelDiagramItem, &ItemFactory::showErrorMessageRequested, this, [this] (const QString & message)
  {
    QMessageBox::critical(this, tr("Error"), message);
  });

  appendButton(calibrationButton, row, observationButton);

  DiagramPushButton * calibratedModelExportButton = new DiagramPushButton;
  calibratedModelExportButton->setText(tr("Export\ncalibrated\nmodel"));
  calibratedModelExportButton->setWhatsThis(tr("Export the calibrated model as a physical model"));
  connect(calibratedModelExportButton, &QPushButton::clicked, physicalModelDiagramItem, &PhysicalModelDiagramItem::requestCalibratedModelExport);
  connect(physicalModelDiagramItem, &PhysicalModelDiagramItem::calibratedModelNumberValidityChanged, calibratedModelExportButton, &DiagramPushButton::setEnabled);

  appendButton(calibratedModelExportButton, row, calibrationButton);

  DiagramPushButton * doeCreationButton = new DiagramPushButton;
  doeCreationButton->setText(tr("Design of\nexperiments\ncreation"));
  doeCreationButton->setWhatsThis(tr("Create a design of experiments manually or import an existing one"));
  connect(doeCreationButton, &DiagramPushButton::clicked, physicalModelDiagramItem->newDesignOfExperiment_, &QAction::triggered);
  connect(physicalModelDiagramItem, &PhysicalModelDiagramItem::inputNumberValidityChanged, doeCreationButton, &DiagramPushButton::setEnabled);

  appendButton(doeCreationButton, ++row, modelDefinitionButton);

  DiagramPushButton * doeEvaluationButton = new DiagramPushButton;
  doeEvaluationButton->setText(tr("Design of\nexperiments\nevaluation"));
  doeEvaluationButton->setWhatsThis(tr("Evaluate the model at the points of the design of experiments"));
  connect(doeEvaluationButton, &DiagramPushButton::clicked, physicalModelDiagramItem, &PhysicalModelDiagramItem::requestDesignOfExperimentEvaluation);
  connect(physicalModelDiagramItem, &PhysicalModelDiagramItem::doeNumberValidityChanged, doeEvaluationButton, &DiagramPushButton::setEnabled);

  appendButton(doeEvaluationButton, row, doeCreationButton);

  DiagramPushButton * doeExportButton = new DiagramPushButton;
  doeExportButton->setText(tr("Design of\nexperiments\nexport"));
  doeExportButton->setWhatsThis(tr("Export the design of experiments as a data set"));
  connect(doeExportButton, &QPushButton::clicked, physicalModelDiagramItem, &PhysicalModelDiagramItem::requestDesignOfExperimentExport);
  connect(physicalModelDiagramItem, &PhysicalModelDiagramItem::doeEvaluationNumberValidityChanged, doeExportButton, &DiagramPushButton::setEnabled);

  appendButton(doeExportButton, row, doeEvaluationButton);

  DiagramPushButton * fakeButton = new DiagramPushButton;
  fakeButton->setText(tr("Sensitivity\nQuantile\nMetamodel"));
  fakeButton->setWhatsThis(tr("Export the design of experiment to access those analyses"));
  fakeButton->setPlaceholder(true);
  connect(physicalModelDiagramItem, &PhysicalModelDiagramItem::doeEvaluationNumberValidityChanged, fakeButton, &DiagramPushButton::setEnabled);

  appendButton(fakeButton, row, doeExportButton);

  DiagramPushButton * probaModelButton = new DiagramPushButton;
  probaModelButton->setText(tr("Probabilistic\nmodel\ndefinition"));
  probaModelButton->setWhatsThis(tr("Define the stochastic input variables and the dependence"));
  connect(probaModelButton, &DiagramPushButton::clicked, physicalModelDiagramItem, &PhysicalModelDiagramItem::appendProbabilisticModelItem);
  connect(physicalModelDiagramItem, &PhysicalModelDiagramItem::inputNumberValidityChanged, probaModelButton, &DiagramPushButton::setEnabled);

  appendButton(probaModelButton, ++row, modelDefinitionButton);

  DiagramPushButton * sensitivityButton = new DiagramPushButton;
  sensitivityButton->setText(tr("Sobol\nSensitivity"));
  sensitivityButton->setWhatsThis(tr("Sensitivity analysis"));
  connect(sensitivityButton, &DiagramPushButton::clicked, physicalModelDiagramItem->newSensitivityAnalysis_, &QAction::triggered);
  connect(physicalModelDiagramItem, &PhysicalModelDiagramItem::dependenceValidityChanged, sensitivityButton, &DiagramPushButton::setEnabled);

  appendButton(sensitivityButton, row, probaModelButton);

  DiagramPushButton * centralTendencyButton = new DiagramPushButton;
  centralTendencyButton->setText(tr("Central\ntendency"));
  centralTendencyButton->setWhatsThis(tr("Two methods : Monte Carlo and Taylor expansion"));
  connect(centralTendencyButton, &DiagramPushButton::clicked, physicalModelDiagramItem->newCentralTendency_, &QAction::triggered);
  connect(physicalModelDiagramItem, &PhysicalModelDiagramItem::probabilisticModelValidityChanged, centralTendencyButton, &DiagramPushButton::setEnabled);

  appendButton(centralTendencyButton, ++row, probaModelButton);

  DiagramPushButton * limitStateButton = new DiagramPushButton;
  limitStateButton->setText(tr("Limit state\ndefinition"));
  limitStateButton->setWhatsThis(tr("Define a limit state to perform threshold exceedance analysis"));
  connect(limitStateButton, &DiagramPushButton::clicked, physicalModelDiagramItem->newLimitState_, &QAction::triggered);
  connect(physicalModelDiagramItem, &PhysicalModelDiagramItem::probabilisticModelValidityChanged, limitStateButton, &DiagramPushButton::setEnabled);

  appendButton(limitStateButton, ++row, probaModelButton);

  DiagramPushButton * reliabilityButton = new DiagramPushButton;
  reliabilityButton->setText(tr("Reliability"));
  reliabilityButton->setWhatsThis(tr("Four methods : Monte Carlo, FORM-Importance Sampling, FORM, SORM"));
  connect(physicalModelDiagramItem, &PhysicalModelDiagramItem::limitStateNumberValidityChanged, reliabilityButton, &DiagramPushButton::setEnabled);
  connect(reliabilityButton, &DiagramPushButton::clicked, physicalModelDiagramItem, &PhysicalModelDiagramItem::requestReliabilityCreation);

  appendButton(reliabilityButton, row, limitStateButton);

  updateDiagram();

  // refresh the initial state now that all buttons and arrows exist
  physicalModelDiagramItem->updateDiagramBoxesValidity();
}
}
