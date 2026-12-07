#! /usr/bin/env python

import openturns as ot
import openturns.testing as ott
import persalys

myStudy = persalys.Study("myStudy")

# Model
X0 = persalys.Input("X0", ot.Normal(1, 1))
X1 = persalys.Input("X1", ot.Normal(1, 1))
Y0 = persalys.Output("Y0")

model = persalys.SymbolicPhysicalModel("aModelPhys", [X0, X1], [Y0], ["sin(X0) + 8*X1"])
myStudy.add(model)

# limit state ##
limitState = persalys.LimitState("aLimitState", model, "Y0", ot.Greater(), 20.0)
myStudy.add(limitState)

# SORM ##
analysis = persalys.SORMAnalysis("mySORM", limitState)
myStudy.add(analysis)

analysis.run()

sormResult = analysis.getResult().getSORMResult()
ott.assert_almost_equal(sormResult.getEventProbabilityBreitung(), 0.0763276, 1e-4)
ott.assert_almost_equal(sormResult.getEventProbabilityHohenbichler(), 0.0747247, 1e-4)
ott.assert_almost_equal(sormResult.getEventProbabilityTvedt(), 0.0745014, 1e-4)
ott.assert_almost_equal(sormResult.getGeneralisedReliabilityIndexBreitung(), 1.43022, 1e-4)
ott.assert_almost_equal(sormResult.getGeneralisedReliabilityIndexHohenbichler(), 1.44148, 1e-4)
ott.assert_almost_equal(sormResult.getGeneralisedReliabilityIndexTvedt(), 1.44306, 1e-4)

# SORM ##
X2 = persalys.Input("X2", 2)
model.addInput(X2)
model.setFormula("Y0", "sin(X0) + 8*X1 + X2")

analysis2 = persalys.SORMAnalysis("mySORM2", limitState)
myStudy.add(analysis2)

analysis2.run()

result2 = analysis2.getResult().getSORMResult()
ott.assert_almost_equal(result2.getEventProbabilityBreitung(), 0.119408, 1e-4)
ott.assert_almost_equal(result2.getEventProbabilityHohenbichler(), 0.116627, 1e-4)
ott.assert_almost_equal(result2.getEventProbabilityTvedt(), 0.116275, 1e-4)
ott.assert_almost_equal(result2.getGeneralisedReliabilityIndexBreitung(), 1.17795, 1e-4)
ott.assert_almost_equal(result2.getGeneralisedReliabilityIndexHohenbichler(), 1.19202, 1e-4)
ott.assert_almost_equal(result2.getGeneralisedReliabilityIndexTvedt(), 1.19381, 1e-4)

# SORM ##
analysis3 = persalys.SORMAnalysis("mySORM3", limitState)
analysis3.setPhysicalStartingPoint([1.08161, 2.38966])
analysis3.setOptimizationAlgorithm(ot.AbdoRackwitz())
myStudy.add(analysis3)

analysis3.run()

result3 = analysis3.getResult().getSORMResult()
ott.assert_almost_equal(result3.getEventProbabilityBreitung(), 0.119408, 1e-4)
ott.assert_almost_equal(result3.getEventProbabilityHohenbichler(), 0.116627, 1e-4)
ott.assert_almost_equal(result3.getEventProbabilityTvedt(), 0.116275, 1e-4)
ott.assert_almost_equal(result3.getGeneralisedReliabilityIndexBreitung(), 1.17795, 1e-4)
ott.assert_almost_equal(result3.getGeneralisedReliabilityIndexHohenbichler(), 1.19202, 1e-4)
ott.assert_almost_equal(result3.getGeneralisedReliabilityIndexTvedt(), 1.19382, 1e-4)

# script
script = myStudy.getPythonScript()
exec(script)
