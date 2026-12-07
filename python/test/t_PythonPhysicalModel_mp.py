#!/usr/bin/env python

import multiprocessing

import openturns as ot
import openturns.testing as ott
import persalys

ot.RandomGenerator.SetSeed(0)

myStudy = persalys.Study("myStudy")

# Model
R = persalys.Input(
    "R", 0.0, ot.LogNormalMuSigma(300.0, 30.0).getDistribution(), "Yield strength"
)
F = persalys.Input("F", 0.0, ot.Normal(75000.0, 5000.0), "Traction load")
G = persalys.Output("G", "deviation")
code = "from math import pi\n\ndef _exec(R, F):\n    G = R-F/(pi*100.0)\n    return G\n"

model = persalys.PythonPhysicalModel("myPhysicalModel", [R, F], [G], code)
myStudy.add(model)

f = model.getFunction()
ott.assert_almost_equal(f([300.0, 75000.0]), [61.2676], 1e-4)

# several outputs
model.setCode(
    "from math import pi\n\ndef _exec(R, F):\n    G =  6*F\n    H = 42.0\n    return G, H\n"
)
f = model.getFunction()
ott.assert_almost_equal(f([300.0, 75000.0]), [450000, 42])

# test operator() (sample)
model.setCode(
    "from math import pi\n\ndef _exec(R, F):\n    G = 2*R-F/(pi*100.0)\n    return G\n"
)
model.setParallel(True)
model.setProcessNumber(2)
f = model.getFunction()
ott.assert_almost_equal(f([[300.0, 75000.0]]), [[361.268]], 1e-3)
ott.assert_almost_equal(f([[300.0, 75000.0], [400.0, 74000.0]]), [[361.268], [564.451]], 1e-3)

# test operator() (sample)
code = "from math import pi\nimport time\ndef _exec(R, F):\n"
code += (
    "    if R == 300.:\n      time.sleep(0.5)\n    G = 2*R-F/(pi*100.0)\n    return G\n"
)
model.setCode(code)
plan_0 = persalys.FixedDesignOfExperiment(
    "plan_0", model, [[300.0, 75000.0], [400.0, 74000.0]]
)
plan_0.setBlockSize(2)
myStudy.add(plan_0)
plan_0.run()
ott.assert_almost_equal(
    plan_0.getResult().getDesignOfExperiment().getSample(),
    [[300.0, 75000.0, 361.268], [400.0, 74000.0, 564.451]],
    1e-3,
)

# model with an error
model.setCode(
    "from math import pi\n\ndef _exec(R, F):\n    G = 2*R-F/(pi*100.0)/0.\n    return G\n"
)
model.setParallel(True)
f = model.getFunction()
with ott.assert_raises(Exception):
    f([[300.0, 75000.0]])

# the workers must be started once and reused by the following batches: restarting them
# for every batch used to cost far more than the evaluation itself, which made a block
# size greater than 1 much slower than a block size of 1 and prevented analyses from
# converging in time
model.setCode(
    "from math import pi\n\ndef _exec(R, F):\n    G = 2*R-F/(pi*100.0)\n    return G\n"
)
model.setParallel(True)
model.setProcessNumber(2)
f = model.getFunction()

f([[300.0, 75000.0], [400.0, 74000.0], [500.0, 73000.0]])
assert len(multiprocessing.active_children()) > 0

# and reused batches must keep giving the same values
for i, expected in enumerate(
    [[[361.268], [564.451]], [[363.271], [566.454]], [[365.274], [568.457]]]
):
    inputSample = [[300.0 + i, 75000.0 - i], [400.0 + i, 74000.0 - i]]
    ott.assert_almost_equal(f(inputSample), expected, 1e-3)

# Sobol' with a block size greater than 1 must converge and must give the same result as
# a block size of 1
sobolStudy = persalys.Study("sobolStudy")
sobolStudy.add(model)


def runSobol(name, blockSize):
    analysis = persalys.SobolAnalysis(name, model)
    # converge on the first iteration, so that the result does not depend on the machine
    analysis.setMaximumConfidenceIntervalLength(1.0)
    analysis.setMaximumElapsedTime(60)
    analysis.setReplicationSize(16)
    analysis.setBlockSize(blockSize)
    analysis.setSeed(0)
    sobolStudy.add(analysis)
    analysis.run()
    result = analysis.getResult()
    return (
        result.getCallsNumber(),
        [round(value, 6) for value in result.getFirstOrderIndices()[0]],
        round(result.getConfidenceIntervalLength(), 6),
    )


reference = runSobol("sobol_1", 1)
assert reference[0] == 64
ott.assert_almost_equal(reference[1], [0.956157, -0.125512], 1e-6)
ott.assert_almost_equal(reference[2], 0.594243, 1e-6)
for blockSize in (2, 8):
    assert runSobol("sobol_%d" % blockSize, blockSize) == reference

# script
model.setCode(code)
script = myStudy.getPythonScript()
exec(script)
