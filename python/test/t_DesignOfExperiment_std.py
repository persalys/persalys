#! /usr/bin/env python

import openturns as ot
import openturns.testing as ott
import persalys
import os

ot.RandomGenerator.SetSeed(0)
anOTStudy = persalys.Study("anOTStudy")

# Model
X0 = persalys.Input("X0", 1, ot.Normal())
X1 = persalys.Input("X1", 2, ot.Normal())
Y0 = persalys.Output("Y0")

model = persalys.SymbolicPhysicalModel("aModelPhys", [X0, X1], [Y0], ["sin(X0)+8*X1"])
anOTStudy.add(model)

# Design of Experiment ##
aDesign = persalys.GridDesignOfExperiment("aDesign_1", model, [[0.9, 1.1], [1.8, 2.2]])
anOTStudy.add(aDesign)

aDesign.run()
ott.assert_almost_equal(
    aDesign.getResult().getDesignOfExperiment().getOutputSample(),
    [[15.1833], [18.3833], [15.2912], [18.4912]],
    1e-3,
)

# Design of Experiment ##
filename = "normal.csv"
ot.Normal(3).getSample(10).exportToCSVFile(filename)
aDesign2 = persalys.ImportedDesignOfExperiment("aDesign_2", model, filename, [0, 2], [], persalys.DataModel.MC)
anOTStudy.add(aDesign2)

aDesign2.run()
ott.assert_almost_equal(
    aDesign2.getResult().getDesignOfExperiment().getOutputSample(),
    [
        [-2.93473],
        [3.73435],
        [6.13775],
        [2.80071],
        [-11.2465],
        [-1.20628],
        [2.05204],
        [-6.42253],
        [3.26745],
        [-5.27323],
    ],
    1e-3,
)

# Monte Carlo design: the mean confidence interval must be computed
meanCI = aDesign2.getResult().getMeanConfidenceInterval()
finiteBounds = meanCI.getFiniteLowerBound()
assert len(finiteBounds) > 0, "MC design of experiments must provide a mean confidence interval"
assert all(finiteBounds), "all the mean confidence interval bounds of a MC design of experiments must be finite"
assert aDesign2.getResult().getDesignOfExperiment().getType() == persalys.DataModel.MC

# Design of Experiment - imported - already evaluated##
aDesign2_1 = persalys.ImportedDesignOfExperiment(
    "aDesign_2_1", model, filename, [0, 2], [1], persalys.DataModel.MC
)
anOTStudy.add(aDesign2_1)

# Considered already evaluated, do not run it
# aDesign2_1.run()
ott.assert_almost_equal(
    aDesign2_1.getResult().getDesignOfExperiment().getOutputSample(),
    [
        [-1.26617],
        [-2.18139],
        [1.43725],
        [-0.470526],
        [-1.28289],
        [0.995793],
        [0.44549],
        [-1.03808],
        [-0.125498],
        [0.0702074],
    ],
    1e-3,
)

# Design of Experiment ##
aDesign3 = persalys.ProbabilisticDesignOfExperiment(
    "aDesign_3", model, 10, "QUASI_MONTE_CARLO"
)
anOTStudy.add(aDesign3)

aDesign3.run()
ott.assert_almost_equal(
    aDesign3.getResult().getDesignOfExperiment().getOutputSample(),
    [
        [0],
        [-4.77142],
        [4.77142],
        [-2.86239],
        [10.1157],
        [-8.88952],
        [1.63621],
        [-4.68548],
        [7.56672],
        [-11.2736],
    ],
    1e-3,
)

# Design of Experiment ##
aDesign4 = persalys.FixedDesignOfExperiment("aDesign_4", model)
inputSample = ot.LHSExperiment(model.getDistribution(), 10).generate()
# inputSample.stack(ot.Sample(10, [0.5, 1.3]))
aDesign4.setOriginalInputSample(inputSample, persalys.DataModel.RLHS)
anOTStudy.add(aDesign4)

aDesign4.run()

ott.assert_almost_equal(
    aDesign4.getResult().getDesignOfExperiment().getOutputSample(),
    [
        [3.72534],
        [-1.06474],
        [7.66635],
        [2.30271],
        [-5.13293],
        [-14.7875],
        [-2.70615],
        [5.56753],
        [14.1784],
        [-7.54187],
    ],
    1e-3,
)

# Non Monte Carlo design: no mean confidence interval must be computed
meanCI = aDesign4.getResult().getMeanConfidenceInterval()
assert not any(meanCI.getFiniteLowerBound()), "a non MC design of experiments must not provide a mean confidence interval"

# 3D Model to test Space filling algos
X0 = persalys.Input("X0", 1, ot.Normal())
X1 = persalys.Input("X1", 2, ot.Normal())
X2 = persalys.Input("X2", 3, ot.Normal())
Y0 = persalys.Output("Y0")

model = persalys.SymbolicPhysicalModel(
    "aModelPhys", [X0, X1, X2], [Y0], ["sin(X0)+8*X1*X2"]
)
anOTStudy2 = persalys.Study("anOTStudy2")
anOTStudy2.add(model)

# Design of Experiment SALHS-PhiP#
aDesign5 = persalys.ProbabilisticDesignOfExperiment(
    "aDesign_5", model, 10, "SALHS", "PhiP"
)
anOTStudy2.add(aDesign5)

aDesign5.run()
ott.assert_almost_equal(
    aDesign5.getResult().getDesignOfExperiment().getOutputSample(),
    [
        [-1.46262],
        [-4.13728],
        [0.470196],
        [-7.44676],
        [9.94891],
        [0.487362],
        [-0.81332],
        [-1.40083],
        [7.6165],
        [-4.50556],
    ],
    1e-3,
)

# Design of Experiment SALHS-minDist#
aDesign6 = persalys.ProbabilisticDesignOfExperiment(
    "aDesign_6", model, 10, "SALHS", "minDist"
)
aDesign6.run()

ott.assert_almost_equal(
    aDesign6.getResult().getDesignOfExperiment().getOutputSample(),
    [
        [-0.173083],
        [-3.33481],
        [1.16288],
        [-2.67599],
        [7.9576],
        [8.19727],
        [4.53184],
        [-1.96082],
        [-11.6724],
        [-0.4845],
    ],
    1e-3,
)

# Design of Experiment SALHS-C2#
aDesign7 = persalys.ProbabilisticDesignOfExperiment(
    "aDesign_7", model, 10, "SALHS", "C2", 1000
)
anOTStudy2.add(aDesign7)

aDesign7.run()
ott.assert_almost_equal(
    aDesign7.getResult().getDesignOfExperiment().getOutputSample(),
    [
        [-1.35728],
        [1.89976],
        [0.555441],
        [13.583],
        [-7.39928],
        [-0.522775],
        [13.3877],
        [-11.1484],
        [2.78968],
        [-2.14925],
    ],
    1e-3,
)

# Design of Experiment MCLHS-PhiP#
aDesign8 = persalys.ProbabilisticDesignOfExperiment(
    "aDesign_8", model, 10, "MCLHS", "PhiP", 1000
)
anOTStudy2.add(aDesign8)

aDesign8.run()
ott.assert_almost_equal(
    aDesign8.getResult().getDesignOfExperiment().getOutputSample(),
    [
        [-3.38162],
        [0.642078],
        [-19.9116],
        [2.39837],
        [-2.40688],
        [-2.12083],
        [-4.27945],
        [-0.0333236],
        [2.95844],
        [14.3288],
    ],
    1e-3,
)

# Design of Experiment MCLHS-minDist#
aDesign9 = persalys.ProbabilisticDesignOfExperiment(
    "aDesign_9", model, 10, "MCLHS", "minDist", 1000
)
anOTStudy2.add(aDesign9)

aDesign9.run()
ott.assert_almost_equal(
    aDesign9.getResult().getDesignOfExperiment().getOutputSample(),
    [
        [-3.38162],
        [0.642078],
        [-19.9116],
        [2.39837],
        [-2.40688],
        [-2.12083],
        [-4.27945],
        [-0.0333236],
        [2.95844],
        [14.3288],
    ],
    1e-3,
)

# Design of Experiment MCLHS-C2#
aDesign10 = persalys.ProbabilisticDesignOfExperiment(
    "aDesign_10", model, 10, "MCLHS", "C2", 1000
)
anOTStudy2.add(aDesign10)

aDesign10.run()
ott.assert_almost_equal(
    aDesign10.getResult().getDesignOfExperiment().getOutputSample(),
    [
        [-3.0804],
        [-7.10749],
        [11.3192],
        [0.123019],
        [-3.3712],
        [-2.64171],
        [10.7842],
        [0.275507],
        [4.78088],
        [5.79249],
    ],
    1e-3,
)

# Design of Experiment with failed points ##
code = "import time\ndef _exec(X0,X1):\n    Y0 = 1/(X0+X1)\n    return Y0\n"
model2 = persalys.PythonPhysicalModel("aModelPhys2", [X0, X1], [Y0], code)
model2.setProcessNumber(1)
anOTStudy.add(model2)

aDesign11 = persalys.GridDesignOfExperiment(
    "aDesign_11", model2, [[-3, 0, 3], [-3, 0, 3]]
)
anOTStudy.add(aDesign11)

aDesign11.run()
for err_msg in aDesign11.getErrorDescription():
    assert "ZeroDivisionError" in err_msg

model2.setParallel(False)
aDesign12 = persalys.GridDesignOfExperiment(
    "aDesign_12", model2, [[-3, 0, 3], [-3, 0, 3]]
)
anOTStudy.add(aDesign12)

aDesign12.run()
for err_msg in aDesign11.getErrorDescription():
    assert "ZeroDivisionError" in err_msg

# script
script = anOTStudy.getPythonScript()
exec(script)

script = anOTStudy2.getPythonScript()
exec(script)


os.remove(filename)
