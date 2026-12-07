#!/usr/bin/env python

import openturns as ot
import openturns.testing as ott
import persalys
import os

myStudy = persalys.Study("myStudy")

# mesh points are on the first line
meshModel = persalys.GridMeshModel(
    [persalys.Variable("t", "date")], ot.Interval([1], [12]), [12])
ott.assert_almost_equal(
    meshModel.getMesh().getVertices(),
    [[1], [2], [3], [4], [5], [6], [7], [8], [9], [10], [11], [12]],
)

model = persalys.DataFieldModel("myModel", meshModel)
model.importProcessSample(
    os.path.join(os.path.dirname(__file__), "elNino.csv"), persalys.Tools.Columns
)

myStudy.add(model)
# check that the processSample can be properly converted (used for gui init)
sample = model.getProcessSampleAsSample()
assert sample.getSize() == 54
assert sample.getDimension() == 12
ott.assert_almost_equal(
    sample[0],
    [21.7, 20.74, 20.52, 19.82, 20.19, 20.46, 21.92, 25.13, 25.44, 25.9, 25.29, 24.9],
)
ott.assert_almost_equal(
    sample[1],
    [24.56, 24.04, 22.43, 21.52, 22.2, 22.9, 23.01, 24.47, 26.42, 26.51, 24.54, 23.69],
)

analysis1 = persalys.FieldKarhunenLoeveAnalysis("myAnalysis", model)
analysis1.run()
assert analysis1.hasValidResult()

myStudy.add(analysis1)

result1 = analysis1.getResult()
ott.assert_almost_equal(
    result1.getMeanSample(),
    [[22.765], [21.6319], [20.6707], [20.3694], [20.7413], [21.5083],
     [22.6485], [24.3776], [25.865], [26.3385], [25.3865], [24.1219]],
    1e-3,
    1e-3,
)
ott.assert_almost_equal(
    result1.getKarhunenLoeveResults()[0].getEigenvalues()[:6],
    [8.28164, 2.98989, 0.873921, 0.201917, 0.183993, 0.121622],
    1e-3,
    1e-3,
)
ott.assert_almost_equal(
    result1.getXiSamples()[0][0],
    [-0.518638, -0.334126, -0.166017, -2.89898, 0.840206, -1.27267,
     0.259533, -0.110612, -0.0351358, 2.38882, 0.505122, 0.0597695],
    1e-3,
    1e-3,
)

# script
script = myStudy.getPythonScript()
exec(script)
