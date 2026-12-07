#! /usr/bin/env python

import openturns as ot
import persalys
import os

myStudy = persalys.Study("myStudy")

# data
filename = "données.csv"
ot.RandomGenerator.SetSeed(0)
ot.Normal(3).getSample(10).exportToCSVFile(filename)
inColumns = [0, 2]

# Model 1
importedDataset = persalys.ImportedDataset(filename, inColumns)
model = persalys.DataModel("myDataModel", importedDataset)
model.setType(persalys.DataModel.MC)
myStudy.add(model)
assert model.getName() == "myDataModel"
assert model.getInputNames() == ["X0", "X2"]
assert model.getOutputNames() == []
assert model.getType() == persalys.DataModel.MC

# Model 2
model2 = persalys.SymbolicPhysicalModel(
    "SM", [persalys.Input("A"), persalys.Input("B")], [persalys.Output("S")], ["A+B+2"]
)
myStudy.add(model2)
importedDOE = persalys.ImportedDesignOfExperiment("doeI", model2, filename, inColumns, [], persalys.DataModel.MC)
myStudy.add(importedDOE)

# script
script = myStudy.getPythonScript()
assert "myDataModel" in script
exec(script)

# save
xmlFileName = "file_with_données.xml"
myStudy.save(xmlFileName)

# open
s = persalys.Study.Open("file_with_données.xml")
assert s.getPythonScript() == script

os.remove(filename)
os.remove(xmlFileName)
os.remove(xmlFileName.split(".")[0] + ".h5")
