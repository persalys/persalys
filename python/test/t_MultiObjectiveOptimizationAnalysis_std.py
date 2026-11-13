#! /usr/bin/env python

import openturns as ot
import openturns.testing as ott
import persalys
import math

# from openturns.viewer import View

myStudy = persalys.Study("myStudy")

# Model
X0 = persalys.Input("X0", 0)
X2 = persalys.Input("X2", 0)
X1 = persalys.Input("X1", 0)

Y0 = persalys.Output("Y0")
Y2 = persalys.Output("Y2")
Y1 = persalys.Output("Y1")

bounds = ot.Interval([0.0, 0.0, 0.0], [5.0, 0.0, 5.0])
model = persalys.SymbolicPhysicalModel(
    "aModelPhys",
    [X0, X2, X1],
    [Y0, Y2, Y1],
    ["X0", "X1", "var g := 1.0 + 9.0 * (X0 + X1); g * (1.0 - sqrt(X0 / g))"],
)
myStudy.add(model)

# Optim #
ngen = 10
analysis = persalys.MultiObjectiveOptimizationAnalysis("optim", model, "nsga2")
analysis.setInterestVariables(["Y0", "Y1"])
analysis.addConstraint("Y0<3.")
analysis.setVariableInputs(["X0", "X1"])
analysis.setBounds(bounds)
analysis.setPopulationSize(50)
analysis.setGenerationNumber(ngen)
types = [
    ot.OptimizationProblemImplementation.CONTINUOUS,
    ot.OptimizationProblemImplementation.CONTINUOUS,
    ot.OptimizationProblemImplementation.INTEGER,
]
analysis.setVariablesType(types)
myStudy.add(analysis)
analysis.run()
print("analysis=", analysis)
results = analysis.getResult()

# the fronts partition the final population
fronts = results.getFronts()
assert fronts.getSize() >= 1, fronts.getSize()
finalPop = results.getFinalPop()
assert finalPop.getSize() > 0
assert finalPop.getSize() == sum(fronts[i].getSize() for i in range(fronts.getSize()))
assert all(fronts[i].getSize() > 0 for i in range(fronts.getSize()))

# the front indices in the final population match the fronts
description = list(finalPop.getDescription())
frontIndex = description.index("_front_index_")
assert sorted(set(int(finalPop[i][frontIndex]) for i in range(finalPop.getSize()))) == list(range(fronts.getSize()))

# the reported outputs match the model formulas
iX0, iX1 = description.index("X0"), description.index("X1")
iY0, iY2, iY1 = description.index("Y0"), description.index("Y2"), description.index("Y1")
for i in range(finalPop.getSize()):
    x0, x1 = finalPop[i][iX0], finalPop[i][iX1]
    g = 1.0 + 9.0 * (x0 + x1)
    ott.assert_almost_equal(finalPop[i][iY0], x0)
    ott.assert_almost_equal(finalPop[i][iY2], x1)
    ott.assert_almost_equal(finalPop[i][iY1], g * (1.0 - math.sqrt(x0 / g)))

# the optimizer converged towards small objectives
allY0 = [finalPop[i][iY0] for i in range(finalPop.getSize())]
allY1 = [finalPop[i][iY1] for i in range(finalPop.getSize())]
assert min(allY0) < 0.1, min(allY0)
assert min(allY1) < 1.5, min(allY1)

print("results=\n", results)
print("final population=\n", results.getFinalPop())

# script
script = myStudy.getPythonScript()
print(script)
exec(script)
