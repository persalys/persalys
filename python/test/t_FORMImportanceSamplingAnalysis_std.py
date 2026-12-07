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

# IS ##
analysis = persalys.FORMImportanceSamplingAnalysis("myIS", limitState)
analysis.setMaximumCalls(1000)
analysis.setBlockSize(10)
analysis.setSeed(2)
myStudy.add(analysis)

analysis.run()

simResult = analysis.getResult().getSimulationResult()
ott.assert_almost_equal(simResult.getProbabilityEstimate(), 8.638291e-02, 1e-6)
assert simResult.getOuterSampling() == 20

# IS ##
analysis2 = persalys.FORMImportanceSamplingAnalysis("myIS2", limitState)
analysis2.setMaximumCoefficientOfVariation(0.02)
analysis2.setMaximumElapsedTime(100000)
analysis2.setBlockSize(100)
myStudy.add(analysis2)

analysis2.run()

simResult2 = analysis2.getResult().getSimulationResult()
ott.assert_almost_equal(simResult2.getProbabilityEstimate(), 7.237985e-02, 1e-6)
assert simResult2.getOuterSampling() == 50

# IS ##
X2 = persalys.Input("X2", 2)
model.addInput(X2)
model.setFormula("Y0", "sin(X0) + 8*X1 + X2")

analysis3 = persalys.FORMImportanceSamplingAnalysis("myIS3", limitState)
analysis3.setMaximumCalls(1000)
analysis3.setBlockSize(10)
analysis3.setMaximumCoefficientOfVariation(-1.0)
analysis3.setPhysicalStartingPoint([1.08161, 2.38966])
analysis3.setOptimizationAlgorithm(ot.AbdoRackwitz())
myStudy.add(analysis3)

analysis3.run()

result3 = analysis3.getResult()
simResult3 = result3.getSimulationResult()
ott.assert_almost_equal(simResult3.getProbabilityEstimate(), 1.124241e-01, 1e-6)
assert simResult3.getOuterSampling() == 100

# script
script = myStudy.getPythonScript()
exec(script)
