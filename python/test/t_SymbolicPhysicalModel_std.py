#! /usr/bin/env python

import openturns as ot
import openturns.testing as ott
import persalys

myStudy = persalys.Study("myStudy")

# Model
X0 = persalys.Input("X0", 1, ot.Normal(), "aDescription")
X1 = persalys.Input("X1", 2)
Y0 = persalys.Output("Y0", "output_1")
inputs = [X0, X1]
outputs = [Y0]
formulas = ["sin(X0)+8*X1"]
model = persalys.SymbolicPhysicalModel("aModelPhys", inputs, outputs, formulas)
myStudy.add(model)
assert model.getInputNames() == ["X0", "X1"]
assert model.getOutputNames() == ["Y0"]
assert model.getFormulas() == ["sin(X0)+8*X1"]
assert model.getFormula("Y0") == "sin(X0)+8*X1"
assert model.getStochasticInputNames() == ["X0"]
ott.assert_almost_equal(model.getDistribution().getMean(), [0.0])
assert model.getCopula().getDimension() == 1
assert model.getOutputByName("Y0").getDescription() == "output_1"
assert model.getInputByName("X0").getDescription() == "aDescription"
assert model.getInputNames() == ["X0", "X1"]
assert model.getOutputNames() == ["Y0"]
assert model.hasOutputNamed("Y0")
assert model.hasInputNamed("X0")
ott.assert_almost_equal(model.getFunction()([1.0, 2.0]), [16.84147098480789])

# set attributs values
# in
model.setInputs(inputs)
model.setOutputs(outputs)
model.setDistribution("X1", ot.LogNormal())
model.setFiniteDifferenceStep("X1", 1e-5)
R = ot.CorrelationMatrix(2)
R[0, 1] = 0.25
model.addCopula(["X0", "X1"], ot.NormalCopula(R))
ott.assert_almost_equal(model.getInputByName("X1").getFiniteDifferenceStep(), 1e-05)
assert model.getStochasticInputNames() == ["X0", "X1"]
assert model.getDistribution().getDimension() == 2
assert model.getCopula().getDimension() == 2
# out
model.setFormulas(["sin(X0)+8*X1+0.5"])
assert model.getFormulas() == ["sin(X0)+8*X1+0.5"]
ott.assert_almost_equal(model.getFunction()([1.0, 2.0]), [17.34147098480789])

# add variables
# in
X2 = persalys.Input("X2", 10)
model.addInput(X2)
model.setInputName("X2", "X_2")
assert model.getInputNames() == ["X0", "X1", "X_2"]
assert model.getCopula().getDimension() == 2
X3 = persalys.Input("X3", 10, "aDescription")
model.addInput(X3)
X4 = persalys.Input("X4", ot.Normal())
model.addInput(X4)
X5 = persalys.Input("X5", ot.Normal(), "aDescription")
model.addInput(X5)
assert model.getStochasticInputNames() == ["X0", "X1", "X4", "X5"]
assert model.getDistribution().getDimension() == 4
assert model.getCopula().getDimension() == 4
# out
model.addOutput(persalys.Output("Y1"))
model.setFormula("Y1", "sin(X0)+8*X1+X2")
model.setOutputName("Y1", "Y_1")
model.selectOutput("Y_1", False)
assert model.getFormula("Y_1") == "sin(X0)+8*X1+X2"
assert model.getOutputNames() == ["Y0", "Y_1"]
assert model.getSelectedOutputsNames() == ["Y0"]

# remove variables
model.removeInput("X_2")
model.removeInput("X3")
model.removeOutput("Y_1")
assert model.getInputNames() == ["X0", "X1", "X4", "X5"]
assert model.getOutputNames() == ["Y0"]

# script
script = model.getPythonScript()
exec(script)
