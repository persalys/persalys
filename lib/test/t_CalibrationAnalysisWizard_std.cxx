#include "persalys/CalibrationAnalysisWizard.hxx"
#include "persalys/SymbolicPhysicalModel.hxx"
#include "persalys/Observations.hxx"
#include "persalys/CheckableHeaderView.hxx"
#include "persalys/QtTools.hxx"

#include <openturns/OTtypes.hxx>
#include <openturns/Normal.hxx>
#include <openturns/Interval.hxx>
#include <openturns/LogNormalMuSigma.hxx>
#include <openturns/Uniform.hxx>
#include <openturns/ParametricFunction.hxx>
#include <openturns/NormalCopula.hxx>
#include <openturns/JointDistribution.hxx>

#include <QtTest/QtTest>

using namespace OT;

namespace PERSALYS
{
class TestCalibrationAnalysisWizard : public QObject
{
  Q_OBJECT

public:
  TestCalibrationAnalysisWizard()
  {
    // create the model
    Input R("R", 750e6, LogNormalMuSigma(750e6, 11e6).getDistribution(), "Parameter R");
    Input C("C", 2750e6, Normal(2750e6, 250e6), "Parameter C");
    Input gamma("gam", 10., Normal(10, 2), "Parameter gamma");
    Input eps("epsilon", 0., Uniform(0, 0.07), "Strain");

    Output sigma("sigma", "stress (Pa)");
    Output sigma2("sigma2", "stress (Pa)");

    InputCollection inputCollection(4);
    inputCollection[0] = R;
    inputCollection[1] = C;
    inputCollection[2] = gamma;
    inputCollection[3] = eps;
    OutputCollection outputCollection(2);
    outputCollection[0] = sigma;
    outputCollection[1] = sigma2;

    Description formula(2, "R + C * (1 - exp(-gam * epsilon))");
    SymbolicPhysicalModel model("modelChaboche", inputCollection, outputCollection, formula);

    // create the observations
    const int sampleSize = 100;
    Sample strainSample(eps.getDistribution().getSample(sampleSize));
    strainSample.setDescription(Description(1, "epsilon"));
    Indices ind(3);
    ind.fill();
    Point values(3);
    values[0] = 750e6;
    values[1] = 2750e6;
    values[2] = 10.;
    Function f(model.getFunction("sigma"));
    Sample outputStress(ParametricFunction(f, ind, values)(strainSample));
    int stressObservationNoiseSigma = 40.e6; // (Pa)
    Normal noiseSigma(0., stressObservationNoiseSigma);
    Sample sampleNoise(noiseSigma.getSample(sampleSize));
    Sample sigmaSample(outputStress + sampleNoise);

    observations = Observations("observations", model);
    observations.setInputSample(strainSample);
    observations.setOutputSample(sigmaSample);
  }

private:
  Observations observations;

private slots:
  void TestWizardInitialization()
  {
    // create the analysis
    CalibrationAnalysis analysis("analysis", observations);
    analysis.setMethodName("GaussianNonlinear");
    Description calibratedIn(2);
    calibratedIn[0] = "R";
    calibratedIn[1] = "C";
    JointDistribution::DistributionCollection coll(2, Normal(5., 0.2));
    CorrelationMatrix R(2);
    R(0, 0) = 0.2;
    analysis.setCalibratedInputs(calibratedIn, JointDistribution(coll, NormalCopula(R)), Description(1, "gam"), Point(1, 7.5));
    analysis.setConfidenceIntervalLength(0.99);
    analysis.setBootStrapSize(50);
    CorrelationMatrix R2(1);
    R2(0, 0) = 0.2;
    analysis.setErrorCovariance(R2);
    Interval bounds(Point(2, 0.), Point(2, 10.));
    analysis.setBounds(bounds);
    OptimizationAlgorithm optimAlgo(OptimizationAlgorithm::GetByName("CMinpack"));
    optimAlgo.setMaximumCallsNumber(75);
    optimAlgo.setMaximumAbsoluteError(1e-4);
    analysis.setOptimizationAlgorithm(optimAlgo);

    // create the wizard
    CalibrationAnalysisWizard wizard(analysis);
    wizard.show();

    // checks
    QVERIFY2(wizard.getAnalysis().getParameters() == analysis.getParameters(), "The two CalibrationAnalysis must be equal");
    QVERIFY2(wizard.boundsPage_->getBounds().getLowerBound() == bounds.getLowerBound(), "Wrong bounds");
    QVERIFY2(wizard.algoPage_->getSolverName() == "CMinpack", "Wrong solver");
  }


  void TestMethodModification()
  {
    // create the analysis
    CalibrationAnalysis analysis("analysis", observations);

    // create the wizard
    CalibrationAnalysisWizard wizard(analysis);
    wizard.show();

    // checks

    // - first page
    const QButtonGroup * buttonGroup = wizard.introPage_->findChild<QButtonGroup*>();
    QVERIFY2(buttonGroup->checkedId() == CalibrationIntroPage::LinearLeastSquares, "Checked button must be LinearLeastSquares");
    bool analysisEquality = wizard.getAnalysis().getParameters() == analysis.getParameters();
    QVERIFY2(analysisEquality, "The two CalibrationAnalysis must be equal");

    wizard.next();
    // - next page
    QVERIFY2(wizard.currentId() == 1, "Current page ID must be 1");
    QVERIFY2(wizard.nextId() == CalibrationAnalysisWizard::Page_Bounds, "Next page ID must be Page_Bounds");

    buttonGroup->button(CalibrationIntroPage::NonlinearLeastSquares)->click();
    QVERIFY2(wizard.nextId() == CalibrationAnalysisWizard::Page_Bounds, "Next page ID must be Page_Bounds");
    analysis.setMethodName("LeastSquaresNonlinear");
    QVERIFY2(wizard.getAnalysis().getParameters() == analysis.getParameters(), "The two CalibrationAnalysis must be equal");

    buttonGroup->button(CalibrationIntroPage::LinearGaussian)->click();
    QVERIFY2(wizard.nextId() == CalibrationAnalysisWizard::Page_PriorDist, "Next page ID must be Page_PriorDist");
    analysis.setMethodName("GaussianLinear");
    QVERIFY2(wizard.getAnalysis().getParameters() == analysis.getParameters(), "The two CalibrationAnalysis must be equal");

    buttonGroup->button(CalibrationIntroPage::NonlinearGaussian)->click();
    QVERIFY2(wizard.nextId() == CalibrationAnalysisWizard::Page_PriorDist, "Next page ID must be Page_PriorDist");
    analysis.setMethodName("GaussianNonlinear");
    QVERIFY2(wizard.getAnalysis().getParameters() == analysis.getParameters(), "The two CalibrationAnalysis must be equal");
  }


  void TestNonLinearPages()
  {
    // create the analysis
    CalibrationAnalysis analysis("analysis", observations);
    analysis.setMethodName("LeastSquaresNonlinear");

    // create the wizard
    CalibrationAnalysisWizard wizard(analysis);
    wizard.show();

    // checks : Intro -> RefPoint -> Bounds -> Algo -> Param
    wizard.next();
    QVERIFY2(wizard.currentId() == CalibrationAnalysisWizard::Page_RefPoint, "Current page ID must be Page_RefPoint");
    QVERIFY2(wizard.nextId() == CalibrationAnalysisWizard::Page_Bounds, "Next page ID must be Page_Bounds");
    wizard.next();
    QVERIFY2(wizard.currentId() == CalibrationAnalysisWizard::Page_Bounds, "Current page ID must be Page_Bounds");
    QVERIFY2(wizard.nextId() == CalibrationAnalysisWizard::Page_Algo, "Next page ID must be Page_Algo");

    // set finite bounds on the first calibrated input
    CalibrationBoundsTableModel * boundsModel = wizard.boundsPage_->tableModel_;
    const int nbCalibrated = boundsModel->rowCount();
    QVERIFY2(nbCalibrated > 0, "At least an input must be calibrated");
    const double startingPoint = boundsModel->data(boundsModel->index(0, 1), Qt::EditRole).toDouble();
    boundsModel->setData(boundsModel->index(0, 2), Qt::Checked, Qt::CheckStateRole);
    boundsModel->setData(boundsModel->index(0, 2), startingPoint - 1., Qt::EditRole);
    boundsModel->setData(boundsModel->index(0, 3), Qt::Checked, Qt::CheckStateRole);
    boundsModel->setData(boundsModel->index(0, 3), startingPoint + 1., Qt::EditRole);
    const Interval bounds(wizard.boundsPage_->getBounds());
    QVERIFY2(bounds.getDimension() == (UnsignedInteger)nbCalibrated, "Wrong bounds dimension");
    QVERIFY2((bool)bounds.getFiniteLowerBound()[0] && (bool)bounds.getFiniteUpperBound()[0], "Bounds must be finite");

    wizard.next();
    QVERIFY2(wizard.currentId() == CalibrationAnalysisWizard::Page_Algo, "Current page ID must be Page_Algo");
    QVERIFY2(wizard.nextId() == CalibrationAnalysisWizard::Page_Param, "Next page ID must be Page_Param");
    // the algorithm list depends on the bounds
    const Description solversWithoutBounds(CalibrationAnalysis::GetSolverNames(Interval(), nbCalibrated));
    const Description solversWithBounds(CalibrationAnalysis::GetSolverNames(bounds, nbCalibrated));
    const String selectedSolver(wizard.algoPage_->getSolverName());
    QVERIFY2(selectedSolver != "", "A solver must be selected");
    QVERIFY2(solversWithoutBounds.getSize() > 0, "Compatible solvers must be found without bounds");
    QVERIFY2(solversWithBounds.getSize() > 0, "Compatible solvers must be found with bounds");
    QVERIFY2(solversWithBounds.contains(selectedSolver), "Selected solver must be compatible with bounds");
    const String selectedClass(OptimizationAlgorithm::GetByName(selectedSolver).getImplementation()->getClassName());
    QVERIFY2(selectedClass == "CMinpack" || selectedClass == "Ceres", "Only least-squares solvers must be offered");

    wizard.next();
    QVERIFY2(wizard.currentId() == CalibrationAnalysisWizard::Page_Param, "Current page ID must be Page_Param");

    // the round-tripped analysis must carry the bounds and the selected solver
    const Analysis resultedStdAnalysis(wizard.getAnalysis());
    const CalibrationAnalysis * resultedAnalysis = dynamic_cast<const CalibrationAnalysis*>(resultedStdAnalysis.getImplementation().get());
    QVERIFY2(resultedAnalysis, "Wrong analysis type");
    QVERIFY2(resultedAnalysis->getBounds().getDimension() == (UnsignedInteger)nbCalibrated, "Wrong bounds dimension");
    const String resultedClass(resultedAnalysis->getOptimizationAlgorithm().getImplementation()->getClassName());
    const String expectedClass(OptimizationAlgorithm::GetByName(selectedSolver).getImplementation()->getClassName());
    QVERIFY2(resultedClass == expectedClass, "Wrong solver");
  }


  void TestObservationsModification()
  {
    Study aStudy;
    PhysicalModel aModel(observations.getPhysicalModel());
    aStudy.add(aModel);

    Sample outS(Normal(0, 0.1).getSample(10));
    outS.setDescription(Description(1, "sigma"));

    // - observations1
    Sample inS1(Normal(0, 0.1).getSample(10));
    inS1.setDescription(Description(1, "epsilon"));
    Observations obs1("obs1", aModel);
    obs1.setInputSample(inS1);
    obs1.setOutputSample(outS);
    DesignOfExperiment observations1(obs1);
    aStudy.add(observations1);

    QString text1(tr("Observed variables") + " : " );
    text1 += observations1.getSample().getDescription().__str__().c_str();
    text1 += "\n" + tr("Number of observations") + " : " + QString::number(observations1.getSample().getSize());

    // - observations2
    Sample outS2(outS);
    outS2.setDescription(Description(1, "sigma2"));
    Sample inS2(Normal(0, 0.1).getSample(10));
    inS2.setDescription(Description(1, "R"));
    Observations obs2("obs2", aModel);
    obs2.setInputSample(inS2);
    obs2.setOutputSample(outS2);
    DesignOfExperiment observations2(obs2);
    aStudy.add(observations2);

    QString text2(tr("Observed variables") + " : " );
    text2 += observations2.getSample().getDescription().__str__().c_str();
    text2 += "\n" + tr("Number of observations") + " : " + QString::number(observations2.getSample().getSize());

    // create an analysis
    CalibrationAnalysis analysis("analysis", observations1);
    aStudy.add(analysis);

    // create the wizard
    CalibrationAnalysisWizard wizard(analysis, true);
    wizard.show();

    // checks
    QComboBox * comboBox = wizard.introPage_->findChild<QComboBox*>();
    const QLabel * label = wizard.introPage_->findChild<QLabel*>();
    QVERIFY2(comboBox->count() == 2, "The combobox must have two items");
    QVERIFY2(label->text() == text1, "Wrong observations label");
    QVERIFY2(wizard.introPage_->getObservations().getName() == "obs1", "The observations must be named : obs1");
    QVERIFY2(wizard.obsErrorDistPage_->getDistribution().getDescription()[0] == "sigma", "The observed output must be named : sigma");
    QVERIFY2(QtOT::DescriptionToStringList(wizard.priorDistPage_->getDistribution().getDescription()).join(",").toStdString() == "R,C,gam", "wrong calibrated input names");

    comboBox->setCurrentIndex(1);
    QVERIFY2(label->text() == text2, "Wrong observations label");
    QVERIFY2(wizard.introPage_->getObservations().getName() == "obs2", "The observations must be named : obs2");
    QVERIFY2(wizard.obsErrorDistPage_->getDistribution().getDescription()[0] == "sigma2", "The observed output must be named : sigma2");
    QVERIFY2(QtOT::DescriptionToStringList(wizard.priorDistPage_->getDistribution().getDescription()).join(",").toStdString() == "C,gam,epsilon", "wrong calibrated input names");

    QVERIFY2(wizard.nextId() == 1, "Next page ID must be 1");
  }


  void TestTableModification()
  {
    // create the analysis
    CalibrationAnalysis analysis("analysis", observations);

    // create the wizard
    CalibrationAnalysisWizard wizard(analysis);
    wizard.show();

    CheckableHeaderView * headerView = dynamic_cast<CheckableHeaderView*>(wizard.refPointPage_->tableView_->horizontalHeader());

    // checks
    wizard.next();

    QVERIFY2(wizard.validateCurrentPage(), "Page must be valid");
    QVERIFY2(wizard.refPointPage_->errorMessageWidget_->toPlainText().isEmpty(), "Label must be empty");

    QTest::mousePress(headerView->viewport(), Qt::LeftButton, Qt::NoModifier, headerView->viewport()->rect().bottomLeft() + QPoint(5, 2));
    QVERIFY2(!wizard.validateCurrentPage(), "Page must be not valid");
    QVERIFY2(!wizard.refPointPage_->errorMessageWidget_->toPlainText().isEmpty(), "Label must be not empty");
    QVERIFY2(QtOT::DescriptionToStringList(wizard.refPointPage_->getFixedValues().getDescription()).join(",").toStdString() == "R,C,gam", "wrong fixed input names");
    QVERIFY2(wizard.priorDistPage_->getDistribution() == Distribution(), "wrong calibrated input number");

    QAbstractItemModel * model = wizard.refPointPage_->tableView_->model();
    model->setData(model->index(0, 0), Qt::Checked, Qt::CheckStateRole);
    QVERIFY2(headerView->isChecked() == false, "Header must be not checked");
    QVERIFY2(QtOT::DescriptionToStringList(wizard.refPointPage_->getFixedValues().getDescription()).join(",").toStdString() == "C,gam", "wrong fixed input names");
    QVERIFY2(wizard.priorDistPage_->getDistribution().getDescription() == Description(1, "R"), "wrong calibrated input names");

    QTest::mousePress(headerView->viewport(), Qt::LeftButton, Qt::NoModifier, headerView->viewport()->rect().bottomLeft() + QPoint(5, 2));
    bool analysisEquality = wizard.getAnalysis().getParameters() == analysis.getParameters();
    QVERIFY2(analysisEquality, "The two CalibrationAnalysis must be equal");
  }
};
}

QTEST_MAIN(PERSALYS::TestCalibrationAnalysisWizard)
#include "t_CalibrationAnalysisWizard_std.moc"
