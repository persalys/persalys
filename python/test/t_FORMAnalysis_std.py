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

# FORM ##
analysis = persalys.FORMAnalysis("myFORM", limitState)
myStudy.add(analysis)

analysis.run()

formResult = analysis.getResult().getFORMResult()
ott.assert_almost_equal(formResult.getStandardSpaceDesignPoint(), [0.0819089, 1.38964], 1e-4)
ott.assert_almost_equal(formResult.getPhysicalSpaceDesignPoint(), [1.08191, 2.38964], 1e-4)
ott.assert_almost_equal(analysis.getResult().getEventProbability(), 0.0819529, 1e-4)
ott.assert_almost_equal(analysis.getResult().getGeneralisedReliabilityIndex(), 1.39205, 1e-4)

# FORM ##
X2 = persalys.Input("X2", 2)
model.addInput(X2)
model.setFormula("Y0", "sin(X0) + 8*X1 + X2")

analysis2 = persalys.FORMAnalysis("myFORM2", limitState)
myStudy.add(analysis2)

analysis2.run()

result2 = analysis2.getResult().getFORMResult()
ott.assert_almost_equal(result2.getStandardSpaceDesignPoint(), [0.0687464, 1.14043], 1e-4)
ott.assert_almost_equal(result2.getPhysicalSpaceDesignPoint(), [1.06875, 2.14043], 1e-4)
ott.assert_almost_equal(analysis2.getResult().getEventProbability(), 0.126624, 1e-4)
ott.assert_almost_equal(analysis2.getResult().getGeneralisedReliabilityIndex(), 1.1425, 1e-4)

# FORM ##
analysis3 = persalys.FORMAnalysis("myFORM3", limitState)
analysis3.setPhysicalStartingPoint([1.08161, 2.38966])
analysis3.setOptimizationAlgorithm(ot.AbdoRackwitz())
myStudy.add(analysis3)

analysis3.run()

result3 = analysis3.getResult().getFORMResult()
ott.assert_almost_equal(result3.getStandardSpaceDesignPoint(), [0.0688187, 1.14042], 1e-4)
ott.assert_almost_equal(result3.getPhysicalSpaceDesignPoint(), [1.06882, 2.14042], 1e-4)
ott.assert_almost_equal(analysis3.getResult().getEventProbability(), 0.126624, 1e-4)
ott.assert_almost_equal(analysis3.getResult().getGeneralisedReliabilityIndex(), 1.1425, 1e-4)

# script
script = myStudy.getPythonScript()
exec(script)
