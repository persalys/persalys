//                                               -*- C++ -*-
/**
 *  @brief Test calibrated model export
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
#include "persalys/AnalysisItem.hxx"
#include "persalys/CalibrationAnalysis.hxx"
#include "persalys/DiagramPushButton.hxx"
#include "persalys/Observations.hxx"
#include "persalys/PhysicalModelDiagramItem.hxx"
#include "persalys/PhysicalModelDiagramWindow.hxx"
#include "persalys/Study.hxx"
#include "persalys/StudyItem.hxx"
#include "persalys/StudyTreeViewModel.hxx"
#include "persalys/SymbolicPhysicalModel.hxx"

#include <openturns/CovarianceMatrix.hxx>
#include <openturns/Normal.hxx>
#include <openturns/Uniform.hxx>

#include <QtTest/QtTest>
#include <QApplication>

#include <cmath>

using namespace OT;

namespace PERSALYS
{
class TestCalibratedModelExportWizard : public QObject
{
  Q_OBJECT

public:
  TestCalibratedModelExportWizard()
  {
    Input a("a", 1., Normal(1., 0.1));
    Input b("b", 0.5, Uniform(0., 1.));
    Output y("y");
    model_ = SymbolicPhysicalModel("model", InputCollection{a, b}, OutputCollection{y}, {"a * b"});

    const UnsignedInteger size = 20;
    Sample bSample(Uniform(0., 1.).getSample(size));
    bSample.setDescription(Description(1, "b"));
    Sample ySample(size, 1);
    for (UnsignedInteger i = 0; i < size; ++i)
      ySample[i][0] = 2. * bSample[i][0];
    ySample.setDescription(Description(1, "y"));

    observations_ = Observations("observations", model_);
    observations_.setInputSample(bSample);
    observations_.setOutputSample(ySample);
  }

private:
  SymbolicPhysicalModel model_;
  Observations observations_;

  QAction * findCalibratedModelExportAction(AnalysisItem & item) const
  {
    for (QAction * action : item.getActions())
      if (action->text() == "Export calibrated model")
        return action;
    return nullptr;
  }

private slots:
  void TestWizardSelection()
  {
    Study study;
    PhysicalModel model(observations_.getPhysicalModel());
    study.add(model);
    study.add(observations_);

    CalibrationAnalysis leastSquares("leastSquares", observations_);
    leastSquares.run();
    study.add(leastSquares);

    CalibrationAnalysis gaussian("gaussian", observations_);
    gaussian.setMethodName("GaussianLinear");
    CovarianceMatrix errorCovariance(1);
    errorCovariance(0, 0) = 1e-4;
    gaussian.setErrorCovariance(errorCovariance);
    gaussian.run();
    study.add(gaussian);

    // an analysis without result must not be proposed
    CalibrationAnalysis notRun("notRun", observations_);
    study.add(notRun);

    StudyItem studyItem(study);
    CalibratedModelExportWizard wizard(&studyItem, model);
    wizard.show();

    QVERIFY2(wizard.calibrationComboBox_->count() == 2,
             "Only calibrations with a valid result should appear in the combobox");
    QVERIFY2(wizard.calibrationComboBox_->itemText(0) == "leastSquares", "Wrong first calibration");
    QVERIFY2(wizard.calibrationComboBox_->itemText(1) == "gaussian", "Wrong second calibration");

    wizard.calibrationComboBox_->setCurrentIndex(1);
    QVERIFY2(wizard.getAnalysis().getName() == "gaussian", "Wrong selected calibration");
  }


  void TestContextMenuAction()
  {
    CalibrationAnalysis validCalibration("validCalibration", observations_);
    validCalibration.run();
    AnalysisItem validItem(validCalibration);
    QAction * exportAction = findCalibratedModelExportAction(validItem);
    QVERIFY2(exportAction, "The calibrated model export action must exist");
    QVERIFY2(exportAction->isEnabled(), "The calibrated model export action must be enabled");

    QSignalSpy availabilitySpy(&validItem, &AnalysisItem::calibratedModelAvailabilityChanged);
    validItem.getAnalysis().run();
    QCOMPARE(availabilitySpy.count(), 2);
    QCOMPARE(availabilitySpy.at(0).at(0).toBool(), false);
    QCOMPARE(availabilitySpy.at(1).at(0).toBool(), true);
    QVERIFY2(exportAction->isEnabled(), "The calibrated model export action must be re-enabled after a rerun");

    CalibrationAnalysis notRun("notRun", observations_);
    AnalysisItem notRunItem(notRun);
    exportAction = findCalibratedModelExportAction(notRunItem);
    QVERIFY2(exportAction, "The calibrated model export action must exist");
    QVERIFY2(!exportAction->isEnabled(), "The calibrated model export action must be disabled without a result");
  }


  void TestLoadedStudyDiagramValidity()
  {
    Study study;
    PhysicalModel model(observations_.getPhysicalModel());
    study.add(model);
    study.add(observations_);

    CalibrationAnalysis calibration("calibration", study.getDataModels()[0]);
    calibration.run();
    study.add(calibration);

    StudyTreeViewModel treeModel;
    treeModel.appendItem(study);


    const QModelIndexList indexes = treeModel.match(
      treeModel.index(0, 0), Qt::UserRole, "PhysicalModelDiagramItem", -1, Qt::MatchRecursive);
    QVERIFY2(indexes.size() == 1, "The physical model diagram item must have been created");
    auto * physicalModelItem = dynamic_cast<PhysicalModelDiagramItem*>(treeModel.itemFromIndex(indexes[0]));
    QVERIFY2(physicalModelItem, "The physical model diagram item must have the expected type");

    PhysicalModelDiagramWindow diagramWindow(physicalModelItem);

    DiagramPushButton * exportButton = nullptr;
    for (QWidget * widget : QApplication::allWidgets())
    {
      auto * button = dynamic_cast<DiagramPushButton*>(widget);
      if (button && button->text() == "Export\ncalibrated\nmodel")
        exportButton = button;
    }

    QVERIFY2(exportButton, "The calibrated model export button must exist");
    QVERIFY2(exportButton->isEnabled(), "The calibrated model export button must be enabled when loading a study");
  }


  void TestExportedModels()
  {
    Study study;
    PhysicalModel model(observations_.getPhysicalModel());
    study.add(model);
    study.add(observations_);

    CalibrationAnalysis leastSquares("leastSquares", observations_);
    leastSquares.run();
    study.add(leastSquares);

    CalibrationAnalysis gaussian("gaussian", observations_);
    gaussian.setMethodName("GaussianLinear");
    CovarianceMatrix errorCovariance(1);
    errorCovariance(0, 0) = 1e-4;
    gaussian.setErrorCovariance(errorCovariance);
    gaussian.run();
    study.add(gaussian);

    const PhysicalModel leastSquaresModel(leastSquares.getCalibratedModel());
    const Input calibratedInput(leastSquaresModel.getInputByName("a"));
    QVERIFY2(calibratedInput.isStochastic(), "Least-squares calibrated input must be stochastic");
    QVERIFY2(std::abs(calibratedInput.getValue() - 2.) < 1e-2, "Wrong least-squares calibrated value");
    QVERIFY2(model.getInputByName("a").isStochastic(), "The source model must not be modified");

    const PhysicalModel gaussianModel(gaussian.getCalibratedModel());
    QVERIFY2(gaussianModel.getInputByName("a").isStochastic(),
             "Gaussian calibrated input must remain stochastic");
  }


  void TestExportedBootstrapModel()
  {
    CalibrationAnalysis bootstrap("bootstrap", observations_);
    bootstrap.setMethodName("GaussianNonlinear");
    CovarianceMatrix errorCovariance(1);
    errorCovariance(0, 0) = 1e-4;
    bootstrap.setErrorCovariance(errorCovariance);
    bootstrap.setBootStrapSize(25);
    bootstrap.run();

    const CalibrationResult calibrationResult(bootstrap.getResult().getCalibrationResult());
    QVERIFY2(!calibrationResult.isParameterDistributionPosterior(),
             "The bootstrapped distribution of the parameter is not a posterior distribution");
    const Distribution mapDistribution(calibrationResult.getParameterPosterior());
    QVERIFY2(mapDistribution.getImplementation()->getClassName() != "Normal",
             "The distribution of the bootstrapped parameter must not be Gaussian");

    // the bootstrapped distribution cannot be used in a physical model: it is
    // replaced by the Gaussian distribution with the same mean and covariance
    const PhysicalModel calibratedModel(bootstrap.getCalibratedModel());
    const Input calibratedInput(calibratedModel.getInputByName("a"));
    QVERIFY2(calibratedInput.isStochastic(),
             "The calibrated input must remain stochastic when a Gaussian approximation is available");
    const Scalar mapValue = calibrationResult.getParameterMAP()[0];
    QVERIFY2(std::abs(calibratedInput.getValue() - mapValue) < 1e-10, "Wrong default value of the calibrated input");
    const Distribution inputDistribution(calibratedInput.getDistribution());
    QVERIFY2(inputDistribution.getImplementation()->getClassName() == "Normal",
             "The calibrated input must follow a Gaussian distribution");
    // it has the mean and the variance of the distribution of the resampled MAP
    QVERIFY2(std::abs(inputDistribution.getMean()[0] - mapDistribution.getMean()[0]) < 1e-10,
             "The Gaussian distribution must have the mean of the returned distribution");
    const Scalar expectedVariance = mapDistribution.getCovariance()(0, 0);
    const Scalar variance = inputDistribution.getCovariance()(0, 0);
    QVERIFY2(std::abs(variance - expectedVariance) < 1e-10 * expectedVariance,
             "The Gaussian distribution must have the variance of the returned distribution");
    QVERIFY2(model_.getInputByName("a").isStochastic(), "The source model must not be modified");
  }
};
}

QTEST_MAIN(PERSALYS::TestCalibratedModelExportWizard)
#include "t_CalibratedModelExportWizard_std.moc"