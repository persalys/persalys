#include "persalys/MainWidget.hxx"
#include "persalys/MainWindow.hxx"
#include "persalys/MenuBar.hxx"
#include "persalys/PythonEnvironment.hxx"
#include "persalys/Actions.hxx"
#include "persalys/StudyManager.hxx"
#include "persalys/StudyItem.hxx"
#include "persalys/AnalysisWindow.hxx"
#include "persalys/AnalysisItem.hxx"
#include "persalys/SubWindowsStackedWidget.hxx"
#include "persalys/ModelEvaluation.hxx"

#include "openturns/OTtestcode.hxx"

#include <QtTest/QtTest>
#include <QApplication>
#include <QStandardItemModel>
#include <QSettings>
#include <QFile>
#include <QPushButton>

#ifdef PERSALYS_HAVE_PARAVIEW
#include <pqPVApplicationCore.h>
#endif

using namespace OT;
using namespace OT::Test;

using namespace PERSALYS;

namespace PERSALYS
{

class TestAutoSave : public QObject
{
  Q_OBJECT

private:
  MainWindow * mainWindow_;
  MainWidget * mainWidget_;
  StudyManager * manager_;
  QStandardItemModel * treeViewModel_;
  SubWindowsStackedWidget * stackedWidget_;
  MenuBar * menuBar_;
  bool originalAutoSaveState_;

  QString scriptFileName_ = "autosave_test_field_analyses.py";
  QString studyFileName_ = "autosave_test_study.xml";

private slots:
  void initTestCase()
  {
    mainWindow_ = new MainWindow;
    mainWindow_->show();

    mainWidget_ = mainWindow_->findChild<MainWidget*>();
    manager_ = mainWindow_->findChild<StudyManager*>();
    treeViewModel_ = static_cast<QStandardItemModel*>(mainWidget_->getStudyTree()->model());
    stackedWidget_ = mainWindow_->findChild<SubWindowsStackedWidget*>();
    menuBar_ = mainWindow_->findChild<MenuBar*>();
    QVERIFY(mainWidget_);
    QVERIFY(manager_);
    QVERIFY(treeViewModel_);
    QVERIFY(stackedWidget_);
    QVERIFY(menuBar_);

    // backup the user setting then enable the auto save
    originalAutoSaveState_ = QSettings().value("autoSave", true).toBool();
    QSettings().setValue("autoSave", true);

    // import 'test_field_analyses.xml' as a new study from its Python script:
    // the new study has never been saved (no file name)
    PERSALYS::Study theStudy(PERSALYS::Study::Open("test_field_analyses.xml"));
    PERSALYS::Study::Add(theStudy);
    QVERIFY(treeViewModel_->rowCount() == 1);
    auto * studyItem = static_cast<StudyItem*>(treeViewModel_->item(0));
    studyItem->exportPythonScript(scriptFileName_);
    mainWidget_->getActions()->closeAction()->trigger();
    QVERIFY(treeViewModel_->rowCount() == 0);

    QVERIFY(QFile(scriptFileName_).exists());
    manager_->importPythonScript(scriptFileName_);
    QVERIFY(treeViewModel_->rowCount() == 1);
  }

  void TestMenuAction() const
  {
    QAction * autoSaveAction = menuBar_->autoSaveAction();
    QVERIFY(autoSaveAction);
    QVERIFY(autoSaveAction->isCheckable());
    QVERIFY(autoSaveAction->isChecked());
    QVERIFY(QSettings().value("autoSave", true).toBool());

    // deactivate: the setting must be persisted
    autoSaveAction->trigger();
    QVERIFY(!autoSaveAction->isChecked());
    QVERIFY(!QSettings().value("autoSave", true).toBool());

    // reactivate: the setting must be persisted
    autoSaveAction->trigger();
    QVERIFY(autoSaveAction->isChecked());
    QVERIFY(QSettings().value("autoSave", true).toBool());
  }

  void TestNeverSavedStudy() const
  {
    auto * studyItem = static_cast<StudyItem*>(treeViewModel_->item(0));
    QVERIFY(studyItem);
    // the study has never been saved
    QVERIFY(studyItem->getStudy().getFileName().empty());

    // auto save does nothing: no dialog, no file
    manager_->autoSave(studyItem);
    QVERIFY(studyItem->getStudy().getFileName().empty());
    QVERIFY(studyItem->getStudy().getImplementation()->hasBeenModified());
  }

  void TestAutoSaveEnabled() const
  {
    auto * studyItem = static_cast<StudyItem*>(treeViewModel_->item(0));
    QVERIFY(studyItem);

    // save the study once: auto save can start
    QVERIFY(studyItem->save(studyFileName_));
    QVERIFY(QFile(studyFileName_).exists());
    QVERIFY(!studyItem->getStudy().getFileName().empty());
    QVERIFY(!studyItem->getStudy().getImplementation()->hasBeenModified());

    // modify the study
    studyItem->setData("autoSavedStudy", Qt::EditRole);
    QVERIFY(studyItem->getStudy().getImplementation()->hasBeenModified());

    // deactivated: the study is not saved
    QSettings().setValue("autoSave", false);
    manager_->autoSave(studyItem);
    QVERIFY(studyItem->getStudy().getImplementation()->hasBeenModified());

    // activated: the study is saved
    QSettings().setValue("autoSave", true);
    manager_->autoSave(studyItem);
    QVERIFY(!studyItem->getStudy().getImplementation()->hasBeenModified());

    // the saved file contains the last state of the study
    const PERSALYS::Study savedStudy(PERSALYS::Study::Open(studyFileName_.toStdString()));
    QVERIFY(savedStudy.getName() == "autoSavedStudy");
  }

  void TestAutoSaveAfterAnalysis() const
  {
    // find the window of an evaluation analysis
    const AnalysisWindow * analysisWindow = nullptr;
    const AnalysisItem * analysisItem = nullptr;
    for (const auto * window : stackedWidget_->findChildren<AnalysisWindow *>())
    {
      const auto * item = dynamic_cast<AnalysisItem*>(window->getItem());
      if (item && dynamic_cast<ModelEvaluation*>(item->getAnalysis().getImplementation().get()))
      {
        analysisWindow = window;
        analysisItem = item;
        break;
      }
    }
    QVERIFY(analysisWindow);
    QVERIFY(analysisItem);

    auto * studyItem = static_cast<StudyItem*>(treeViewModel_->item(0));
    QVERIFY(studyItem);
    QVERIFY(!studyItem->getStudy().getFileName().empty());

    // modify the study
    studyItem->setData("autoSavedStudyBis", Qt::EditRole);
    QVERIFY(studyItem->getStudy().getImplementation()->hasBeenModified());

    // launch the analysis in a separate thread
    QPushButton * runButton = analysisWindow->findChild<QPushButton*>("runbutton");
    QVERIFY(runButton);
    QSignalSpy spy(analysisItem, SIGNAL(windowRequested(QObject*, bool)));
    runButton->click();
    // wait for the analysis to finish
    QVERIFY(spy.wait(5000));
    QCOMPARE(spy.count(), 1);
    // wait for the processing of the queued auto save request
    QTest::qWait(500);

    // the study has been automatically saved after the end of the analysis
    QVERIFY(!studyItem->getStudy().getImplementation()->hasBeenModified());
    const PERSALYS::Study savedStudy(PERSALYS::Study::Open(studyFileName_.toStdString()));
    QVERIFY(savedStudy.getName() == "autoSavedStudyBis");
  }

  void TestNoAutoSaveAfterAnalysisWhenDeactivated() const
  {
    const QList<AnalysisWindow *> analysisWindows = stackedWidget_->findChildren<AnalysisWindow *>();
    const AnalysisWindow * analysisWindow = nullptr;
    const AnalysisItem * analysisItem = nullptr;
    for (AnalysisWindow * window : analysisWindows)
    {
      const auto * item = dynamic_cast<AnalysisItem*>(window->getItem());
      if (item && dynamic_cast<ModelEvaluation*>(item->getAnalysis().getImplementation().get()))
      {
        analysisWindow = window;
        analysisItem = item;
        break;
      }
    }
    QVERIFY(analysisWindow);
    QVERIFY(analysisItem);

    auto * studyItem = static_cast<StudyItem*>(treeViewModel_->item(0));
    QVERIFY(studyItem);
    QVERIFY(!studyItem->getStudy().getImplementation()->hasBeenModified());

    // modify the study then deactivate the auto save
    studyItem->setData("autoSavedStudyTer", Qt::EditRole);
    QVERIFY(studyItem->getStudy().getImplementation()->hasBeenModified());
    QSettings().setValue("autoSave", false);

    // launch the analysis in a separate thread
    QPushButton * runButton = analysisWindow->findChild<QPushButton*>("runbutton");
    QVERIFY(runButton);
    QSignalSpy spy(analysisItem, SIGNAL(windowRequested(QObject*, bool)));
    runButton->click();
    // wait for the analysis to finish
    QVERIFY(spy.wait(5000));
    QCOMPARE(spy.count(), 1);
    // wait for the processing of the queued auto save request
    QTest::qWait(500);

    // the study has NOT been saved: it is still modified
    QVERIFY(studyItem->getStudy().getImplementation()->hasBeenModified());
    const PERSALYS::Study savedStudy(PERSALYS::Study::Open(studyFileName_.toStdString()));
    QVERIFY(savedStudy.getName() == "autoSavedStudyBis");

    // restore the auto save
    QSettings().setValue("autoSave", true);
  }

  void cleanupTestCase()
  {
    // close the study
    if (treeViewModel_->rowCount())
    {
      auto * studyItem = static_cast<StudyItem*>(treeViewModel_->item(0));
      if (studyItem->getStudy().getImplementation()->hasBeenModified())
        studyItem->save(studyFileName_);
      manager_->close(studyItem);
    }
    QVERIFY(treeViewModel_->rowCount() == 0);

    // remove the created files
    QFile::remove(scriptFileName_);
    QFile::remove(studyFileName_);

    // restore the user setting
    QSettings().setValue("autoSave", originalAutoSaveState_);
  }
};
}


int main(int argc, char **argv)
{
  TESTPREAMBLE;
  OStream fullprint(std::cout);

  // Python Environment
  PythonEnvironment env;
  {
    QApplication app(argc, argv);
#ifdef PERSALYS_HAVE_PARAVIEW
    pqPVApplicationCore appPV(argc, argv);
    QApplication::instance()->installEventFilter(&appPV);
#endif
    // use the same settings backend as the application, with a test-specific
    // identity to avoid modifying the user settings
    QCoreApplication::setOrganizationName("Persalys");
    QCoreApplication::setApplicationName("persalys_test_autosave");
    QSettings::setDefaultFormat(QSettings::IniFormat);
    PERSALYS::TestAutoSave tc;
    return QTest::qExec(&tc, argc, argv);
  }
}

#include "t_StudyManager_autosave.moc"
