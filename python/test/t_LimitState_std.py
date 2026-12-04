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
assert limitState.getType() == persalys.LimitState.Union
assert limitState.getOutputNames() == ["Y0"]
ott.assert_almost_equal(limitState.getThresholds(), [20.0])
assert limitState.getOperators()[0] == ot.Greater()
myStudy.add(limitState)

limitState.setThreshold(0, 10.0)
limitState.setOperator(0, ot.Less())
assert limitState.getOutputNames() == ["Y0"]
ott.assert_almost_equal(limitState.getThresholds(), [10.0])
assert limitState.getOperators()[0] == ot.Less()

# limit state ##
limitState2 = persalys.LimitState("aLimitState2", model)
assert limitState2.getOutputNames() == ["Y0"]
ott.assert_almost_equal(limitState2.getThresholds(), [0.0])
myStudy.add(limitState2)

limitState2.setThreshold(0, 15.0)
ott.assert_almost_equal(limitState2.getThresholds(), [15.0])
assert limitState2.getOutputNames() == ["Y0"]

model.addOutput(persalys.Output("Y1"))
model.setFormula("Y1", "1 + sin(X0) + 8*X1")
limitState2.setOutputName(0, "Y1")
assert limitState2.getOutputNames() == ["Y1"]
ott.assert_almost_equal(limitState2.getThresholds(), [15.0])

# script
script = myStudy.getPythonScript()
exec(script)
