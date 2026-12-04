#!/usr/bin/env python

import openturns as ot
import openturns.testing as ott
import persalys

# mesh model
meshModel0 = persalys.GridMeshModel()

assert list(meshModel0.getNumberOfNodes()) == [10]
ott.assert_almost_equal(meshModel0.getBounds().getLowerBound(), [0.0])
ott.assert_almost_equal(meshModel0.getBounds().getUpperBound(), [1.0])
ott.assert_almost_equal(meshModel0.getMesh().getVertices()[0], [0.0])
ott.assert_almost_equal(meshModel0.getMesh().getVertices()[9], [1.0])
assert [v.getName() for v in meshModel0.getIndexParameters()] == ["t"]

# mesh model
meshModel1 = persalys.GridMeshModel(
    [persalys.Variable("x", "aDescription")], ot.Interval(0.0, 12.0), ot.Indices(1, 20)
)

assert list(meshModel1.getNumberOfNodes()) == [20]
ott.assert_almost_equal(meshModel1.getBounds().getLowerBound(), [0.0])
ott.assert_almost_equal(meshModel1.getBounds().getUpperBound(), [12.0])
ott.assert_almost_equal(meshModel1.getMesh().getVertices()[0], [0.0])
ott.assert_almost_equal(meshModel1.getMesh().getVertices()[1], [0.631579], 1e-6)
ott.assert_almost_equal(meshModel1.getMesh().getVertices()[19], [12.0])
assert [v.getName() for v in meshModel1.getIndexParameters()] == ["x"]
assert meshModel1.getIndexParameters()[0].getDescription() == "aDescription"

filename = "mesh.csv"
mesh = ot.IntervalMesher(ot.Indices(1, 20)).build(ot.Interval(0.0, 12.0))
mesh.getVertices().exportToCSVFile(filename)

# mesh model
meshModel2 = persalys.ImportedMeshModel()

assert meshModel2.getMesh().getVertices().getSize() == 1
assert [v.getName() for v in meshModel2.getIndexParameters()] == ["t"]

# mesh model
meshModel3 = persalys.ImportedMeshModel(
    "mesh.csv", [persalys.Variable("z", "aDescription")], ot.Indices(1, 0)
)

assert meshModel3.getMesh().getVertices().getSize() == 21
ott.assert_almost_equal(meshModel3.getMesh().getVertices()[0], [0.0])
ott.assert_almost_equal(meshModel3.getMesh().getVertices()[1], [0.6])
ott.assert_almost_equal(meshModel3.getMesh().getVertices()[20], [12.0])
assert [v.getName() for v in meshModel3.getIndexParameters()] == ["z"]
assert meshModel3.getIndexParameters()[0].getDescription() == "aDescription"
