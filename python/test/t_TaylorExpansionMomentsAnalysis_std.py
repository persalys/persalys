#! /usr/bin/env python

import openturns as ot
import openturns.testing as ott
import persalys

ot.RandomGenerator.SetSeed(0)
myStudy = persalys.Study("myStudy")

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

# Taylor Expansion ##
analysis = persalys.TaylorExpansionMomentsAnalysis("aTaylor", model)
myStudy.add(analysis)

analysis.run()

result = analysis.getResult()
ott.assert_almost_equal(result.getMeanFirstOrder(), [8.84147], 1e-3)
ott.assert_almost_equal(result.getMeanSecondOrder(), [8.42074], 1e-3)
ott.assert_almost_equal(result.getStandardDeviation(), [8.01822], 1e-3)
ott.assert_almost_equal(result.getVariance(), [64.2919], 1e-2)
ott.assert_almost_equal(
    result.getImportanceFactors(), [0.00454064, 0.995459], 1e-3
)

# Taylor Expansion ##
# test with a deterministic variable
X2 = persalys.Input("X2", 10)
model.addInput(X2)
model.addOutput(persalys.Output("Y1"))
model.setFormula("Y1", "sin(X0) + 8*X1 + X2")

analysis2 = persalys.TaylorExpansionMomentsAnalysis("aTaylor2", model)
analysis2.setInterestVariables(["Y1"])
myStudy.add(analysis2)

analysis2.run()

result2 = analysis2.getResult()
ott.assert_almost_equal(result2.getMeanFirstOrder(), [18.8415], 1e-3)
ott.assert_almost_equal(result2.getMeanSecondOrder(), [18.4207], 1e-3)
ott.assert_almost_equal(result2.getStandardDeviation(), [8.01822], 1e-3)
ott.assert_almost_equal(result2.getVariance(), [64.2919], 1e-2)
ott.assert_almost_equal(
    result2.getImportanceFactors(), [0.00454064, 0.995459], 1e-3
)

# Taylor Expansion ##
# test definition gradient with PythonPhysicalModel
code = "from math import sin\n\ndef _exec(X0, X1):\n    Y0 = sin(X0) + 8*X1\n    fake_Y0 = X0\n    return Y0, fake_Y0\n"
model2 = persalys.PythonPhysicalModel("myPhysicalModel", [X0, X1], [Y0], code)
model2.setProcessNumber(1)
myStudy.add(model2)

# default finite difference steps
analysis3 = persalys.TaylorExpansionMomentsAnalysis("aTaylor3", model2)
analysis3.setInterestVariables(["Y0"])
myStudy.add(analysis3)

analysis3.run()

result3 = analysis3.getResult()
ott.assert_almost_equal(result3.getMeanFirstOrder(), [8.84147], 1e-3)
ott.assert_almost_equal(result3.getMeanSecondOrder(), [8.39738], 1e-3)
ott.assert_almost_equal(result3.getStandardDeviation(), [8.01822], 1e-3)
ott.assert_almost_equal(result3.getVariance(), [64.2919], 1e-2)
ott.assert_almost_equal(
    result3.getImportanceFactors(), [0.00454064, 0.995459], 1e-3
)

# greater finite difference steps
model2.setFiniteDifferenceStep("X0", 0.005)
model2.setFiniteDifferenceStep("X1", 0.005)

analysis4 = persalys.TaylorExpansionMomentsAnalysis("aTaylor4", model2)
analysis4.setInterestVariables(["Y0"])
myStudy.add(analysis4)

analysis4.run()

result4 = analysis4.getResult()
ott.assert_almost_equal(result4.getMeanFirstOrder(), [8.84147], 1e-3)
ott.assert_almost_equal(result4.getMeanSecondOrder(), [8.42074], 1e-3)
ott.assert_almost_equal(result4.getStandardDeviation(), [8.01808], 1e-3)
ott.assert_almost_equal(result4.getVariance(), [64.2897], 1e-2)
ott.assert_almost_equal(
    result4.getImportanceFactors(), [0.00450547, 0.995495], 1e-3
)

# script
script = myStudy.getPythonScript()
exec(script)
