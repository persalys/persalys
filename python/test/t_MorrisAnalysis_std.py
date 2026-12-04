#! /usr/bin/env python

import openturns as ot
import openturns.testing as ott
import persalys

ot.ResourceMap.SetAsUnsignedInteger("PythonPhysicalModel-DefaultProcessNumber", 2)

code = """
import openturns as ot
def _exec(x1, x2, x3, x4, x5, x6, x7, x8, x9, x10, x11, x12, x13, x14, x15, x16, x17, x18, x19, x20):
    ot.RandomGenerator.SetSeed(123)
    b0 = ot.DistFunc.rNormal()
    alpha = ot.DistFunc.rNormal(10)
    beta =  ot.DistFunc.rNormal(6*14)
    gamma =  ot.DistFunc.rNormal(20*14)

    # b1
    b1 = [20] * 10 + list(alpha)

    # b2
    b2 = [[0] *20] * 20
    for i in range(6):
        for j in range(6):
            b2[i][j] = -15.0

    # Take into account beta
    k = 0
    for i in range(6):
        for j in range(14):
            b2[i][j + 6] = beta[k]
            k = k + 1

    # Take into account gamma
    k = 0
    for i in range(6, 20):
        for j in range(20):
            b2[i][j] = gamma[k]

    # b3
    b3 = [[[0]*20]*20]*20
    for i in range(5):
        for j in range(5):
            for k in range(5):
                b3[i][j][k] = -10.0

    # b4
    b4 = [[[[0]*20]*20]*20]*20
    for i in range(4):
        for j in range(4):
            for k in range(4):
                for l in range(4):
                    b4[i][j][k][l] = 5

    # X is a list, transform it into array
    X = ot.Point([x1, x2, x3, x4, x5, x6, x7, x8, x9, x10, x11, x12, x13, x14, x15, x16, x17, x18, x19, x20])
    w = (X - [0.5]*20)*2
    for k in [2,4,6]:
        w[k] = 2.0 * (1.1 * X[k] / (X[k] + 0.1) - 0.5)

    y = w.dot(b1)

    # Morris function
    for i in range(19):
        for j in range(i + 1, 20):
            y +=  b2[i][j] * w[i] * w[j]
    for i in range(18):
        for j in range(i + 1, 19):
            for k in range(j + 1, 20):
                y += b3[i][j][k] * w[i] * w[j] * w[k]

    for i in range(17):
        for j in range(i + 1, 18):
            for k in range(j + 1, 20):
                for l in range(k + 1, 20):
                    y += b4[i][j][k][l] * w[i] * w[j] * w[k] * w[l]

    y = y + b0
    y_fake = 0.

    return y

"""


myStudy = persalys.Study("myStudy")

inputs = []
for i in range(20):
    inputs.append(persalys.Input("x" + str(i + 1), ot.Uniform(0, 1)))
y = persalys.Output("y")
y_fake = persalys.Output("y_fake")
model = persalys.PythonPhysicalModel("MorrisModel", inputs, [y, y_fake], code)
model.setProcessNumber(1)
myStudy.add(model)

# Morris ##
analysis = persalys.MorrisAnalysis("aMorris", model)
analysis.setInterestVariables(["y"])
analysis.setLevel(4)
analysis.setTrajectoriesNumber(4)
analysis.setSeed(2)
myStudy.add(analysis)

analysis.run()

assert analysis.getErrorMessage() == ""
morrisResult = analysis.getResult()
assert list(morrisResult.getInputsSelection(0)) == [1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 0, 0, 0, 1, 1, 1]
ott.assert_almost_equal(morrisResult.getNoEffectBoundary(0), 3.31443, 1e-4)
ott.assert_almost_equal(
    morrisResult.getMeanElementaryEffects(0),
    [15.2911, -20.2674, 9.58904, 51.9031, 16.493, 38.612, 55.7186, 35.5755, 41.3717, 40.5778,
     3.46456, 3.02507, -1.21817, 0.228778, 1.50345, 1.98003, 0.878264, -3.83339, -6.20619, 1.72736],
    1e-4,
)
ott.assert_almost_equal(
    morrisResult.getMeanAbsoluteElementaryEffects(0),
    [64.661, 48.6508, 21.9031, 51.9031, 16.493, 38.612, 55.7186, 35.5755, 41.3717, 40.5778,
     3.46456, 3.02507, 3.40685, 3.80306, 2.41175, 2.04517, 1.62762, 4.21211, 6.20619, 3.62001],
    1e-4,
)
ott.assert_almost_equal(
    morrisResult.getStandardDeviationElementaryEffects(0),
    [75.6693, 59.2558, 26.4239, 8.67149, 7.36253, 4.57369, 7.5879, 2.63215, 3.53769, 4.09501,
     1.05127, 1.57059, 4.59981, 4.86444, 2.80863, 2.86666, 1.88527, 3.183, 4.02771, 5.04727],
    1e-4,
)
# script
script = myStudy.getPythonScript()

persalys.Study.Add(myStudy)
exec(script)
