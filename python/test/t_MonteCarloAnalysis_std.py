#! /usr/bin/env python

import openturns as ot
import openturns.testing as ott
import persalys

ot.RandomGenerator.SetSeed(0)
myStudy = persalys.Study("myStudy")

# Model
X0 = persalys.Input("X0", ot.Normal(1, 1))
X1 = persalys.Input("X1", ot.Normal(1, 1))
Y00 = persalys.Output("fake_Y0")
Y00.setIsSelected(False)
Y0 = persalys.Output("Y0")

formula_Y00 = "X0"
formula_Y0 = "sin(X0) + 8*X1"
model = persalys.SymbolicPhysicalModel(
    "aModelPhys", [X0, X1], [Y00, Y0], [formula_Y00, formula_Y0]
)
myStudy.add(model)

# Monte Carlo ##
analysis = persalys.MonteCarloAnalysis("myMonteCarlo", model)
analysis.setLevelConfidenceInterval(0.93)
analysis.setMaximumCalls(1000)
analysis.setMaximumCoefficientOfVariation(-1)
analysis.setMaximumElapsedTime(30)
analysis.setSeed(2)
myStudy.add(analysis)

analysis.run()

result = analysis.getResult()
ott.assert_almost_equal(result.getMean(), [[0.98447], [1.0134], [8.63826]], 1e-2)
ott.assert_almost_equal(
    result.getStandardDeviation(), [[0.965654], [1.00098], [8.02277]], 1e-2
)

# Monte Carlo ##
analysis2 = persalys.MonteCarloAnalysis("myMonteCarlo2", model)
analysis2.setIsConfidenceIntervalRequired(False)
analysis2.setMaximumCoefficientOfVariation(0.02)
analysis2.setMaximumElapsedTime(100000)
analysis2.setBlockSize(100)
analysis2.setSeed(0)
myStudy.add(analysis2)

analysis2.run()

result2 = analysis2.getResult()
ott.assert_almost_equal(result2.getMean(), [[0.996002], [0.978487], [8.32729]], 1e-2)
ott.assert_almost_equal(
    result2.getStandardDeviation(), [[1.01635], [0.983247], [7.90671]], 1e-2
)

# Monte Carlo ##
X2 = persalys.Input("X2", 2)
model.addInput(X2)
model.addOutput(persalys.Output("Y1"))
model.setFormula("Y1", "sin(X0) + 8*X1 + X2")

analysis3 = persalys.MonteCarloAnalysis("myMonteCarlo3", model)
analysis3.setMaximumCalls(1000)
analysis3.setInterestVariables(["Y1"])
analysis3.setSeed(0)
myStudy.add(analysis3)

analysis3.run()

result3 = analysis3.getResult()
ott.assert_almost_equal(result3.getMean(), [[0.973141], [1.00247], [10.5312]], 1e-2)
ott.assert_almost_equal(
    result3.getStandardDeviation(), [[0.985838], [1.00015], [8.01243]], 1e-2
)

# Monte Carlo - test max CI length stopping criterion ##

X2 = persalys.Input("X2", ot.Normal(0, 1))
Y2 = persalys.Output("Y2")
formula_Y2 = "X2*X2"

model2 = persalys.SymbolicPhysicalModel("aModelPhys2", [X2], [Y2], [formula_Y2])
myStudy.add(model2)

analysis4 = persalys.MonteCarloAnalysis("myMonteCarlo4", model2)
analysis4.setMaximumConfidenceIntervalLength(0.1)
analysis4.setInterestVariables(["Y2"])
analysis4.setSeed(0)
myStudy.add(analysis4)

analysis4.run()

result4 = analysis4.getResult()
ott.assert_almost_equal(result4.getMean(), [[0.00827925], [0.982052]], 1e-2)
ott.assert_almost_equal(result4.getStandardDeviation(), [[0.991116], [1.39491]], 1e-2)

# Monte Carlo - test allowFailedEvaluations ##

X3 = persalys.Input("X3", ot.Normal(1, 1))
Y3 = persalys.Output("Y3")

failCode = """def _exec(X3):
    if X3 < 0.5:
        raise ValueError('X3 is too small')
    Y3 = X3
    return Y3
"""
failModel = persalys.PythonPhysicalModel("failModel", [X3], [Y3], failCode)
failModel.setParallel(False)

# allowFailedEvaluations=False: analysis stops at first error
analysis5 = persalys.MonteCarloAnalysis("myMonteCarlo5", failModel)
analysis5.setMaximumCalls(1000)
analysis5.setMaximumCoefficientOfVariation(-1)
analysis5.setSeed(0)
analysis5.setAllowFailedEvaluations(False)

analysis5.run()

# only 1 failed point was recorded (stopped at first failure)
assert analysis5.getFailedInputSample().getSize() == 1
# less evaluations than requested
assert analysis5.getResult().getDesignOfExperiment().getSample().getSize() < 1000

# allowFailedEvaluations=True: analysis continues past errors
analysis6 = persalys.MonteCarloAnalysis("myMonteCarlo6", failModel)
analysis6.setMaximumCalls(1000)
analysis6.setMaximumCoefficientOfVariation(-1)
analysis6.setSeed(0)
analysis6.setAllowFailedEvaluations(True)

analysis6.run()

# multiple failed points recorded
assert analysis6.getFailedInputSample().getSize() > 1
# total evaluations = successful + failed = 1000
nSuccess = analysis6.getResult().getDesignOfExperiment().getSample().getSize()
nFailed = analysis6.getFailedInputSample().getSize()
assert nSuccess + nFailed == 1000

# script
script = myStudy.getPythonScript()
exec(script)
