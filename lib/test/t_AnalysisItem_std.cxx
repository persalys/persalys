#include "persalys/AnalysisItem.hxx"
#include "persalys/PolynomialRegressionAnalysis.hxx"
#include "persalys/ProbabilisticDesignOfExperiment.hxx"
#include "persalys/Study.hxx"
#include "persalys/StudyTreeViewModel.hxx"
#include "persalys/SymbolicPhysicalModel.hxx"

#include <openturns/Normal.hxx>
#include <openturns/OTtypes.hxx>

#include <QtTest/QtTest>

using namespace OT;

namespace PERSALYS
{
class TestAnalysisItem : public QObject
{
  Q_OBJECT

private slots:
  void TestRepeatedMetaModelConversion()
  {
    // create a simple model whose metamodel is exact for a polynomial regression
    Input x1("x1", 0., Normal(0., 1.));
    Input x2("x2", 0., Normal(0., 1.));
    Output y("y");
    InputCollection inputs(2);
    inputs[0] = x1;
    inputs[1] = x2;
    OutputCollection outputs(1, y);

    SymbolicPhysicalModel model("model", inputs, outputs, Description(1, "x1 + 2 * x2"));

    Study study("study");
    study.add(model);

    ProbabilisticDesignOfExperiment doe("doe", model, 30);
    doe.run();
    const DesignOfExperiment dataModel = study.addDoEAsDataSet(doe);

    PolynomialRegressionAnalysis analysis("analysis", dataModel);
    analysis.setDegree(1);
    analysis.run();
    QVERIFY2(analysis.hasValidResult(), "The metamodel analysis must have a valid result");
    study.add(analysis);

    // the analysis result keeps its own metamodel
    const PhysicalModel resultMetaModel = analysis.getResult().getMetaModel();
    QCOMPARE(QString::fromUtf8(resultMetaModel.getName().c_str()), QString("analysis"));

    // build the study tree and retrieve the analysis item
    StudyTreeViewModel treeModel;
    treeModel.appendItem(study);
    const QModelIndexList indexes = treeModel.match(treeModel.index(0, 0),
                                                    Qt::DisplayRole,
                                                    "analysis",
                                                    1,
                                                    Qt::MatchRecursive);
    QCOMPARE(indexes.size(), 1);
    auto * analysisItem = dynamic_cast<AnalysisItem *>(treeModel.itemFromIndex(indexes[0]));
    QVERIFY2(analysisItem, "The analysis item must exist");

    QAction * convertAction = nullptr;
    for (QAction * action : analysisItem->getActions())
      if (action->text() == "Convert metamodel into physical model")
        convertAction = action;
    QVERIFY2(convertAction, "The metamodel conversion action must exist");
    QVERIFY2(convertAction->isEnabled(), "The metamodel conversion action must be enabled");

    QSignalSpy errorSpy(analysisItem, SIGNAL(showErrorMessageRequested(QString)));

    // convert twice: each conversion must add an independent physical model
    const UnsignedInteger initialModelCount = study.getPhysicalModels().getSize();
    convertAction->trigger();
    QCOMPARE(errorSpy.count(), 0);
    QCOMPARE(study.getPhysicalModels().getSize(), initialModelCount + 1);

    convertAction->trigger();
    QCOMPARE(errorSpy.count(), 0);
    QCOMPARE(study.getPhysicalModels().getSize(), initialModelCount + 2);

    // the conversion must not mutate the metamodel stored in the analysis result
    QCOMPARE(QString::fromUtf8(analysis.getResult().getMetaModel().getName().c_str()),
             QString("analysis"));
    QCOMPARE(QString::fromUtf8(resultMetaModel.getName().c_str()), QString("analysis"));

    const PhysicalModel firstMetaModel = study.getPhysicalModels()[initialModelCount];
    const PhysicalModel secondMetaModel = study.getPhysicalModels()[initialModelCount + 1];
    QVERIFY2(firstMetaModel.getImplementation().get() != secondMetaModel.getImplementation().get(),
             "Each conversion must add a distinct metamodel implementation");
    QVERIFY2(firstMetaModel.getName() != secondMetaModel.getName(),
             "The converted metamodels must have distinct names");
  }
};
}

QTEST_MAIN(PERSALYS::TestAnalysisItem)
#include "t_AnalysisItem_std.moc"
