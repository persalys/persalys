#!/usr/bin/env python

import openturns as ot
import openturns.testing as ott
import persalys

Study_0 = persalys.Study("Study_0")
persalys.Study.Add(Study_0)

# variables
z0 = persalys.Input("z0", 100, "")
v0 = persalys.Input("v0", 55, "")
m = persalys.Input("m", 80, "")
c = persalys.Input("c", 15, "")
z = persalys.Output("z", "")
inputs = [z0, v0, m, c]
outputs = [z]

# mesh model
meshModel = persalys.GridMeshModel(ot.Interval(0.0, 12.0), [20])

# Python model
code = "from math import exp\n\n"
code += "def _exec(z0,v0,m,c):\n    g = 9.81\n    zmin = 0.\n    tau = m / c\n    vinf = -m * g / c\n\n"
code += "    # mesh nodes\n    t = getMesh().getVertices()\n\n"
code += "    z = [max(z0 + vinf * t_i[0] + tau * (v0 - vinf) * (1 - exp(-t_i[0] / tau)), zmin) for t_i in t]\n"
code += "    return z"
model = persalys.PythonFieldModel("model", meshModel, inputs, outputs, code)
Study_0.add(model)

f = model.getPointToFieldFunction()
y = f([100, 55, 81, 17])
ott.assert_almost_equal(
    y,
    [[100], [130.66], [153.849], [170.494], [181.409], [187.303], [188.8], [186.447],
     [180.721], [172.042], [160.774], [147.241], [131.723], [114.466], [95.6873],
     [75.5746], [54.294], [31.9903], [8.79064], [0]],
)
Y = f([[100, 55, 81, 17], [100, 55, 81, 18]])
assert Y.getSize() == 2
ott.assert_almost_equal(
    Y[0],
    [[100], [130.66], [153.849], [170.494], [181.409], [187.303], [188.8], [186.447],
     [180.721], [172.042], [160.774], [147.241], [131.723], [114.466], [95.6873],
     [75.5746], [54.294], [31.9903], [8.79064], [0]],
)
ott.assert_almost_equal(
    Y[1],
    [[100], [130.541], [153.432], [169.675], [180.139], [185.583], [186.663], [183.95],
     [177.942], [169.069], [157.707], [144.183], [128.778], [111.74], [93.2814],
     [73.5893], [52.8248], [31.1285], [8.6223], [0]],
)

# model with an error : ZeroDivisionError
code = "from math import exp\n\n"
code += "def _exec(z0,v0,m,c):\n    g = 9.81 / 0.\n    zmin = 0.\n    tau = m / c\n    vinf = -m * g / c\n\n"
code += "    # mesh nodes\n    t = mesh.getVertices()\n\n"
code += "    z = [max(z0 + vinf * t_i[0] + tau * (v0 - vinf) * (1 - exp(-t_i[0] / tau)), zmin) for t_i in t]\n"
code += "    return z"
model.setCode(code)
model.setParallel(True)
f = model.getPointToFieldFunction()

with ott.assert_raises(ZeroDivisionError):
    y = f([100, 55, 81, 17])
with ott.assert_raises(ZeroDivisionError):
    Y = f([[100, 55, 81, 17]])

# model with an error : wrong output type
model.setCode("def _exec(z0,v0,m,c):\n    z = z0\n    return z")

f = model.getPointToFieldFunction()

with ott.assert_raises(TypeError):
    y = f([100, 55, 81, 17])
with ott.assert_raises(TypeError):
    Y = f([[100, 55, 81, 17]])

# model with an error : wrong output sequence size
model.setCode("def _exec(z0,v0,m,c):\n    z = [z0]*2\n    return z")

f = model.getPointToFieldFunction()

with ott.assert_raises(TypeError):
    y = f([100, 55, 81, 17])
with ott.assert_raises(TypeError):
    Y = f([[100, 55, 81, 17]])

# Python model with two outputs
z1 = persalys.Output("z1", "")
outputs = [z, z1]

code = "from math import exp\n\ndef _exec(z0,v0,m,c):\n    g = 9.81\n    zmin = 0.\n    tau = m / c\n    vinf = -m * g / c\n\n"
code += "    # mesh nodes\n    t = getMesh().getVertices()\n\n"
code += "    z = [max(z0 + vinf * t_i[0] + tau * (v0 - vinf) * (1 - exp(-t_i[0] / tau)), zmin) for t_i in t]\n    z1 = z[:]\n"
code += "    return z, z1"
model2 = persalys.PythonFieldModel("model2", meshModel, inputs, outputs, code)
model2.setParallel(True)
Study_0.add(model2)

f = model2.getPointToFieldFunction()

y = f([100, 55, 81, 17])
ott.assert_almost_equal(
    y,
    [[100, 100], [130.66, 130.66], [153.849, 153.849], [170.494, 170.494], [181.409, 181.409],
     [187.303, 187.303], [188.8, 188.8], [186.447, 186.447], [180.721, 180.721], [172.042, 172.042],
     [160.774, 160.774], [147.241, 147.241], [131.723, 131.723], [114.466, 114.466],
     [95.6873, 95.6873], [75.5746, 75.5746], [54.294, 54.294], [31.9903, 31.9903],
     [8.79064, 8.79064], [0, 0]],
)
Y = f([[100, 55, 81, 17], [100, 55, 81, 18]])
assert Y.getSize() == 2
ott.assert_almost_equal(
    Y[0],
    [[100, 100], [130.66, 130.66], [153.849, 153.849], [170.494, 170.494], [181.409, 181.409],
     [187.303, 187.303], [188.8, 188.8], [186.447, 186.447], [180.721, 180.721], [172.042, 172.042],
     [160.774, 160.774], [147.241, 147.241], [131.723, 131.723], [114.466, 114.466],
     [95.6873, 95.6873], [75.5746, 75.5746], [54.294, 54.294], [31.9903, 31.9903],
     [8.79064, 8.79064], [0, 0]],
)
ott.assert_almost_equal(
    Y[1],
    [[100, 100], [130.541, 130.541], [153.432, 153.432], [169.675, 169.675], [180.139, 180.139],
     [185.583, 185.583], [186.663, 186.663], [183.95, 183.95], [177.942, 177.942], [169.069, 169.069],
     [157.707, 157.707], [144.183, 144.183], [128.778, 128.778], [111.74, 111.74],
     [93.2814, 93.2814], [73.5893, 73.5893], [52.8248, 52.8248], [31.1285, 31.1285],
     [8.6223, 8.6223], [0, 0]],
)

# model2 with an error : wrong output sequence size
code = "from math import exp\n\n"
code += "def _exec(z0,v0,m,c):\n    g = 9.81\n    zmin = 0.\n    tau = m / c\n    vinf = -m * g / c\n\n"
code += "    # mesh nodes\n    t = getMesh().getVertices()\n\n"
code += "    z = [max(z0 + vinf * t_i[0] + tau * (v0 - vinf) * (1 - exp(-t_i[0] / tau)), zmin) for t_i in t]\n    z1 = [2.]\n"
code += "    return z, z1"
model2.setCode(code)

f = model2.getPointToFieldFunction()

with ott.assert_raises(TypeError):
    y = f([100, 55, 81, 17])
with ott.assert_raises(TypeError):
    Y = f([[100, 55, 81, 17]])

# script
script = Study_0.getPythonScript()
exec(script)
