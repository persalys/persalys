#! /usr/bin/env python

import openturns as ot
import openturns.testing as ott
import persalys
import os

myStudy = persalys.Study("myStudy")

# Model
filename = "data1.csv"
ot.RandomGenerator.SetSeed(0)
sample = ot.Normal(3).getSample(300)
sample.stack(ot.Gumbel().getSample(300))
sample.setDescription(["X0", "X1", "X2", "X3"])
sample.exportToCSVFile(filename, ",")
columns = [0, 2, 3]
importedDataset = persalys.ImportedDataset(filename, columns)
model = persalys.DataModel("myDataModel", importedDataset)
myStudy.add(model)

# Inference analysis - Kolmogorov##
analysis = persalys.InferenceAnalysis("analysis", model)
variables = ["X0", "X3"]
analysis.setInterestVariables(variables)
factories = [ot.NormalFactory(), ot.GumbelFactory()]
analysis.setDistributionsFactories("X3", factories)
analysis.setLevel(0.1)
analysis.setEstimateParametersConfidenceInterval(True)
myStudy.add(analysis)

analysis.run()

result = analysis.getResult()
assert result.getOriginalSampleSize() == 300
ftrX0 = result.getFittingTestResultForVariable("X0")
assert len(ftrX0.getTestedDistributions()) == 1
ott.assert_almost_equal(ftrX0.getTestedDistributions()[0].getParameter(), [-0.0698719, 0.948364], 1e-4)
ott.assert_almost_equal(ftrX0.getBICResults(), [2.76653], 1e-4)
testX0 = ftrX0.getTestResults()[0]
ott.assert_almost_equal(testX0.getPValue(), 0.927898, 1e-4)
ott.assert_almost_equal(testX0.getStatistic(), 0.0309239, 1e-4)
assert testX0.getBinaryQualityMeasure()
ftrX3 = result.getFittingTestResultForVariable("X3")
assert len(ftrX3.getTestedDistributions()) == 2
ott.assert_almost_equal(ftrX3.getTestedDistributions()[0].getParameter(), [0.651858, 1.37028], 1e-4)
ott.assert_almost_equal(ftrX3.getTestedDistributions()[1].getParameter(), [1.0684, 0.0351576], 1e-4)
ott.assert_almost_equal(ftrX3.getBICResults(), [3.5026, 3.29942], 1e-4)
testX3Normal = ftrX3.getTestResults()[0]
ott.assert_almost_equal(testX3Normal.getPValue(), 0.00286352, 1e-4)
ott.assert_almost_equal(testX3Normal.getStatistic(), 0.103832, 1e-4)
assert not testX3Normal.getBinaryQualityMeasure()
testX3Gumbel = ftrX3.getTestResults()[1]
ott.assert_almost_equal(testX3Gumbel.getPValue(), 0.835684, 1e-4)
ott.assert_almost_equal(testX3Gumbel.getStatistic(), 0.0353023, 1e-4)
assert testX3Gumbel.getBinaryQualityMeasure()

# Inference analysis - Lilliefors##
analysis2 = persalys.InferenceAnalysis("analysis2", model)
variables = ["X0", "X3"]
analysis2.setInterestVariables(variables)
factories = [ot.NormalFactory(), ot.GumbelFactory()]
analysis2.setDistributionsFactories("X3", factories)
analysis2.setLevel(0.1)
analysis2.setTestType(persalys.InferenceAnalysis.Lilliefors)
analysis2.setLillieforsPrecision(0.05)
analysis2.setEstimateParametersConfidenceInterval(True)
myStudy.add(analysis2)

analysis2.run()

result2 = analysis2.getResult()
ftr2X0 = result2.getFittingTestResultForVariable("X0")
ott.assert_almost_equal(ftr2X0.getBICResults(), [2.76653], 1e-4)
test2X0 = ftr2X0.getTestResults()[0]
ott.assert_almost_equal(test2X0.getStatistic(), 0.0309239, 1e-4)
assert test2X0.getBinaryQualityMeasure()
ftr2X3 = result2.getFittingTestResultForVariable("X3")
ott.assert_almost_equal(ftr2X3.getBICResults(), [3.5026, 3.29942], 1e-4)
test2X3Normal = ftr2X3.getTestResults()[0]
ott.assert_almost_equal(test2X3Normal.getStatistic(), 0.103832, 1e-4)
assert not test2X3Normal.getBinaryQualityMeasure()
test2X3Gumbel = ftr2X3.getTestResults()[1]
ott.assert_almost_equal(test2X3Gumbel.getStatistic(), 0.0353023, 1e-4)
assert test2X3Gumbel.getBinaryQualityMeasure()

# script
script = myStudy.getPythonScript()
exec(script)

os.remove(filename)
