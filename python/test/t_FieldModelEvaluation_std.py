#!/usr/bin/env python

import openturns as ot
import openturns.testing as ott
import persalys

Study_0 = persalys.Study("Study_0")
persalys.Study.Add(Study_0)

# variables
z0 = persalys.Input("z0", 100)
v0 = persalys.Input("v0", 55)
m = persalys.Input("m", 80)
c = persalys.Input("c", 16)
z1 = persalys.Output("z1", "")
z2 = persalys.Output("z2", "fake output")
inputs = [z0, v0, m, c]
outputs = [z1, z2]

# mesh model
meshModel = persalys.GridMeshModel(ot.Interval(0.0, 12.0), [20])

# Python model
code = "from math import exp\n\ndef _exec(z0,v0,m,c):\n    g = 9.81\n    zmin = 0.\n    tau = m / c\n    vinf = -m * g / c\n\n"
code += "    # mesh nodes\n    t = getMesh().getVertices()\n\n"
code += "    z = [max(z0 + vinf * t_i[0] + tau * (v0 - vinf) * (1 - exp(-t_i[0] / tau)), zmin) for t_i in t]\n"
code += "    z2 = [2*max(z0 + vinf * t_i[0] + tau * (v0 - vinf) * (1 - exp(-t_i[0] / tau)), zmin) for t_i in t]\n\n"
code += "    return z, z2"
PhysicalModel_1 = persalys.PythonFieldModel(
    "PhysicalModel_1", meshModel, inputs, outputs, code
)
PhysicalModel_1.setParallel(False)
Study_0.add(PhysicalModel_1)

# evaluation
analysis1 = persalys.FieldModelEvaluation("analysis1", PhysicalModel_1)
Study_0.add(analysis1)
assert analysis1.getName() == "analysis1"
assert analysis1.getPhysicalModel().getName() == "PhysicalModel_1"

analysis1.run()
result1 = analysis1.getProcessSample()
assert result1.getSize() == 1
ott.assert_almost_equal(
    result1[0],
    [[100, 200], [130.756, 261.511], [154.186, 308.372], [171.16, 342.319],
     [182.443, 364.886], [188.712, 377.423], [190.56, 381.12], [188.513, 377.026],
     [183.033, 366.066], [174.527, 349.055], [163.355, 326.71], [149.832, 299.664],
     [134.238, 268.475], [116.818, 233.636], [97.789, 195.578], [77.3421, 154.684],
     [55.6454, 111.291], [32.8473, 65.6947], [9.07844, 18.1569], [0, 0]],
)

analysis2 = persalys.FieldModelEvaluation(
    "analysis2", PhysicalModel_1, [100, 55, 81, 17]
)
analysis2.setInterestVariables(["z2"])
Study_0.add(analysis2)
assert analysis2.getInterestVariables() == ["z2"]

analysis2.run()
result2 = analysis2.getProcessSample()
assert result2.getSize() == 1
ott.assert_almost_equal(
    result2[0],
    [[200], [261.32], [307.698], [340.989], [362.817], [374.606], [377.601], [372.895],
     [361.443], [344.083], [321.549], [294.482], [263.446], [228.933], [191.375],
     [151.149], [108.588], [63.9806], [17.5813], [0]],
)

# script
script = Study_0.getPythonScript()
exec(script)
