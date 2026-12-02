//                                               -*- C++ -*-
/**
 *  @brief QObject managing study objects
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
#include "persalys/StudyManager.hxx"

#include "persalys/StudyItem.hxx"
#include "persalys/AnalysisItem.hxx"
#include "persalys/WindowFactory.hxx"

#include "persalys/AnalysisWindow.hxx"
#include "persalys/FileTools.hxx"
#include "persalys/TranslationManager.hxx"

#include "persalys/DesignOfExperimentEvaluationWizard.hxx"
#include "persalys/ExtractDataFieldWizard.hxx"
#include "persalys/ObservationsWizard.hxx"
#include "persalys/MetaModelExportWizard.hxx"
#include "persalys/PolynomialRegressionAnalysis.hxx"
#include "persalys/KrigingAnalysis.hxx"
#include "persalys/FunctionalChaosAnalysis.hxx"
#include "persalys/PythonPhysicalModel.hxx"
#include "persalys/PythonPhysicalModelPropertiesDialog.hxx"
#include "persalys/ImportEvaluationsWizard.hxx"
#include "persalys/DesignOfExperimentExportWizard.hxx"
#include "persalys/CalibratedModelExportWizard.hxx"
#include "persalys/CalibrationAnalysis.hxx"

#include <QFileDialog>
#include <QApplication>
#include <QMessageBox>
#include <QDebug>
#include <QPointer>
#include <QSettings>

#include <openturns/OTtestcode.hxx>

using namespace OT;

namespace PERSALYS
{

StudyManager::StudyManager(MainWidget * mainWidget, QObject * parent)
  : QObject(parent)
  , mainWidget_(mainWidget)
{
  connect(mainWidget_->getStudyTree(), &StudyTreeView::windowRequested, this, &StudyManager::createWindow);

  connect(mainWidget_->getActions()->newAction(), &QAction::triggered, this, &StudyManager::createStudy);
  connect(mainWidget_->getActions()->openAction(), &QAction::triggered, this, [this]() { open(); });
  connect(mainWidget_->getActions()->saveAction(), &QAction::triggered, this, &StudyManager::saveCurrent);
  connect(mainWidget_->getActions()->saveAsAction(), &QAction::triggered, this, &StudyManager::saveAsCurrent);
  connect(mainWidget_->getActions()->closeAction(), &QAction::triggered, this, &StudyManager::closeCurrent);
  connect(mainWidget_->getActions()->importPyAction(), &QAction::triggered, this, [this]() { importPythonScript(); });
}


void StudyManager::showErrorMessage(const QString &message)
{
  QMessageBox::critical(mainWidget_, tr("Error"), message);
}


void StudyManager::updateView(SubWindow * window)
{
  if (!window || !window->getItem())
  {
    qDebug() << "Error in StudyManager::updateView : empty pointer";
    return;
  }
  mainWidget_->getSubWindowsStackedWidget()->addSubWindow(window);
  mainWidget_->getStudyTree()->setCurrentIndex(window->getItem()->index());
  mainWidget_->getStudyTree()->setExpanded(window->getItem()->index(), true);
}


void StudyManager::createStudy()
{
  // create a new study with an available name
  Study study(Study::GetAvailableName(tr("Study_").toStdString()));
  Study::Add(study);
}


// --------------- WIZARD CREATION ---------------


void StudyManager::openAnalysisWizard(QObject *obj, const Analysis &analysis, const bool isGeneralWizard)
{
  auto * item = qobject_cast<StudyItem*>(obj);
  Q_ASSERT(item);

  String errorMessage = "";
  if (!analysis.canBeLaunched(errorMessage))
  {
    showErrorMessage(TranslationManager::GetTranslatedErrorMessage(errorMessage));
    return;
  }

  QPointer<AnalysisWizard> wizard{WindowFactory::GetAnalysisWizard(analysis, isGeneralWizard, mainWidget_)};

  if (wizard)
  {
    wizard->setAttribute(Qt::WA_DeleteOnClose);
    connect(wizard, &QDialog::accepted, [item, wizard]() {
      item->getStudy().add(wizard->getAnalysis());
    });

    wizard->open();
  }
}


void StudyManager::modifyAnalysis(QObject* obj)
{
  auto * item = qobject_cast<AnalysisItem*>(obj);
  Q_ASSERT(item);
  QPointer<AnalysisWizard> wizard{WindowFactory::GetAnalysisWizard(item->getAnalysis(), false, mainWidget_)};

  if (wizard)
  {
    wizard->setAttribute(Qt::WA_DeleteOnClose);
    connect(wizard, &QDialog::accepted, [item, wizard]() {
      item->updateAnalysis(wizard->getAnalysis());
    });

    wizard->open();
  }
}


void StudyManager::openDesignOfExperimentEvaluationWizard(const Analysis& analysis, const bool isGeneralWizard)
{
  DesignOfExperimentEvaluationWizard * wizard = new DesignOfExperimentEvaluationWizard(analysis, isGeneralWizard, mainWidget_);

  if (wizard)
  {
    if (wizard->exec())
      wizard->getAnalysis().getImplementation().get()->notify("EvaluationItemRequested");
    delete wizard;
  }
}

void StudyManager::openImportEvaluationsWizard(const QObject *obj, const Analysis &analysis)
{
  auto * item = qobject_cast<StudyItem*>(const_cast<QObject*>(obj));

  QPointer<ImportEvaluationsWizard> wizard(new ImportEvaluationsWizard(analysis, mainWidget_));
  wizard->setAttribute(Qt::WA_DeleteOnClose);

  connect(wizard, &QDialog::accepted, [item, analysis, wizard](){
      const auto * implementation = dynamic_cast<DesignOfExperimentEvaluation*>(analysis.getImplementation().get());

      Analysis newAnalysis{wizard->getAnalysis()};
      const auto * newImplementation = dynamic_cast<DesignOfExperimentEvaluation*>(newAnalysis.getImplementation().get());

      DesignOfExperimentEvaluation * modifiedImplementation{implementation->clone()};
      try
      {
        modifiedImplementation->checkAndSetEvaluations(newImplementation->getResult().getDesignOfExperiment());
        Analysis modifiedAnalysis{modifiedImplementation};
        item->getStudy().remove(analysis);
        item->getStudy().add(modifiedAnalysis);
      }
      catch (const InvalidArgumentException &e)
      {
        const QString message{e.what()};
        if (message.contains("The physical model does not contain an output named"))
          QMessageBox::warning(QApplication::activeWindow(),
            tr("Select corresponding output"),
            tr("Please select which column corresponds to which output.")
          );
        else
          QMessageBox::warning(QApplication::activeWindow(),
            tr("Invalid dimension"),
            tr("The sample contained in the CSV must have the same size and dimension as the one contained in this design of experiment.")
          );
      }
      catch (const Test::TestFailed&)
      {
        QMessageBox::warning(QApplication::activeWindow(),
          tr("Wrong values"),
          tr("The input values contained in the CSV file do not match the values of this design of experiments.")
        );
      }
      catch (const std::exception &e)
      {
        // should never happen, debug if it does
        QMessageBox::warning(QApplication::activeWindow(),
          tr("Error"),
          tr("An error occurred while importing the evaluations: %1").arg(e.what())
        );
      }
  });

  wizard->open();
}

void StudyManager::openObservationsWizard(QObject *obj, const PhysicalModel &physicalModel, const QString &obsName)
{
  auto * item = qobject_cast<StudyItem*>(obj);
  Q_ASSERT(item);
  ObservationsWizard * wizard = new ObservationsWizard(physicalModel, obsName.toStdString(), mainWidget_);

  if (wizard)
  {
    if (wizard->exec())
      item->getStudy().add(wizard->getDesignOfExperiment());
    delete wizard;
  }
}


void StudyManager::openExtractDataFieldWizard(QObject *obj, const Analysis &analysis)
{
  auto * item = qobject_cast<StudyItem*>(obj);
  Q_ASSERT(item);
  ExtractDataFieldWizard * wizard = new ExtractDataFieldWizard(analysis, mainWidget_);

  if (wizard)
  {
    if (wizard->exec())
      item->getStudy().add(wizard->getDataModel());
    delete wizard;
  }
}

void StudyManager::openMetamodelExportWizard(QObject *obj, const Analysis& analysis, const bool isGeneralWizard)
{
  auto * item = qobject_cast<StudyItem*>(obj);
  Q_ASSERT(item);

  QPointer<MetaModelExportWizard> wizard{new MetaModelExportWizard(analysis, isGeneralWizard, mainWidget_)};
  wizard->setAttribute(Qt::WA_DeleteOnClose);

  connect(wizard, &QDialog::accepted, [this, item, wizard](){
    try
    {
      const auto * metaModelAnalysis =
        dynamic_cast<MetaModelAnalysis*>(wizard->getAnalysis().getImplementation().get());
      const MetaModelExportWizard::ExportType exportType = wizard->getExportType();
      if (exportType == MetaModelExportWizard::Symbolic)
        item->appendMetaModelItem(metaModelAnalysis->getMetaModel());
      else
        item->appendPythonMetaModelItem(metaModelAnalysis->asPythonPhysicalModel(item->getStudy()));
    }
    catch (const std::exception & e)
    {
      showErrorMessage(tr("An error occurred while adding the metamodel:\n%1").arg(e.what()));
    }
    catch (...)
    {
      showErrorMessage(tr("An unknown error occurred while adding the metamodel."));
    }
  });

  wizard->open();
}

void StudyManager::openDesignOfExperimentExportWizard(const QObject *obj)
{
  const auto * item = qobject_cast<const StudyItem*>(obj);
  Q_ASSERT(item);
  
  QPointer<DesignOfExperimentExportWizard> wizard{new DesignOfExperimentExportWizard(item, mainWidget_)};
  wizard->setAttribute(Qt::WA_DeleteOnClose);
  connect(wizard, &QDialog::accepted, [this, item, wizard](){
    try
    {
      const auto * doeEvaluation =
        dynamic_cast<const DesignOfExperimentEvaluation*>(wizard->getAnalysis().getImplementation().get());
      if (!doeEvaluation)
      {
        showErrorMessage(tr("The design of experiments could not be retrieved."));
        return;
      }
      Study study = item->getStudy();
      study.addDoEAsDataSet(*doeEvaluation);
    }
    catch (const std::exception & e)
    {
      showErrorMessage(tr("An error occurred while adding the design of experiments:\n%1")
                         .arg(e.what()));
    }
    catch (...)
    {
      showErrorMessage(tr("An unknown error occurred while adding the design of experiments."));
    }
  });

  wizard->open();
}

void StudyManager::openCalibratedModelExportWizard(const QObject *obj, const PhysicalModel & physicalModel)
{
  auto * item = qobject_cast<StudyItem*>(const_cast<QObject*>(obj));
  Q_ASSERT(item);

  QPointer<CalibratedModelExportWizard> wizard{new CalibratedModelExportWizard(item, physicalModel, mainWidget_)};
  wizard->setAttribute(Qt::WA_DeleteOnClose);
  connect(wizard, &QDialog::accepted, this, [this, item, wizard](){
    const auto * calibration = dynamic_cast<const CalibrationAnalysis*>(wizard->getAnalysis().getImplementation().get());
    if (!calibration)
      return;

    try
    {
      item->appendCalibratedModelItem(calibration->getCalibratedModel());
    }
    catch (const std::exception & e)
    {
      showErrorMessage(QString::fromUtf8(e.what()));
    }
  });

  wizard->open();
}

void StudyManager::openProperties(Item* item) const
{
  const PhysicalModelItem * pmItem = dynamic_cast<PhysicalModelItem*>(item);
  if (pmItem)
  {
    PythonPhysicalModel * model = dynamic_cast<PythonPhysicalModel*>(pmItem->getPhysicalModel().getImplementation().get());
    if (model)
    {
      PythonPhysicalModelPropertiesDialog * propertiesDialog = new PythonPhysicalModelPropertiesDialog(model);
      propertiesDialog->open();
    }
  }
}


// --------------- OPEN ANALYSIS WINDOW ---------------

void StudyManager::openAnalysisWindow(const QObject *obj, const Analysis &analysis)
{
  const auto * item = qobject_cast<const StudyItem*>(obj);
  Q_ASSERT(item);
  String errorMessage = "";
  if (!analysis.canBeLaunched(errorMessage))
  {
    showErrorMessage(TranslationManager::GetTranslatedErrorMessage(errorMessage));
  }
  else
  {
    item->getStudy().add(analysis);
  }
}


// --------------- WINDOW CREATION ---------------


void StudyManager::createWindow(Item *item)
{
  if (!item)
    return;

  // connections
  connect(item, &AnalysisItem::showErrorMessageRequested, this, &StudyManager::showErrorMessage);
  connect(item, &AnalysisItem::changeCurrentItemRequested, mainWidget_->getStudyTree(), &StudyTreeView::setCurrentIndex);

  connect(item, QOverload<QObject*, const Analysis&, bool>::of(&ItemFactory::wizardRequested), this, &StudyManager::openAnalysisWizard);
  connect(item, &AnalysisItem::doeEvaluationWizardRequested, this, &StudyManager::openDesignOfExperimentEvaluationWizard);
  connect(item, &AnalysisItem::mmExportWizardRequested, this, &StudyManager::openMetamodelExportWizard);
  connect(item, &ItemFactory::doeExportWizardRequested, this, &StudyManager::openDesignOfExperimentExportWizard);
  connect(item, &ItemFactory::calibratedModelExportWizardRequested, this, &StudyManager::openCalibratedModelExportWizard);
  connect(item, &Item::openPropertiesRequested, [item, this] () {
    openProperties(item);
  });
  connect(item, &AnalysisItem::observationsWizardRequested, this, &StudyManager::openObservationsWizard);

  connect(item, &AnalysisItem::analysisRequested, this, &StudyManager::openAnalysisWindow);

  connect(item, QOverload<Item*>::of(&Item::windowRequested), this, &StudyManager::createWindow);
  connect(item, QOverload<QObject*, bool>::of(&Item::windowRequested), this, &StudyManager::createAnalysisWindow);

  connect(item, &AnalysisItem::exportRequested, this, &StudyManager::exportPythonScript);
  connect(item, &AnalysisItem::saveRequested, this, &StudyManager::save);
  connect(item, &AnalysisItem::saveAsRequested, this, &StudyManager::saveAs);
  connect(item, &AnalysisItem::autoSaveRequested, this, &StudyManager::autoSave);
  connect(item, &AnalysisItem::closeRequested, this, &StudyManager::close);

  // window
  SubWindow * window = WindowFactory::GetWindow(item, mainWidget_);
  updateView(window);
}


void StudyManager::createAnalysisWindow(QObject* obj, const bool createConnections)
{
  auto * item = qobject_cast<AnalysisItem*>(obj);
  if (!item)
    return;

  if (createConnections)
  {
    // connections
    connect(item, &AnalysisItem::showErrorMessageRequested, this, &StudyManager::showErrorMessage);
    connect(item, &AnalysisItem::modifyAnalysisRequested, this, &StudyManager::modifyAnalysis);
    connect(item, &AnalysisItem::dataExtractionWizardRequested, this, &StudyManager::openExtractDataFieldWizard);
    connect(item, QOverload<QObject*, bool>::of(&Item::windowRequested), this, &StudyManager::createAnalysisWindow);
    connect(item, QOverload<QObject*, const Analysis&, bool>::of(&ItemFactory::wizardRequested), this, &StudyManager::openAnalysisWizard);
    connect(item, &AnalysisItem::doeEvaluationWizardRequested, this, &StudyManager::openDesignOfExperimentEvaluationWizard);
    connect(item, &AnalysisItem::pythonMetamodelExportRequested, this, &StudyManager::exportMetamodelPython);
    connect(item, &AnalysisItem::evaluationsImportRequested, this,  &StudyManager::openImportEvaluationsWizard);
  }

  // do removeSubWindow if the analysis run method has been launched from a Python script
  item->emitRemoveWindowRequested();

  SubWindow * window = nullptr;
  QString message = "";

  try
  {
    window = WindowFactory::GetAnalysisWindow(item, mainWidget_);
    if (window)
      updateView(window);
  }
  catch (const Exception &e)
  {
    qDebug() << e.where() << ": " << e.what();
    message = tr("Impossible to create a result window");
  }
  catch (const std::exception& ex)
  {
    qDebug() << "Error when building the analysis window: " << ": " << ex.what();
    message = tr("Impossible to create a result window");
  }

  // if analysis type not recognized
  // if error when building window
  // if analysis does not have valid result
  if (!window)
  {
    AnalysisWindow * analysisWindow = new AnalysisWindow(item, this, mainWidget_);
    if (!message.isEmpty())
      analysisWindow->setErrorMessage(message);
    updateView(analysisWindow);
  }
}


// --------------- IMPORT/EXPORT FILE ---------------

bool StudyManager::analysisInProgress() const
{
  for (int i = 0; i < mainWidget_->getStudyTree()->model()->rowCount(); ++i)
    if (mainWidget_->getStudyTree()->getItem(i)->analysisInProgress())
      return true;
  return false;
}


void StudyManager::importPythonScript(const QString &fileToImport)
{
  // check if an analysis is running
  if (analysisInProgress())
  {
    showErrorMessage("Cannot import a Python script when an analysis is running.");
    return;
  }
  // if there are studies in the tree view : propose to close them
  if (mainWidget_->getStudyTree()->model()->rowCount())
  {
    int ret = QMessageBox::warning(mainWidget_,
                                   tr("Warning"),
                                   tr("Cannot import a Python script when other studies are opened.\nDo you want to continue and close the other studies?"),
                                   QMessageBox::Cancel | QMessageBox::Ok,
                                   QMessageBox::Ok);
    if (ret == QMessageBox::Ok)
    {
      if (!closeAll())
        return;
    }
    else
      return;
  }

  QString fileName = fileToImport;
  if (fileName.isEmpty())
    fileName = QFileDialog::getOpenFileName(mainWidget_,
                                            tr("Import Python..."),
                                            FileTools::GetCurrentDir(),
                                            tr("Python source files (*.py)"));

  if (!fileName.isEmpty())
  {
    QFile file(fileName);
    FileTools::SetCurrentDir(fileName);

    // check
    if (!file.open(QFile::ReadOnly))
    {
      QMessageBox::warning(mainWidget_,
                           tr("Warning"),
                           tr("Cannot read file %1:\n%2").arg(fileName).arg(file.errorString()));
    }
    else
    {
      const QString command("__file__ = \"" + fileName.toUtf8() + "\"; exec(open(u\"" + fileName.toUtf8() + "\", encoding=\"utf-8\").read())");
      emit commandExecutionRequested(command);
    }
  }
}


void StudyManager::exportPythonScript()
{
  StudyItem * item = qobject_cast<StudyItem *>(sender());

  if (!item)
  {
    qDebug() << "StudyManager::exportPythonScript : item NULL\n";
    showErrorMessage(tr("Can not export the current study"));
    return;
  }

  const QString fileName = QFileDialog::getSaveFileName(mainWidget_,
                           tr("Export Python..."),
                           FileTools::GetCurrentDir() + QDir::separator() + item->data(Qt::DisplayRole).toString(),
                           tr("Python source files (*.py)"));

  if (!fileName.isEmpty())
    try
    {
      item->exportPythonScript(fileName);
    }
    catch (const std::exception &ex)
    {
      showErrorMessage(tr("An error occurred during export:\n%1").arg(ex.what()));
    }
    catch (...)
    {
      showErrorMessage(tr("An unknown error occurred during export."));
    }
}


void StudyManager::exportMetamodelPython(const PhysicalModel & metamodel)
{
  AnalysisItem * item = qobject_cast<AnalysisItem *>(sender());

  if (!item)
  {
    qDebug() << "StudyManager::exportMetamodelPython : item NULL\n";
    showErrorMessage(tr("Can not export the current study"));
    return;
  }

  QString fileName = QFileDialog::getSaveFileName(mainWidget_,
                           tr("Export Python..."),
                           FileTools::GetCurrentDir() + QDir::separator() + item->data(Qt::DisplayRole).toString() + QString(".py"),
                           tr("Python source files (*.py)"));

  const QFileInfo fi(fileName);
  if (fi.suffix().isEmpty())
    fileName += ".py";

  if (!fileName.isEmpty())
    metamodel.exportStandalonePythonScript(fileName.toStdString());
}

// --------------- SAVE FILE ---------------

void StudyManager::saveCurrent()
{
  Item * item = mainWidget_->getStudyTree()->getCurrentItem();
  if (!item)
  {
    qDebug() << "StudyManager::saveCurrent : item NULL\n";
    return;
  }

  save(item->getParentStudyItem());
}


void StudyManager::saveAsCurrent()
{
  Item * item = mainWidget_->getStudyTree()->getCurrentItem();
  if (!item)
  {
    qDebug() << "StudyManager::saveCurrent : item NULL\n";
    return;
  }

  saveAs(item->getParentStudyItem());
}


bool StudyManager::save(QObject* obj)
{
  auto * studyItem = qobject_cast<StudyItem*>(obj);
  if (!studyItem)
  {
    qDebug() << "StudyManager::save : item NULL\n";
    showErrorMessage(tr("Can not save the current study"));
    return false;
  }
  const QFileInfo file(QString::fromUtf8(studyItem->getStudy().getFileName().c_str()));
  if (file.exists())
  {
    studyItem->save(QDir::toNativeSeparators(file.absoluteFilePath()).toUtf8().data());
    emit recentFilesListChanged(file.absoluteFilePath().toUtf8().data());
    return true;
  }
  else
  {
    return saveAs(studyItem);
  }
}


void StudyManager::autoSave(QObject* obj) const
{
  // the auto save can be deactivated from the Tools menu
  if (!QSettings().value("autoSave", true).toBool())
    return;

  auto * studyItem = qobject_cast<StudyItem*>(obj);
  if (!studyItem)
  {
    qDebug() << "StudyManager::autoSave : item NULL\n";
    return;
  }

  // the study must have been saved once: if it has never been saved,
  // do not open a 'Save as' dialog, skip silently
  const QFileInfo file(QString::fromUtf8(studyItem->getStudy().getFileName().c_str()));
  if (!file.exists())
    return;

  // save the study in its existing file
  studyItem->save(QDir::toNativeSeparators(file.absoluteFilePath()).toUtf8().data());
}


bool StudyManager::saveAs(QObject* obj)
{
  auto * studyItem = qobject_cast<StudyItem*>(obj);
  if (!studyItem)
  {
    qDebug() << "StudyManager::saveAs : item NULL\n";
    showErrorMessage(tr("Can not save the current study as"));
    return false;
  }

  QString fileName = QFileDialog::getSaveFileName(mainWidget_,
                           tr("Save study..."),
                           FileTools::GetCurrentDir() + QDir::separator() + studyItem->data(Qt::DisplayRole).toString(),
                           tr("XML files (*.xml)"));

  if (fileName.isEmpty())
    return false;

  if (!fileName.endsWith(".xml"))
    fileName += ".xml";

  const bool ret = studyItem->save(fileName);
  if (ret)
    emit recentFilesListChanged(fileName);
  return ret;
}


// --------------- OPEN FILE ---------------

void StudyManager::open(const QString& recentFileName)
{
  QString fileName = recentFileName;

  // if signal from a button (and not open a recent file)
  if (fileName.isEmpty())
  {
    fileName = QFileDialog::getOpenFileName(mainWidget_,
                                            tr("Open an existing study"),
                                            FileTools::GetCurrentDir(),
                                            tr("XML files (*.xml)"));
    if (fileName.isEmpty())
      return;
  }

  const QFileInfo file(fileName);

  // check file
  if (!file.exists())
  {
    showErrorMessage(tr("The file '%1' does not exist.").arg(fileName));
    return;
  }
  else if (Study::GetFileNames().contains(file.absoluteFilePath().toUtf8().constData()))
  {
    showErrorMessage(tr("The file '%1' is already opened.").arg(fileName));
    return;
  }

  // open study
  QApplication::setOverrideCursor(Qt::WaitCursor);
  try
  {
    Study newStudy(Study::Open(fileName.toUtf8().constData()));
    Study::Add(newStudy);
    emit recentFilesListChanged(fileName);
    QApplication::restoreOverrideCursor();
  }
  catch (const std::exception & ex)
  {
    QApplication::restoreOverrideCursor();
    showErrorMessage(tr("An error has occurred when reading the file '%1'. \nMaybe objects are not opened.\n").arg(fileName) + ex.what());
  }

  // update QSettings
  FileTools::SetCurrentDir(fileName);
}


// --------------- CLOSE FILE ---------------

bool StudyManager::close(QObject* obj)
{
  auto * studyItem = qobject_cast<StudyItem*>(obj);
  if (!studyItem)
  {
    qDebug() << "StudyManager::close : item NULL\n";
    showErrorMessage(tr("Can not close the current study"));
    return false;
  }

  // check if an analysis is running
  if (studyItem->analysisInProgress())
  {
    showErrorMessage(tr("Can not remove a study when one of its analyses is running."));
    return false;
  }

  // if study has been modified: ask to save it before closing it
  if (studyItem->getStudy().getImplementation().get()->hasBeenModified())
  {
    const int ret = QMessageBox::warning(mainWidget_,
                                         tr("Warning"),
                                         tr("Do you want to save the study '%1' [%2]?").arg(studyItem->getStudy().getName().c_str())
                                         .arg(studyItem->getStudy().getFileName().c_str()),
                                         QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel,
                                         QMessageBox::Save);
    if (ret == QMessageBox::Cancel)
    {
      return false;
    }
    else if (ret == QMessageBox::Save)
    {
      if (!save(studyItem))
      {
        return false;
      }
    }
  }
  // remove instance
  Study::Remove(studyItem->getStudy());

  return true;
}


bool StudyManager::closeCurrent()
{
  Item * item = mainWidget_->getStudyTree()->getCurrentItem();
  if (!item)
  {
    qDebug() << "StudyManager::closeCurrent : item NULL\n";
    return false;
  }

  return close(item->getParentStudyItem());
}


bool StudyManager::closeAll()
{
  while (mainWidget_->getStudyTree()->model()->hasChildren())
  {
    mainWidget_->getStudyTree()->setCurrentIndex(mainWidget_->getStudyTree()->model()->index(0, 0));

    if (!closeCurrent())
      return false;
  }
  return true;
}
}
