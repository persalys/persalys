#!/usr/bin/env python

import openturns as ot
import openturns.testing as ott
import persalys

ot.RandomGenerator.SetSeed(0)
ot.ResourceMap.SetAsUnsignedInteger("PythonPhysicalModel-DefaultProcessNumber", 1)

myStudy = persalys.Study("myStudy")

# Model
dist_R = ot.LogNormalMuSigma(300.0, 30.0).getDistribution()
dist_F = ot.Normal(75000.0, 5000.0)

R = persalys.Input("R", 300.0, dist_R, "Yield stress (Pa)")
F = persalys.Input("F", 75000.0, dist_F, "Traction force (N)")
G = persalys.Output("G", "Stress difference (Pa)")

code = "from math import pi\n\ndef _exec(R, F):\n    G = R-F/(pi*100.0)\n    return G\n"
model = persalys.PythonPhysicalModel("myPhysicalModel", [R, F], [G], code)
model.setProcessNumber(1)
myStudy.add(model)

f = model.getFunction()
ott.assert_almost_equal(f([300.0, 75000.0]), [61.2676])

# Design of Experiment - Parametric analysis ##
bounds = persalys.GridDesignOfExperiment.GetDefaultBounds(model)
values = [[bounds.getLowerBound()[i], bounds.getUpperBound()[i]] for i in range(2)]
aDesign = persalys.GridDesignOfExperiment("design", model, values)
myStudy.add(aDesign)
aDesign.run()
ott.assert_almost_equal(aDesign.getResult().getDesignOfExperiment().getSample().getSize(), 4)

# Taylor Expansion ##
taylorExpansionsMoments = persalys.TaylorExpansionMomentsAnalysis(
    "myTaylorExpansionMoments", model
)
myStudy.add(taylorExpansionsMoments)
taylorExpansionsMoments.run()
taylorExpansionsMomentsResult = taylorExpansionsMoments.getResult()
ott.assert_almost_equal(taylorExpansionsMomentsResult.getMeanFirstOrder(), [61.2676])
ott.assert_almost_equal(taylorExpansionsMomentsResult.getVariance(), [1153.32], 1e-2, 1e-2)
ott.assert_almost_equal(
    taylorExpansionsMomentsResult.getImportanceFactors(), [0.780356, 0.219644], 1e-2, 1e-2
)

# Monte Carlo ##
montecarlo = persalys.MonteCarloAnalysis("myMonteCarlo", model)
montecarlo.setMaximumCalls(1000)
montecarlo.setSeed(0)
myStudy.add(montecarlo)
montecarlo.run()
montecarloResult = montecarlo.getResult()
ott.assert_almost_equal(montecarloResult.getMean()[2], [60.3845], 1e-2, 1e-2)

meanCI = montecarloResult.getMeanConfidenceInterval()
assert meanCI.getDimension() == 3, "wrong CI dimension"

# Sobol ##
sobol = persalys.SobolAnalysis("mySobol", model)
sobol.setMaximumConfidenceIntervalLength(-1)
sobol.setMaximumCalls(1000)
sobol.setReplicationSize(250)
sobol.setSeed(0)
myStudy.add(sobol)
sobol.run()
sobolResult = sobol.getResult()
ott.assert_almost_equal(sobolResult.getFirstOrderIndices(), [[0.757474, 0.170689]], 1e-2, 1e-2)
ott.assert_almost_equal(sobolResult.getTotalIndices(), [[0.792475, 0.221892]], 1e-2, 1e-2)

# SRC ##
src = persalys.SRCAnalysis("mySRC", model, 1000)
src.setSeed(0)
myStudy.add(src)
src.run()
srcResult = src.getResult()
ott.assert_almost_equal(srcResult.getIndices(), [[0.764556, 0.226183]], 1e-2, 1e-2)
ott.assert_almost_equal(srcResult.getR2(), [0.990739], 1e-2, 1e-2)

# script
script = myStudy.getPythonScript()
exec(script)
