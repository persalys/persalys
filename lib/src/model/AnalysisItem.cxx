//                                               -*- C++ -*-
/**
 *  @brief QStandardItem, observer of analysis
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
#include "persalys/AnalysisItem.hxx"

#include "persalys/DesignOfExperimentEvaluation.hxx"
#include "persalys/FunctionalChaosAnalysis.hxx"
#include "persalys/KrigingAnalysis.hxx"
#include "persalys/PolynomialRegressionAnalysis.hxx"
#include "persalys/StudyItem.hxx"
#include "persalys/TranslationManager.hxx"
#include "persalys/MonteCarloAnalysis.hxx"
#include "persalys/MorrisAnalysis.hxx"
#include "persalys/DesignOfExperimentEvaluation.hxx"
#include "persalys/SimulationReliabilityAnalysis.hxx"
#include "persalys/SobolAnalysis.hxx"
#include "persalys/MultiObjectiveOptimizationAnalysis.hxx"
#include "persalys/CalibrationAnalysis.hxx"
#include "persalys/PythonPhysicalModel.hxx"
#include "persalys/GridDesignOfExperiment.hxx"
#include "persalys/ProbabilisticDesignOfExperiment.hxx"
#include "persalys/ImportedDesignOfExperiment.hxx"


#include <QDebug>
#include <QMessageBox>
#include <QApplication>

#include <exception>

using namespace OT;

namespace PERSALYS
{

AnalysisItem::AnalysisItem(const Analysis &analysis)
  : Item(QString::fromUtf8(analysis.getName().c_str()), analysis.getImplementation()->getClassName().c_str())
  , Observer("AnalysisItem")
  , analysis_(analysis)
{
  analysis_.addObserver(this);

  buildActions();
}


AnalysisItem::AnalysisItem(const Analysis & analysis, const String &typeName)
  : Item(QString::fromUtf8(analysis.getName().c_str()), typeName.c_str())
  , Observer(typeName)
  , analysis_(analysis)
{
  analysis_.addObserver(this);
}


void AnalysisItem::buildActions()
{
  const QString analysisType(analysis_.getImplementation()->getClassName().c_str());
  // modify analysis action
  if (analysisType != "DataAnalysis" &&
      analysisType != "ImportanceSamplingAnalysis" &&
      analysisType != "FieldKarhunenLoeveAnalysis") // there is no wizard associated with these analyses <=> impossible to modify them
  {
    modifyAction_ = new QAction(QIcon(":/images/run-build.png"), tr("Modify"), this);
    modifyAction_->setStatusTip(tr("Modify the analysis"));
    connect(modifyAction_, &QAction::triggered, this, &AnalysisItem::modifyAnalysis);

    appendAction(modifyAction_);
  }
  if (analysisType == "FunctionalChaosAnalysis" ||
      analysisType == "KrigingAnalysis" ||
      analysisType == "PolynomialRegressionAnalysis")
  {
    convertAction_ = new QAction(tr("Convert metamodel into physical model"), this);
    convertAction_->setStatusTip(tr("Add the metamodel in the study tree"));
    connect(convertAction_, &QAction::triggered, this, &AnalysisItem::convertMetaModel);
    convertAction_->setEnabled(analysis_.getImplementation()->hasValidResult());
    appendAction(convertAction_);

    convertPythonAction_ = new QAction(tr("Convert metamodel into python model"), this);
    convertPythonAction_->setStatusTip(tr("Import the metamodel inside a python model and add the model to the study"));
    connect(convertPythonAction_, &QAction::triggered, this, &AnalysisItem::addPythonMetaModel);
    convertPythonAction_->setEnabled(analysis_.getImplementation()->hasValidResult());
    appendAction(convertPythonAction_);

    exportAction_ = new QAction(tr("Export metamodel"), this);
    exportAction_->setStatusTip(tr("Export to an independent Python script"));
    connect(exportAction_, &QAction::triggered, this, &AnalysisItem::exportMetaModel);
    exportAction_->setEnabled(analysis_.getImplementation()->hasValidResult());
    appendAction(exportAction_);
  }
  else if (analysisType == "FieldMonteCarloAnalysis")
  {
    extractDataAction_ = new QAction(tr("Extract data at nodes"), this);
    connect(extractDataAction_, &QAction::triggered, this, &AnalysisItem::extractData);
    appendAction(extractDataAction_);
    if (!analysis_.hasValidResult())
      extractDataAction_->setEnabled(false);
  }
  else if (analysisType.contains("DesignOfExperiment") ||
           analysisType == "MonteCarloAnalysis" || 
           analysisType == "MorrisAnalysis" ||
           analysisType == "CalibrationAnalysis" ||
           analysisType == "SobolAnalysis" ||
           analysisType == "MonteCarloReliabilityAnalysis" ||
           analysisType == "ImportanceSamplingAnalysis" ||
           analysisType == "FORMImportanceSamplingAnalysis" ||
           analysisType == "MultiObjectiveOptimizationAnalysis")
  {
    convertAction_ = new QAction(tr("Convert into data model"), this);
    convertAction_->setStatusTip(tr("Add a data model in the study tree"));
    connect(convertAction_, &QAction::triggered, this, &AnalysisItem::appendDataModelItem);
    convertAction_->setEnabled(analysis_.getImplementation()->hasValidResult());
    appendAction(convertAction_);

    if (analysisType == "CalibrationAnalysis")
    {
      calibratedModelExportAction_ = new QAction(tr("Export calibrated model"), this);
      calibratedModelExportAction_->setStatusTip(tr("Add the calibrated model in the study tree"));
      connect(calibratedModelExportAction_, &QAction::triggered,
              this, &AnalysisItem::appendCalibratedModelItem);
      hasCalibratedModel_ = analysis_.getImplementation()->hasValidResult();
      calibratedModelExportAction_->setEnabled(hasCalibratedModel_);
      appendAction(calibratedModelExportAction_);
    }

    if(analysisType.contains("DesignOfExperiment"))
      return; // no remove action for these analyses
  }

  appendSeparator();

  // remove analysis action
  removeAction_ = new QAction(QIcon(":/images/window-close.png"), tr("Remove"), this);
  removeAction_->setStatusTip(tr("Remove the analysis"));

  connect(removeAction_, &QAction::triggered, this, &AnalysisItem::removeAnalysis);

  appendAction(removeAction_);
}


void AnalysisItem::setCalibratedModelAvailable(const bool available)
{
  if (!calibratedModelExportAction_ || hasCalibratedModel_ == available)
    return;

  hasCalibratedModel_ = available;
  calibratedModelExportAction_->setEnabled(available);
  emit calibratedModelAvailabilityChanged(available);
}


QVariant AnalysisItem::data(int role) const
{
  // set icon
  if (role == Qt::DecorationRole)
  {
    if (analysis_.isRunning())
      return QIcon(":/images/green-arrow-right.png");
    else if (analysis_.hasValidResult())
      return QIcon(":/images/dialog-ok-apply.png");
    else if (!analysis_.getErrorMessage().empty())
      return QIcon(":/images/edit-delete.png");
    else
      return QIcon(":/images/run-build.png");
  }
  else
    return Item::data(role);
}


void AnalysisItem::setData(const QVariant & value, int role)
{
  // rename
  if (role == Qt::EditRole)
    analysis_.getImplementation()->setName(value.toString().toUtf8().data());

  QStandardItem::setData(value, role);
}


Analysis AnalysisItem::getAnalysis() const
{
  return analysis_;
}


void AnalysisItem::updateAnalysis(const Analysis & analysis)
{
  std::vector<Observer*> copyObservers(analysis_.getImplementation()->getObservers());
  // update analysis_
  const bool wasValid = analysis_.hasValidResult();
  analysis_ = analysis;
  // set the observers
  for (auto obs : copyObservers)
    analysis_.addObserver(obs);

  // update analysis type
  setData(analysis_.getImplementation()->getClassName().c_str(), Qt::UserRole);

  // update the implementation of the analysis stored in Study
  getParentStudyItem()->getStudy().getAnalysisByName(analysis.getName()).setImplementationAsPersistentObject(analysis.getImplementation());

  // the analysis has not result: disable convertAction_ action and extractDataAction_
  if (convertAction_)
  {
    convertAction_->setEnabled(analysis_.hasValidResult());
    if (wasValid)
      emit numberMetamodelChanged(analysis_.hasValidResult() ? 0 : -1);
    else
      emit numberMetamodelChanged(analysis_.hasValidResult() ? 1 : 0);
  }
  if (extractDataAction_)
    extractDataAction_->setEnabled(analysis_.hasValidResult());
  setCalibratedModelAvailable(analysis_.hasValidResult());

  emit windowRequested(this, false);
}


void AnalysisItem::stopAnalysis()
{
  analysis_.stop();
}


void AnalysisItem::interruptAnalysis()
{
  analysis_.interrupt();
}


void AnalysisItem::detachAnalysis()
{
  analysis_.detach();
}


void AnalysisItem::modifyAnalysis()
{
  // check if the analysis is running
  if (analysis_.isRunning())
  {
    emit showErrorMessageRequested(tr("Can not modify a running analysis."));
    return;
  }
  String errorMessage = "";
  if (!analysis_.canBeLaunched(errorMessage))
  {
    emit showErrorMessageRequested(TranslationManager::GetTranslatedErrorMessage(errorMessage));
    return;
  }

  // TODO check limitstate?

  const QString analysisType(data(Qt::UserRole).toString());
  if (analysisType.contains("DesignOfExperiment") && analysisType != "DesignOfExperimentDefinitionItem")
  {
    emit doeEvaluationWizardRequested(getAnalysis());
  }
  else
  {
    // emit signal to StudyTreeView to open the wizard
    emit modifyAnalysisRequested(this);
  }
}

void AnalysisItem::convertMetaModel()
{
  try
  {
    const auto * analysis = dynamic_cast<MetaModelAnalysis*>(analysis_.getImplementation().get());
    if (!analysis || !getParentStudyItem())
    {
      QMessageBox::warning(QApplication::activeWindow(),
                           tr("Impossible to convert the metamodel"),
                           tr("The metamodel could not be retrieved."));
      return;
    }
    getParentStudyItem()->appendMetaModelItem(analysis->getMetaModel());
  }
  catch (const std::exception & e)
  {
    QMessageBox::warning(QApplication::activeWindow(),
                         tr("Impossible to convert the metamodel"),
                         e.what());
  }
  catch (...)
  {
    QMessageBox::warning(QApplication::activeWindow(),
                         tr("Impossible to convert the metamodel"),
                         tr("An unknown error occurred."));
  }
}


void AnalysisItem::exportMetaModel()
{
  try
  {
    const auto * analysis = dynamic_cast<MetaModelAnalysis*>(analysis_.getImplementation().get());
    if (!analysis)
    {
      QMessageBox::warning(QApplication::activeWindow(),
                           tr("Impossible to export the metamodel"),
                           tr("The metamodel could not be retrieved."));
      return;
    }
    emit pythonMetamodelExportRequested(analysis->getMetaModel());
  }
  catch (const std::exception & e)
  {
    QMessageBox::warning(QApplication::activeWindow(),
                         tr("Impossible to export the metamodel"),
                         e.what());
  }
  catch (...)
  {
    QMessageBox::warning(QApplication::activeWindow(),
                         tr("Impossible to export the metamodel"),
                         tr("An unknown error occurred."));
  }
}


void AnalysisItem::addPythonMetaModel()
{
  try
  {
    const auto * analysis = dynamic_cast<MetaModelAnalysis*>(analysis_.getImplementation().get());
    getParentStudyItem()->appendPythonMetaModelItem(analysis->asPythonPhysicalModel(getParentStudyItem()->getStudy()));
  }
  catch (const InvalidArgumentException & e)
  {
    QMessageBox::warning(QApplication::activeWindow(),
                         tr("Impossible to retrieve the metamodel via Persalys Python API"),
                         e.what());
  }
  catch (const DuplicateItemException & e)
  {
    QString warningTitle(tr("Impossible to add the metamodel as a Python model"));
    QString warningMessage;
    if (e.getItemType() == DuplicateItemException::ItemType::Study)
      warningMessage = tr("Two or more studies are opened with name %1. Try renaming one.").arg(getParentStudyItem()->getStudy().getName().c_str());
    else if (e.getItemType() == DuplicateItemException::ItemType::Analysis)
      warningMessage = tr("Two or more analysis are named %1 inside the study. Try renaming one.").arg(analysis_.getName().c_str());
    else
      warningMessage = e.what();
    
    QMessageBox::warning(QApplication::activeWindow(), warningTitle, warningMessage);
  }
  catch (const std::exception & e)
  {
    QMessageBox::warning(QApplication::activeWindow(),
                         tr("Impossible to add the metamodel as a Python model"),
                         e.what());
  }
  catch (...)
  {
    QMessageBox::warning(QApplication::activeWindow(),
                         tr("Impossible to add the metamodel as a Python model"),
                         tr("An unknown error occurred."));
  }
}

void AnalysisItem::appendDataModelItem()
{
  if (!getParentStudyItem())
    return;

  Study study{getParentStudyItem()->getStudy()};

  EvaluationResult result;
  const AnalysisImplementation * implementation = analysis_.getImplementation().get();
  const auto * doeEval              = dynamic_cast<const DesignOfExperimentEvaluation*>(implementation);
  const auto * MCAnalysis           = dynamic_cast<const MonteCarloAnalysis*>(implementation);
  const auto * morrisAnalysis       = dynamic_cast<const MorrisAnalysis*>(implementation);
  const auto * calibrationAnalysis  = dynamic_cast<const CalibrationAnalysis*>(implementation);
  const auto * sobolAnalysis        = dynamic_cast<const SobolAnalysis*>(implementation);
  const auto * SRAnalysis           = dynamic_cast<const SimulationReliabilityAnalysis*>(implementation);
  const auto * mooAnalysis          = dynamic_cast<const MultiObjectiveOptimizationAnalysis*>(implementation);  

  if (doeEval)
  {
    study.addDoEAsDataSet(*doeEval);
    return;
  }
  else if (MCAnalysis)
    result = MCAnalysis->getResult();
  else if (morrisAnalysis)
    result = morrisAnalysis->getResult();
  else if (sobolAnalysis)
    result = sobolAnalysis->getResult();
  else if (SRAnalysis)
    result = SRAnalysis->getResult();
  else if (calibrationAnalysis)
  {
    CalibrationResult calibrationResult = calibrationAnalysis->getResult().getCalibrationResult();
    const String newName{study.getAvailableDataModelName((QString(calibrationResult.getName().c_str()) + "_").toStdString())};

    const DesignOfExperiment observations = calibrationAnalysis->getObservations();
    const Sample obsInput{observations.getInputSample()};
    const Sample obsOutput{observations.getOutputSample()};
    const Description obsOutputDescr{obsOutput.getDescription()};

    Sample inSample{obsInput};
    inSample.stack(obsOutput);
    Description inSampleDescription{inSample.getDescription()};
    inSample.stack(obsOutput - calibrationResult.getOutputAtPriorMean());
    for (UnsignedInteger i = 0 ; i < obsOutput.getDimension() ; ++i)
    {
      inSampleDescription.add(tr("Initial residuals for %1").arg(QString{obsOutputDescr[i].c_str()}).toStdString());
    }
    inSample.setDescription(inSampleDescription);

    Sample outSample{calibrationResult.getOutputAtPosteriorMean()};
    Description outSampleDescription;
    for (UnsignedInteger i = 0 ; i < obsOutput.getDimension() ; ++i)
    {
      outSampleDescription.add(tr("Calibrated %1").arg(QString{obsOutputDescr[i].c_str()}).toStdString());
    }
    if (calibrationResult.getOutputAtPosteriorMean().getSize())
    {
      outSample.stack(obsOutput - calibrationResult.getOutputAtPosteriorMean());
      for (UnsignedInteger i = 0 ; i < obsOutput.getDimension() ; ++i)
      {
        outSampleDescription.add(tr("Calibrated residuals for %1").arg(QString{obsOutputDescr[i].c_str()}).toStdString());
      }
    }
    outSample.setDescription(outSampleDescription);

    auto * newModel = new DataModel(newName);
    newModel->setInputSample(inSample);
    newModel->setOutputSample(outSample);
    study.add(newModel);
    return;
  }
  else if (mooAnalysis)
  {
    const PhysicalModel model = mooAnalysis->getPhysicalModel();
    const MultiObjectiveOptimizationAnalysisResult mooResult = mooAnalysis->getResult();
    const Sample sample = mooResult.getFinalPop();
    const Description interestVariables = mooAnalysis->getInterestVariables();
    DesignOfExperiment doe;
    doe.setOutputSample(sample.getMarginal(interestVariables));
    Indices inputIndices(sample.getDimension()-interestVariables.getSize()-1u);
    inputIndices.fill();
    doe.setInputSample(sample.getMarginal(inputIndices));
    study.add(doe);
    return;
  }
  else
    return;
  
  const String newName{study.getAvailableDataModelName((QString(analysis_.getName().c_str()) + "_").toStdString())};
  DesignOfExperiment doe = result.getDesignOfExperiment();
  doe.setName(newName);
  study.add(doe);
}

void AnalysisItem::appendCalibratedModelItem()
{
  if (!getParentStudyItem())
    return;

  const auto * calibrationAnalysis = dynamic_cast<const CalibrationAnalysis*>(analysis_.getImplementation().get());
  if (!calibrationAnalysis)
    return;

  try
  {
    getParentStudyItem()->appendCalibratedModelItem(calibrationAnalysis->getCalibratedModel());
  }
  catch (const std::exception & e)
  {
    emit showErrorMessageRequested(TranslationManager::GetTranslatedErrorMessage(e.what()));
  }
}

void AnalysisItem::addDoEToStudy(const StudyItem * studyItem, const String &name, const PhysicalModel &model, const DesignOfExperiment &doe) const
{
  const DataAnalysisResult result(doe);
  const DesignOfExperimentEvaluation doeEval(name, model,result);
  const Analysis analysis(doeEval);
  studyItem->getStudy().add(analysis);
}

void AnalysisItem::removeAnalysis()
{
  // check if the analysis is running
  if (analysis_.isRunning())
  {
    emit showErrorMessageRequested(tr("Can not remove a running analysis."));
    return;
  }

  // remove
  if (getParentStudyItem())
    getParentStudyItem()->getStudy().remove(Analysis(analysis_));
}


void AnalysisItem::processStatusChanged()
{
  // change icon
  emitDataChanged();
}


void AnalysisItem::update(Observable* /*source*/, const String& message)
{
  if (message == "analysisLaunched")
  {
    setCalibratedModelAvailable(false);
  }
  if (message == "analysisFinished")
  {
    // if MetaModelAnalysis : enable convertAction_ action
    if (convertAction_)
    {
      convertAction_->setEnabled(true);
      emit numberMetamodelChanged(1);
    }
    if (convertPythonAction_)
    {
      convertPythonAction_->setEnabled(true);
    }
    if (extractDataAction_)
      extractDataAction_->setEnabled(true);
  }
  if (message == "analysisFinished" || message == "analysisBadlyFinished")
  {
    setCalibratedModelAvailable(analysis_.hasValidResult());

    // emit signal to the StudyTreeView to create a window
    emit windowRequested(this, false);
  }
  else if (message == "informationMessageUpdated")
  {
    // emit signal to AnalysisWindow to update the information message
    emit messageChanged(analysis_.getInformationMessage().c_str());
  }
  else if (message == "progressValueChanged")
  {
    // emit signal to AnalysisWindow to update the progress bar
    emit progressValueChanged(analysis_.getProgressValue());
  }
  else if (message == "doeChanged")
  {
    if (convertAction_)
      convertAction_->setEnabled(analysis_.hasValidResult());
    if (convertPythonAction_)
      convertPythonAction_->setEnabled(analysis_.hasValidResult());
  }
  else if (message == "metamodelAvailable" && exportAction_)
  {
    exportAction_->setEnabled(analysis_.hasValidResult());
  }
  else if (message == "objectRemoved")
  {
    setCalibratedModelAvailable(false);

    if (hasChildren())
      qDebug() << "AnalysisItem::update(objectRemoved) has not to contain child\n";
    if (convertAction_)
    {
      emit numberMetamodelChanged(-1);
    }
    emit removeRequested(row());
  }
}


void AnalysisItem::extractData()
{
  emit dataExtractionWizardRequested(getParentStudyItem(), analysis_);
}
}
